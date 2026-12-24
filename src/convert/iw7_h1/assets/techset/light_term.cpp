#include <std_include.hpp>

#include "../../include.hpp"
#include "light_term.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		void append(instruction_list& code, const instruction_list& other)
		{
			code.insert(code.end(), other.begin(), other.end());
		}

		std::optional<std::size_t> find_entry(const operand_t& operand, const live_set& marks)
		{
			switch (operand.type)
			{
			case D3D10_SB_OPERAND_TYPE_TEMP:
				return operand.indices[0].value.uint32;
			case D3D10_SB_OPERAND_TYPE_OUTPUT:
				return marks.size() - 1;
			default:
				return {};
			}
		}

		bool keeps_components(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_MOV:
			case D3D10_SB_OPCODE_MIN:
			case D3D10_SB_OPCODE_MUL:
			case D3D10_SB_OPCODE_ADD:
			case D3D10_SB_OPCODE_MAD:
			case D3D10_SB_OPCODE_MOVC:
				return true;
			default:
				return false;
			}
		}

		bool has_absolute_modifier(const operand_t& operand)
		{
			return std::ranges::any_of(operand.extensions, [](const auto& extension)
			{
				return extension.type == D3D10_SB_EXTENDED_OPERAND_MODIFIER
					&& (extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABS || extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABSNEG);
			});
		}

		bool is_linear(const instruction_t& instruction, const operand_marks& marked)
		{
			const auto& operands = instruction.operands;
			const auto saturated = (instruction.opcode.controls & 4) != 0;
			if (saturated || !keeps_components(instruction) || std::ranges::any_of(operands, has_absolute_modifier))
			{
				return false;
			}

			const auto whole = std::ranges::all_of(marked, [&](const std::uint8_t mask)
			{
				return !mask || mask == operands[0].components.mask;
			});

			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_MIN:
				return operands[marked[1] ? 2 : 1].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32; // half float limit
			case D3D10_SB_OPCODE_MUL:
				return !(marked[1] & marked[2]);
			case D3D10_SB_OPCODE_ADD:
				return whole;
			case D3D10_SB_OPCODE_MAD:
				return whole && !(marked[1] & marked[2]);
			case D3D10_SB_OPCODE_MOVC:
				return whole && !marked[1];
			default:
				return true;
			}
		}

		instruction_list keep_marked_terms(const instruction_t& instruction, const operand_marks& marked)
		{
			const auto& operands = instruction.operands;
			return assemble([&](auto& a)
			{
				const auto zero = asm_::l(0.0f, 0.0f, 0.0f, 0.0f);
				switch (instruction.opcode.type)
				{
				case D3D10_SB_OPCODE_MOVC:
					a.movc(operands[0], operands[1], marked[2] ? operands[2] : zero, marked[3] ? operands[3] : zero);
					return;
				case D3D10_SB_OPCODE_ADD:
					if (!marked[1] || !marked[2])
					{
						a.mov(operands[0], operands[marked[1] ? 1 : 2]);
						return;
					}
					break;
				case D3D10_SB_OPCODE_MAD:
					if (!marked[3])
					{
						a.mul(operands[0], operands[1], operands[2]);
						return;
					}

					if (!marked[1] && !marked[2])
					{
						a.mov(operands[0], operands[3]);
						return;
					}
					break;
				default:
					break;
				}

				a(instruction);
			});
		}

		void clear_missing_marks(instruction_list& code, const live_set& marks, const live_set& other)
		{
			append(code, assemble([&](auto& a)
			{
				for (auto i = 0u; i < marks.size(); i++)
				{
					if (const auto missing = static_cast<std::uint8_t>(other[i] & ~marks[i]))
					{
						operand_t destination = (i + 1 < marks.size() ? asm_::r(i) : asm_::o(0)).select("xyzw").mask();
						destination.components.mask = missing;
						a.mov(destination, asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
					}
				}
			}));
		}
	}

	light_term::light_term(const instruction_list& list, const std::uint32_t temp_count, const std::uint32_t color)
		: instructions(list), marks(temp_count + 1)
	{
		this->marks[color] = 0x7;
	}

	instruction_list light_term::extract()
	{
		auto result = this->walk(0, this->instructions.size());
		if ((this->marks.back() & 0x7) != 0x7)
		{
			throw std::runtime_error("light color does not reach the output");
		}

		return result;
	}

	instruction_list light_term::walk(const std::size_t begin, const std::size_t end)
	{
		instruction_list result;
		for (auto i = begin; i < end; i++)
		{
			const auto& instruction = this->instructions[i];
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			{
				const auto block_end = find_block_end(this->instructions, i);
				append(result, this->walk_branches(i, block_end));
				i = block_end;
				break;
			}
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
			{
				const instruction_list block(this->instructions.begin() + i, this->instructions.begin() + find_block_end(this->instructions, i) + 1);
				if (std::ranges::any_of(block, [&](const instruction_t& entry) { return this->uses_color(entry); }))
				{
					throw std::runtime_error("light color passes through a loop");
				}

				append(result, block);
				i += block.size() - 1;
				break;
			}
			default:
				append(result, this->visit(instruction));
				break;
			}
		}

		return result;
	}

	instruction_list light_term::walk_branches(const std::size_t begin, const std::size_t end)
	{
		if (this->uses_color(this->instructions[begin]))
		{
			throw std::runtime_error("light color selects a branch");
		}

		const auto middle = find_block_else(this->instructions, begin, end).value_or(end);
		const auto before = this->marks;
		auto first = this->walk(begin + 1, middle);
		const auto first_marks = std::exchange(this->marks, before);
		auto second = middle < end ? this->walk(middle + 1, end) : instruction_list{};

		clear_missing_marks(first, first_marks, this->marks);
		clear_missing_marks(second, this->marks, first_marks);
		for (auto i = 0u; i < this->marks.size(); i++)
		{
			this->marks[i] |= first_marks[i];
		}

		instruction_list result{this->instructions[begin]};
		append(result, first);
		if (!second.empty())
		{
			append(result, assemble([](auto& a)
			{
				a.else_();
			}));
			append(result, second);
		}

		result.emplace_back(this->instructions[end]);
		return result;
	}

	instruction_list light_term::visit(const instruction_t& instruction)
	{
		if (dxbc::is_declaration(instruction))
		{
			return {instruction};
		}

		const auto marked = this->get_source_marks(instruction);
		std::uint8_t all{};
		for (const auto mask : marked)
		{
			all |= mask;
		}

		this->set_target_marks(instruction, all);
		if (!all)
		{
			return {instruction};
		}

		if (!is_linear(instruction, marked))
		{
			throw std::runtime_error(utils::string::va("light color is read by opcode %u", instruction.opcode.type));
		}

		return keep_marked_terms(instruction, marked);
	}

	operand_marks light_term::get_source_marks(const instruction_t& instruction) const
	{
		const auto& operands = instruction.operands;
		const auto written = keeps_components(instruction) ? operands[0].components.mask : std::uint8_t{0xF};
		operand_marks result(std::max<std::size_t>(operands.size(), 4));
		for (auto i = 0u; i < operands.size(); i++)
		{
			if (operands[i].type != D3D10_SB_OPERAND_TYPE_TEMP || dxbc::is_destination(operands[i]))
			{
				continue;
			}

			for (auto component = 0; component < 4; component++)
			{
				const auto mask = static_cast<std::uint8_t>(written & (1u << component));
				if (mask && (dxbc::read_components(operands[i], mask, instruction.opcode.type) & this->marks.at(operands[i].indices[0].value.uint32)))
				{
					result[i] |= mask;
				}
			}
		}

		return result;
	}

	void light_term::set_target_marks(const instruction_t& instruction, const std::uint8_t marked)
	{
		for (const auto& operand : instruction.operands)
		{
			const auto entry = dxbc::is_destination(operand) ? find_entry(operand, this->marks) : std::nullopt;
			if (entry)
			{
				this->marks.at(*entry) = static_cast<std::uint8_t>((this->marks.at(*entry) & ~operand.components.mask) | marked);
			}
		}
	}

	bool light_term::uses_color(const instruction_t& instruction) const
	{
		const auto marked = this->get_source_marks(instruction);
		return std::ranges::any_of(marked, [](const std::uint8_t mask) { return mask != 0; })
			|| std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
			{
				const auto entry = dxbc::is_destination(operand) ? find_entry(operand, this->marks) : std::nullopt;
				return entry && (this->marks.at(*entry) & operand.components.mask);
			});
	}
}
