#include <std_include.hpp>

#include "../../include.hpp"
#include "program_analysis.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;

		bool opens_block(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
				return true;
			default:
				return false;
			}
		}

		bool closes_block(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_ENDIF:
			case D3D10_SB_OPCODE_ENDLOOP:
			case D3D10_SB_OPCODE_ENDSWITCH:
				return true;
			default:
				return false;
			}
		}

		bool is_loop_jump(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_BREAK:
			case D3D10_SB_OPCODE_BREAKC:
			case D3D10_SB_OPCODE_CONTINUE:
			case D3D10_SB_OPCODE_CONTINUEC:
				return true;
			default:
				return false;
			}
		}

		bool is_flow_control(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_ELSE:
			case D3D10_SB_OPCODE_CASE:
			case D3D10_SB_OPCODE_DEFAULT:
				return true;
			default:
				return opens_block(instruction) || closes_block(instruction) || is_loop_jump(instruction);
			}
		}

		bool reads_by_component(const instruction_t& instruction)
		{
			return std::ranges::none_of(instruction.operands, [](const operand_t& operand)
			{
				return operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE || operand.type == D3D11_SB_OPERAND_TYPE_UNORDERED_ACCESS_VIEW;
			});
		}

		void add_reads(const operand_t& operand, const std::uint8_t written, const std::uint32_t opcode, live_set& live)
		{
			for (const auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					add_reads(*index.extra_operand, 0xF, opcode, live);
				}
			}

			if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP && !dxbc::is_destination(operand))
			{
				const auto is_vector = operand.components.type == D3D10_SB_OPERAND_4_COMPONENT;
				live.at(operand.indices[0].value.uint32) |= is_vector ? dxbc::read_components(operand, written, opcode) : 1;
			}
		}

		std::uint32_t count_temps(const instruction_list& instructions)
		{
			std::uint32_t result{};
			const std::function<void(const operand_t&)> count = [&](const operand_t& operand)
			{
				for (const auto& index : operand.indices)
				{
					if (index.extra_operand)
					{
						count(*index.extra_operand);
					}
				}

				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					result = std::max(result, operand.indices[0].value.uint32 + 1);
				}
			};

			for (const auto& instruction : instructions)
			{
				if (!dxbc::is_declaration(instruction))
				{
					std::ranges::for_each(instruction.operands, count);
				}
			}

			return result;
		}

		instruction_effect get_effect(const instruction_t& instruction)
		{
			instruction_effect result{};
			if (dxbc::is_declaration(instruction))
			{
				result.needed = true;
				return result;
			}

			for (const auto& operand : instruction.operands)
			{
				if (!dxbc::is_destination(operand))
				{
					continue;
				}

				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					result.writes.emplace_back(operand.indices[0].value.uint32, static_cast<std::uint8_t>(operand.components.mask));
				}
				else if (operand.type != D3D10_SB_OPERAND_TYPE_NULL)
				{
					result.has_side_effect = true;
				}
			}

			result.has_side_effect |= result.writes.empty() && !is_flow_control(instruction);
			return result;
		}

		void shrink_write(instruction_t& instruction, const instruction_effect& effect)
		{
			if (effect.writes.size() != 1 || effect.has_side_effect)
			{
				return;
			}

			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP && dxbc::is_destination(operand))
				{
					operand.components.mask = effect.live_mask;
				}
			}
		}

		void merge(live_set& live, const live_set& other)
		{
			for (auto i = 0u; i < live.size(); i++)
			{
				live[i] |= other[i];
			}
		}
	}

	liveness::liveness(const instruction_list& list)
		: instructions(list)
	{
		std::vector<code_block> open;
		for (auto i = 0u; i < list.size(); i++)
		{
			this->effects.emplace_back(get_effect(list[i]));
			if (opens_block(list[i]))
			{
				open.emplace_back(i, 0);
			}
			else if (list[i].opcode.type == D3D10_SB_OPCODE_ELSE)
			{
				open.back().middle = i;
			}
			else if (closes_block(list[i]))
			{
				this->blocks.emplace(i, open.back());
				open.pop_back();
			}
		}

		this->walk(0, list.size(), live_set(count_temps(list)), {});
	}

	const instruction_effect& liveness::get(const std::size_t index) const
	{
		return this->effects[index];
	}

	void liveness::visit(const std::size_t index, live_set& live)
	{
		const auto& instruction = this->instructions[index];
		auto& effect = this->effects[index];
		std::uint8_t live_mask{};
		for (const auto& write : effect.writes)
		{
			live_mask |= live[write.temp] & write.mask;
		}

		if (!live_mask && !effect.has_side_effect)
		{
			return;
		}

		for (const auto& write : effect.writes)
		{
			live[write.temp] &= ~write.mask;
		}

		effect.needed = true;
		effect.live_mask |= live_mask;
		const auto written = effect.has_side_effect || !reads_by_component(instruction) ? std::uint8_t{0xF} : live_mask;
		for (const auto& operand : instruction.operands)
		{
			add_reads(operand, written, instruction.opcode.type, live);
		}
	}

	bool liveness::is_needed_block(const code_block& block, const std::size_t end, const live_set& live) const
	{
		const auto loop = this->instructions[block.begin].opcode.type == D3D10_SB_OPCODE_LOOP;
		for (auto i = block.begin + 1; i < end; i++)
		{
			const auto& effect = this->effects[i];
			const auto writes_live_temp = std::ranges::any_of(effect.writes, [&](const temp_write& write)
			{
				return (live[write.temp] & write.mask) != 0;
			});

			if (writes_live_temp || effect.has_side_effect || (!loop && is_loop_jump(this->instructions[i])))
			{
				return true;
			}
		}

		return false;
	}

	live_set liveness::walk_block(const code_block& block, const std::size_t end, const live_set& live, const block_exits& exits)
	{
		const auto& opener = this->instructions[block.begin];
		live_set result(live.size());
		switch (opener.opcode.type)
		{
		case D3D10_SB_OPCODE_IF:
			result = this->walk(block.begin + 1, block.middle ? block.middle : end, live, exits);
			merge(result, block.middle ? this->walk(block.middle + 1, end, live, exits) : live);
			break;
		case D3D10_SB_OPCODE_LOOP:
			for (auto head = result;; head = result)
			{
				merge(result, this->walk(block.begin + 1, end, head, {&live, &head, nullptr}));
				if (result == head)
				{
					break;
				}
			}
			break;
		default:
			this->walk(block.begin + 1, end, live, {&live, exits.at_continue, &result});
			merge(result, live);
			break;
		}

		for (const auto& operand : opener.operands)
		{
			add_reads(operand, 0xF, opener.opcode.type, result);
		}

		return result;
	}

	live_set liveness::walk(const std::size_t begin, const std::size_t end, live_set live, const block_exits& exits)
	{
		for (auto i = end; i-- > begin;)
		{
			const auto& instruction = this->instructions[i];
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_ENDIF:
			case D3D10_SB_OPCODE_ENDLOOP:
			case D3D10_SB_OPCODE_ENDSWITCH:
			{
				const auto block = this->blocks.at(i);
				if (this->is_needed_block(block, i, live))
				{
					live = this->walk_block(block, i, live, exits);
					this->effects[i].needed = true;
					this->effects[block.begin].needed = true;
					this->effects[block.middle ? block.middle : i].needed = true;
				}

				i = block.begin;
				continue;
			}
			case D3D10_SB_OPCODE_CASE:
			case D3D10_SB_OPCODE_DEFAULT:
				merge(*exits.at_labels, live);
				break;
			case D3D10_SB_OPCODE_BREAK:
				live = *exits.at_break;
				break;
			case D3D10_SB_OPCODE_BREAKC:
				merge(live, *exits.at_break);
				break;
			case D3D10_SB_OPCODE_CONTINUE:
				live = *exits.at_continue;
				break;
			case D3D10_SB_OPCODE_CONTINUEC:
				merge(live, *exits.at_continue);
				break;
			case D3D10_SB_OPCODE_RET:
				live.assign(live.size(), 0);
				break;
			default:
				break;
			}

			if (!is_flow_control(instruction))
			{
				this->visit(i, live);
				continue;
			}

			this->effects[i].needed = true;
			for (const auto& operand : instruction.operands)
			{
				add_reads(operand, 0xF, instruction.opcode.type, live);
			}
		}

		return live;
	}

	void remove_dead_code(instruction_list& instructions)
	{
		for (auto changed = true; changed;)
		{
			const liveness analysis(instructions);
			instruction_list kept;
			for (auto i = 0u; i < instructions.size(); i++)
			{
				const auto& effect = analysis.get(i);
				if (effect.needed)
				{
					shrink_write(instructions[i], effect);
					kept.emplace_back(std::move(instructions[i]));
				}
			}

			changed = kept.size() < instructions.size();
			instructions = std::move(kept);
		}
	}

	resource_usage collect_usage(const instruction_list& instructions)
	{
		resource_usage result;
		const std::function<void(const operand_t&)> add = [&](const operand_t& operand)
		{
			for (const auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					add(*index.extra_operand);
				}
			}

			switch (operand.type)
			{
			case D3D10_SB_OPERAND_TYPE_RESOURCE:
				result.textures.insert(operand.indices[0].value.uint32);
				break;
			case D3D10_SB_OPERAND_TYPE_SAMPLER:
				result.samplers.insert(operand.indices[0].value.uint32);
				break;
			case D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER:
				if (operand.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32)
				{
					result.rows[operand.indices[0].value.uint32].insert(operand.indices[1].value.uint32);
				}
				else
				{
					result.whole_buffers.insert(operand.indices[0].value.uint32);
				}
				break;
			default:
				break;
			}
		};

		for (const auto& instruction : instructions)
		{
			if (!dxbc::is_declaration(instruction))
			{
				std::ranges::for_each(instruction.operands, add);
			}
		}

		return result;
	}
}
