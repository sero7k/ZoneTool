#include <std_include.hpp>
#include "dxbc_analysis.hpp"
#include "../shared.hpp"

#include <utils/shader_compiler.hpp>
#include <utils/string.hpp>

namespace dxbc
{
	namespace
	{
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

			if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP && !is_destination(operand))
			{
				const auto is_vector = operand.components.type == D3D10_SB_OPERAND_4_COMPONENT;
				live.at(operand.indices[0].value.uint32) |= is_vector ? read_components(operand, written, opcode) : 1;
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
				if (!is_declaration(instruction))
				{
					std::ranges::for_each(instruction.operands, count);
				}
			}

			return result;
		}

		instruction_effect get_effect(const instruction_t& instruction)
		{
			instruction_effect result{};
			if (is_declaration(instruction))
			{
				result.needed = true;
				return result;
			}

			for (const auto& operand : instruction.operands)
			{
				if (!is_destination(operand))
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
				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP && is_destination(operand))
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

		bool is_integer_instruction(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_IADD:
			case D3D10_SB_OPCODE_IMAD:
			case D3D10_SB_OPCODE_IMAX:
			case D3D10_SB_OPCODE_IMIN:
			case D3D10_SB_OPCODE_IMUL:
			case D3D10_SB_OPCODE_IEQ:
			case D3D10_SB_OPCODE_IGE:
			case D3D10_SB_OPCODE_ILT:
			case D3D10_SB_OPCODE_INE:
			case D3D10_SB_OPCODE_ITOF:
				return true;
			default:
				return false;
			}
		}

		std::uint32_t apply_modifiers(const operand_t& operand, std::uint32_t value, const bool is_integer)
		{
			for (const auto& extension : operand.extensions)
			{
				if (extension.type != D3D10_SB_EXTENDED_OPERAND_MODIFIER)
				{
					continue;
				}

				const auto absolute = extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABS || extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABSNEG;
				const auto negative = extension.modifier == D3D10_SB_OPERAND_MODIFIER_NEG || extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABSNEG;
				if (is_integer)
				{
					value = absolute ? static_cast<std::uint32_t>(std::abs(static_cast<std::int32_t>(value))) : value;
					value = negative ? 0u - value : value;
				}
				else
				{
					value = absolute ? value & 0x7FFFFFFFu : value;
					value = negative ? value ^ 0x80000000u : value;
				}
			}

			return value;
		}

		void replace_constant(operand_t& operand, const constant_row& constant, const literal_row& values, const bool is_integer)
		{
			if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != constant.buffer
				|| operand.indices[1].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32 || operand.indices[1].value.uint32 != constant.row)
			{
				return;
			}

			const auto value = [&](const std::uint32_t component)
			{
				return apply_modifiers(operand, values[operand.components.names[component]], is_integer);
			};

			operand = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE
				? uint_literal(value(0)) : uint_literals(value(0), value(1), value(2), value(3));
		}

		enum opcode_control : std::uint16_t
		{
			control_saturate = 0x4,
			control_test_nonzero = 0x80,
		};

		using component_value = std::optional<std::uint32_t>;
		using temp_values = std::vector<std::array<component_value, 4>>;

		bool is_float_zero(const component_value& value)
		{
			return value && !(*value & 0x7FFFFFFFu);
		}

		bool is_value(const component_value& value, const std::uint32_t expected)
		{
			return value && *value == expected;
		}

		std::uint32_t get_dot_size(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_DP2 ? 2 : opcode == D3D10_SB_OPCODE_DP3 ? 3 : opcode == D3D10_SB_OPCODE_DP4 ? 4 : 0;
		}

		component_value fold_float(const std::uint32_t opcode, const float a, const float b, const float c)
		{
			const auto number = [](const float value) -> component_value
			{
				return std::isfinite(value) ? component_value(std::bit_cast<std::uint32_t>(value)) : std::nullopt;
			};

			const auto boolean = [](const bool value) -> component_value
			{
				return value ? 0xFFFFFFFFu : 0u;
			};

			switch (opcode)
			{
			case D3D10_SB_OPCODE_ADD:
				return number(a + b);
			case D3D10_SB_OPCODE_MUL:
				return number(a * b);
			case D3D10_SB_OPCODE_MAD:
				return number(a * b + c);
			case D3D10_SB_OPCODE_DIV:
				return number(a / b);
			case D3D10_SB_OPCODE_MIN:
				return number(std::min(a, b));
			case D3D10_SB_OPCODE_MAX:
				return number(std::max(a, b));
			case D3D10_SB_OPCODE_EQ:
				return boolean(a == b);
			case D3D10_SB_OPCODE_NE:
				return boolean(a != b);
			case D3D10_SB_OPCODE_LT:
				return boolean(a < b);
			case D3D10_SB_OPCODE_GE:
				return boolean(a >= b);
			case D3D10_SB_OPCODE_SQRT:
				return number(std::sqrt(a));
			case D3D10_SB_OPCODE_RSQ:
				return number(1.0f / std::sqrt(a));
			case D3D11_SB_OPCODE_RCP:
				return number(1.0f / a);
			case D3D10_SB_OPCODE_EXP:
				return number(std::exp2(a));
			case D3D10_SB_OPCODE_LOG:
				return number(std::log2(a));
			case D3D10_SB_OPCODE_FRC:
				return number(a - std::floor(a));
			case D3D10_SB_OPCODE_ROUND_NI:
				return number(std::floor(a));
			case D3D10_SB_OPCODE_ROUND_PI:
				return number(std::ceil(a));
			case D3D10_SB_OPCODE_ROUND_Z:
				return number(std::trunc(a));
			case D3D10_SB_OPCODE_FTOI:
				return std::abs(a) < 2147483648.0f ? component_value(static_cast<std::uint32_t>(static_cast<std::int32_t>(a))) : std::nullopt;
			case D3D10_SB_OPCODE_FTOU:
				return a < 4294967296.0f ? component_value(a > 0.0f ? static_cast<std::uint32_t>(a) : 0u) : std::nullopt;
			default:
				return {};
			}
		}

		component_value fold_integer(const std::uint32_t opcode, const std::uint32_t a, const std::uint32_t b, const std::uint32_t c)
		{
			const auto boolean = [](const bool value) -> component_value
			{
				return value ? 0xFFFFFFFFu : 0u;
			};

			const auto signed_a = static_cast<std::int32_t>(a);
			const auto signed_b = static_cast<std::int32_t>(b);
			switch (opcode)
			{
			case D3D10_SB_OPCODE_IADD:
				return a + b;
			case D3D10_SB_OPCODE_IMUL:
			case D3D10_SB_OPCODE_UMUL:
				return a * b;
			case D3D10_SB_OPCODE_IMAD:
			case D3D10_SB_OPCODE_UMAD:
				return a * b + c;
			case D3D10_SB_OPCODE_IEQ:
				return boolean(a == b);
			case D3D10_SB_OPCODE_INE:
				return boolean(a != b);
			case D3D10_SB_OPCODE_ILT:
				return boolean(signed_a < signed_b);
			case D3D10_SB_OPCODE_IGE:
				return boolean(signed_a >= signed_b);
			case D3D10_SB_OPCODE_ULT:
				return boolean(a < b);
			case D3D10_SB_OPCODE_UGE:
				return boolean(a >= b);
			case D3D10_SB_OPCODE_IMIN:
				return static_cast<std::uint32_t>(std::min(signed_a, signed_b));
			case D3D10_SB_OPCODE_IMAX:
				return static_cast<std::uint32_t>(std::max(signed_a, signed_b));
			case D3D10_SB_OPCODE_UMIN:
				return std::min(a, b);
			case D3D10_SB_OPCODE_UMAX:
				return std::max(a, b);
			case D3D10_SB_OPCODE_AND:
				return a & b;
			case D3D10_SB_OPCODE_OR:
				return a | b;
			case D3D10_SB_OPCODE_XOR:
				return a ^ b;
			case D3D10_SB_OPCODE_NOT:
				return ~a;
			case D3D10_SB_OPCODE_INEG:
				return 0u - a;
			case D3D10_SB_OPCODE_ISHL:
				return a << (b & 31);
			case D3D10_SB_OPCODE_USHR:
				return a >> (b & 31);
			case D3D10_SB_OPCODE_ISHR:
				return static_cast<std::uint32_t>(signed_a >> (b & 31));
			case D3D10_SB_OPCODE_ITOF:
				return std::bit_cast<std::uint32_t>(static_cast<float>(signed_a));
			case D3D10_SB_OPCODE_UTOF:
				return std::bit_cast<std::uint32_t>(static_cast<float>(a));
			case D3D11_SB_OPCODE_UBFE:
			{
				const auto width = a & 31;
				const auto shifted = c >> (b & 31);
				return width ? shifted & ((1u << width) - 1) : 0;
			}
			case D3D11_SB_OPCODE_F16TOF32:
				return std::bit_cast<std::uint32_t>(zonetool::half_float::half_to_float(static_cast<std::uint16_t>(a)));
			default:
				return {};
			}
		}

		component_value fold_partial(const std::uint32_t opcode, const std::array<component_value, 3>& sources) // one source decides the result
		{
			const auto& [a, b, c] = sources;
			switch (opcode)
			{
			case D3D10_SB_OPCODE_MUL:
				return is_float_zero(a) || is_float_zero(b) ? component_value(0) : std::nullopt;
			case D3D10_SB_OPCODE_MAD:
				return is_float_zero(a) || is_float_zero(b) ? c : std::nullopt;
			case D3D10_SB_OPCODE_AND:
				return is_value(a, 0) || is_value(b, 0) ? component_value(0) : std::nullopt;
			case D3D10_SB_OPCODE_OR:
				return is_value(a, 0xFFFFFFFF) || is_value(b, 0xFFFFFFFF) ? component_value(0xFFFFFFFF) : std::nullopt;
			case D3D10_SB_OPCODE_ULT:
				return is_value(b, 0) ? component_value(0) : std::nullopt;
			case D3D10_SB_OPCODE_UGE:
				return is_value(b, 0) ? component_value(0xFFFFFFFF) : std::nullopt;
			case D3D10_SB_OPCODE_MOVC:
				return a ? *a ? b : c : std::nullopt;
			default:
				return {};
			}
		}

		std::uint32_t get_source_count(const std::uint32_t opcode) // 0 for instructions that do not work by component
		{
			switch (opcode)
			{
			case D3D10_SB_OPCODE_MOV:
			case D3D10_SB_OPCODE_SQRT:
			case D3D10_SB_OPCODE_RSQ:
			case D3D11_SB_OPCODE_RCP:
			case D3D10_SB_OPCODE_EXP:
			case D3D10_SB_OPCODE_LOG:
			case D3D10_SB_OPCODE_FRC:
			case D3D10_SB_OPCODE_ROUND_NI:
			case D3D10_SB_OPCODE_ROUND_PI:
			case D3D10_SB_OPCODE_ROUND_NE:
			case D3D10_SB_OPCODE_ROUND_Z:
			case D3D10_SB_OPCODE_FTOI:
			case D3D10_SB_OPCODE_FTOU:
			case D3D10_SB_OPCODE_NOT:
			case D3D10_SB_OPCODE_INEG:
			case D3D10_SB_OPCODE_ITOF:
			case D3D10_SB_OPCODE_UTOF:
			case D3D11_SB_OPCODE_F16TOF32:
			case D3D11_SB_OPCODE_F32TOF16:
				return 1;
			case D3D10_SB_OPCODE_ADD:
			case D3D10_SB_OPCODE_MUL:
			case D3D10_SB_OPCODE_DIV:
			case D3D10_SB_OPCODE_MIN:
			case D3D10_SB_OPCODE_MAX:
			case D3D10_SB_OPCODE_EQ:
			case D3D10_SB_OPCODE_NE:
			case D3D10_SB_OPCODE_LT:
			case D3D10_SB_OPCODE_GE:
			case D3D10_SB_OPCODE_IADD:
			case D3D10_SB_OPCODE_IMUL:
			case D3D10_SB_OPCODE_UMUL:
			case D3D10_SB_OPCODE_IEQ:
			case D3D10_SB_OPCODE_INE:
			case D3D10_SB_OPCODE_ILT:
			case D3D10_SB_OPCODE_IGE:
			case D3D10_SB_OPCODE_ULT:
			case D3D10_SB_OPCODE_UGE:
			case D3D10_SB_OPCODE_IMIN:
			case D3D10_SB_OPCODE_IMAX:
			case D3D10_SB_OPCODE_UMIN:
			case D3D10_SB_OPCODE_UMAX:
			case D3D10_SB_OPCODE_AND:
			case D3D10_SB_OPCODE_OR:
			case D3D10_SB_OPCODE_XOR:
			case D3D10_SB_OPCODE_ISHL:
			case D3D10_SB_OPCODE_USHR:
			case D3D10_SB_OPCODE_ISHR:
			case D3D10_SB_OPCODE_DP2:
			case D3D10_SB_OPCODE_DP3:
			case D3D10_SB_OPCODE_DP4:
				return 2;
			case D3D10_SB_OPCODE_MAD:
			case D3D10_SB_OPCODE_MOVC:
			case D3D10_SB_OPCODE_IMAD:
			case D3D10_SB_OPCODE_UMAD:
			case D3D11_SB_OPCODE_UBFE:
				return 3;
			case D3D11_SB_OPCODE_BFI:
				return 4;
			default:
				return 0;
			}
		}

		class constant_folder
		{
		public:
			explicit constant_folder(const instruction_list& list)
				: instructions(list), values(count_temps(list))
			{
			}

			instruction_list run()
			{
				this->walk(0, this->instructions.size());
				return std::move(this->result);
			}

		private:
			const instruction_list& instructions;
			temp_values values;
			instruction_list result;

			component_value read(const operand_t& operand, const std::uint32_t component, const bool is_integer) const
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
				{
					const auto is_vector = operand.components.type == D3D10_SB_OPERAND_4_COMPONENT;
					return operand.immediate_values[is_vector ? component : 0].uint32;
				}

				if (operand.type != D3D10_SB_OPERAND_TYPE_TEMP)
				{
					return {};
				}

				const auto single = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE;
				const auto& value = this->values[operand.indices[0].value.uint32][operand.components.names[single ? 0 : component]];
				return value ? component_value(apply_modifiers(operand, *value, is_integer)) : std::nullopt;
			}

			void replace_known(operand_t& operand, const std::uint8_t components, const bool is_integer) const
			{
				for (auto& index : operand.indices)
				{
					if (!index.extra_operand)
					{
						continue;
					}

					index.extra_operand = std::make_shared<operand_t>(*index.extra_operand);
					const auto value = this->read(*index.extra_operand, 0, true);
					if (value)
					{
						const auto base = index.representation == D3D10_SB_OPERAND_INDEX_RELATIVE ? 0 : index.value.uint32;
						index.representation = D3D10_SB_OPERAND_INDEX_IMMEDIATE32;
						index.value.uint32 = base + *value;
						index.extra_operand = nullptr;
					}
				}

				if (operand.type != D3D10_SB_OPERAND_TYPE_TEMP || is_destination(operand))
				{
					return;
				}

				literal_row row{};
				for (auto i = 0u; i < row.size(); i++)
				{
					if (!(components & (1u << i)))
					{
						continue;
					}

					const auto value = this->read(operand, i, is_integer);
					if (!value)
					{
						return;
					}

					row[i] = *value;
				}

				const auto single = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE;
				operand = single ? uint_literal(row[std::countr_zero(static_cast<std::uint32_t>(components))]) : uint_literals(row[0], row[1], row[2], row[3]);
			}

			void forget(const std::size_t begin, const std::size_t end)
			{
				for (auto i = begin; i < end; i++)
				{
					for (const auto& write : get_effect(this->instructions[i]).writes)
					{
						for (auto component = 0u; component < 4; component++)
						{
							if (write.mask & (1u << component))
							{
								this->values[write.temp][component] = {};
							}
						}
					}
				}
			}

			void merge(const temp_values& other)
			{
				for (auto i = 0u; i < this->values.size(); i++)
				{
					for (auto component = 0u; component < 4; component++)
					{
						if (this->values[i][component] != other[i][component])
						{
							this->values[i][component] = {};
						}
					}
				}
			}

			component_value evaluate_insert(const instruction_t& instruction, const std::uint32_t component) const
			{
				std::array<std::uint32_t, 4> sources{};
				for (auto i = 0u; i < sources.size(); i++)
				{
					const auto value = this->read(instruction.operands[i + 1], component, true);
					if (!value)
					{
						return {};
					}

					sources[i] = *value;
				}

				const auto& [width, offset, source, base] = sources;
				const auto mask = ((1u << (width & 31)) - 1) << (offset & 31);
				return ((source << (offset & 31)) & mask) | (base & ~mask);
			}

			component_value evaluate(const instruction_t& instruction, const std::size_t first_source, const std::uint32_t component) const
			{
				const auto opcode = instruction.opcode.type;
				if (opcode == D3D11_SB_OPCODE_BFI)
				{
					return this->evaluate_insert(instruction, component);
				}

				const auto is_integer = is_integer_instruction(instruction);
				const auto count = get_source_count(opcode);
				component_value value;
				if (const auto size = get_dot_size(opcode))
				{
					auto sum = 0.0f;
					for (auto i = 0u; i < size; i++)
					{
						const auto a = this->read(instruction.operands[first_source], i, false);
						const auto b = this->read(instruction.operands[first_source + 1], i, false);
						if (is_float_zero(a) || is_float_zero(b))
						{
							continue;
						}

						if (!a || !b)
						{
							return {};
						}

						sum += std::bit_cast<float>(*a) * std::bit_cast<float>(*b);
					}

					value = std::bit_cast<std::uint32_t>(sum);
				}
				else
				{
					std::array<component_value, 3> sources;
					for (auto i = 0u; i < count; i++)
					{
						sources[i] = this->read(instruction.operands[first_source + i], component, is_integer);
					}

					value = fold_partial(opcode, sources);
					if (!value && std::ranges::count_if(sources, &component_value::has_value) == count)
					{
						const auto a = sources[0].value_or(0);
						const auto b = sources[1].value_or(0);
						const auto c = sources[2].value_or(0);
						value = opcode == D3D10_SB_OPCODE_MOV ? component_value(a) : fold_integer(opcode, a, b, c);
						if (!value)
						{
							value = fold_float(opcode, std::bit_cast<float>(a), std::bit_cast<float>(b), std::bit_cast<float>(c));
						}
					}
				}

				if (value && (instruction.opcode.controls & control_saturate))
				{
					value = std::bit_cast<std::uint32_t>(std::clamp(std::bit_cast<float>(*value), 0.0f, 1.0f));
				}

				return value;
			}

			void simplify(instruction_t& instruction, const std::uint8_t written) const
			{
				const auto all = [&](const std::size_t operand, const auto& accept)
				{
					for (auto i = 0u; i < 4; i++)
					{
						const auto value = written & (1u << i) ? this->read(instruction.operands[operand], i, false) : component_value(0);
						if ((written & (1u << i)) && !accept(value))
						{
							return false;
						}
					}

					return true;
				};

				const auto keep = [&](const std::size_t operand)
				{
					const auto source = instruction.operands[operand];
					instruction.opcode.type = D3D10_SB_OPCODE_MOV;
					instruction.operands.resize(1);
					instruction.operands.emplace_back(source);
				};

				const auto is_one = [](const component_value& value) { return is_value(value, std::bit_cast<std::uint32_t>(1.0f)); };
				const auto is_true = [](const component_value& value) { return value && *value; };
				const auto is_false = [](const component_value& value) { return is_value(value, 0); };
				const auto is_full = [](const component_value& value) { return is_value(value, 0xFFFFFFFF); };
				switch (instruction.opcode.type)
				{
				case D3D10_SB_OPCODE_MOVC:
					if (all(1, is_true))
					{
						keep(2);
					}
					else if (all(1, is_false))
					{
						keep(3);
					}
					break;
				case D3D10_SB_OPCODE_MUL:
					if (all(1, is_one))
					{
						keep(2);
					}
					else if (all(2, is_one))
					{
						keep(1);
					}
					break;
				case D3D10_SB_OPCODE_ADD:
					if (all(1, is_float_zero))
					{
						keep(2);
					}
					else if (all(2, is_float_zero))
					{
						keep(1);
					}
					break;
				case D3D10_SB_OPCODE_MAD:
					if (all(1, is_float_zero) || all(2, is_float_zero))
					{
						keep(3);
					}
					break;
				case D3D10_SB_OPCODE_AND:
					if (all(1, is_full))
					{
						keep(2);
					}
					else if (all(2, is_full))
					{
						keep(1);
					}
					break;
				case D3D10_SB_OPCODE_OR:
					if (all(1, is_false))
					{
						keep(2);
					}
					else if (all(2, is_false))
					{
						keep(1);
					}
					break;
				default:
					break;
				}
			}

			void visit(instruction_t instruction)
			{
				const auto is_integer = is_integer_instruction(instruction);
				const auto by_component = get_source_count(instruction.opcode.type) != 0;
				const auto first_source = static_cast<std::size_t>(std::ranges::find_if(instruction.operands, [](const operand_t& operand)
				{
					return !is_destination(operand);
				}) - instruction.operands.begin());

				std::array<component_value, 4> folded;
				const auto* target = by_component && first_source ? &instruction.operands[first_source - 1] : nullptr;
				const auto written = target && target->components.type == D3D10_SB_OPERAND_4_COMPONENT ? target->components.mask : std::uint8_t{};
				auto complete = written != 0 && target->type == D3D10_SB_OPERAND_TYPE_TEMP;
				for (auto i = 0u; i < 4; i++)
				{
					if (written & (1u << i))
					{
						folded[i] = this->evaluate(instruction, first_source, i);
						complete &= folded[i].has_value();
					}
				}

				if (complete)
				{
					const auto destination = *target;
					instruction.opcode = {};
					instruction.opcode.type = D3D10_SB_OPCODE_MOV;
					instruction.operands = {destination, uint_literals(folded[0].value_or(0), folded[1].value_or(0), folded[2].value_or(0), folded[3].value_or(0))};
				}
				else
				{
					if (written && first_source == 1)
					{
						this->simplify(instruction, written);
					}

					const auto dot_size = get_dot_size(instruction.opcode.type);
					const auto positions = dot_size ? static_cast<std::uint8_t>((1u << dot_size) - 1) : written ? written : std::uint8_t{0xF};
					for (auto& operand : instruction.operands)
					{
						if (is_resource_operand(operand))
						{
							continue;
						}

						this->replace_known(operand, positions, is_integer);
					}
				}

				for (const auto& write : get_effect(instruction).writes)
				{
					for (auto i = 0u; i < 4; i++)
					{
						if (write.mask & (1u << i))
						{
							const auto from_target = target && target->type == D3D10_SB_OPERAND_TYPE_TEMP;
							this->values[write.temp][i] = from_target ? folded[i] : std::nullopt;
						}
					}
				}

				this->result.emplace_back(std::move(instruction));
			}

			static bool is_resource_operand(const operand_t& operand)
			{
				return operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE || operand.type == D3D10_SB_OPERAND_TYPE_SAMPLER
					|| operand.type == D3D11_SB_OPERAND_TYPE_UNORDERED_ACCESS_VIEW;
			}

			component_value test(const instruction_t& instruction) const
			{
				const auto value = this->read(instruction.operands[0], 0, true);
				const auto nonzero = (instruction.opcode.controls & control_test_nonzero) != 0;
				return value ? component_value((*value != 0) == nonzero ? 1 : 0) : std::nullopt;
			}

			bool walk_if(const std::size_t begin, const std::size_t end)
			{
				const auto middle = find_block_else(this->instructions, begin, end);
				const auto& opener = this->instructions[begin];
				if (const auto taken = this->test(opener))
				{
					return *taken ? this->walk(begin + 1, middle.value_or(end)) : middle && this->walk(*middle + 1, end);
				}

				this->result.emplace_back(opener);
				const auto entry = this->values;
				const auto first_ends = this->walk(begin + 1, middle.value_or(end));
				const auto first_values = std::exchange(this->values, entry);
				auto second_ends = false;
				if (middle)
				{
					this->result.emplace_back(this->instructions[*middle]);
					second_ends = this->walk(*middle + 1, end);
				}

				this->result.emplace_back(this->instructions[end]);
				if (second_ends)
				{
					this->values = first_values;
				}
				else if (!first_ends)
				{
					this->merge(first_values);
				}

				return first_ends && second_ends;
			}

			void walk_loop(const std::size_t begin, const std::size_t end)
			{
				this->forget(begin, end);
				const auto entry = this->values;
				const auto first = this->result.size();
				this->result.emplace_back(this->instructions[begin]);
				this->walk(begin + 1, end);
				const auto exits_at_once = this->result.size() == first + 2 && this->result.back().opcode.type == D3D10_SB_OPCODE_BREAK;
				if (exits_at_once)
				{
					this->result.resize(first);
				}
				else
				{
					this->result.emplace_back(this->instructions[end]);
				}

				this->values = entry;
			}

			void walk_switch(const std::size_t begin, const std::size_t end)
			{
				this->forget(begin, end);
				this->visit(this->instructions[begin]);
				const auto entry = this->values;
				for (auto i = begin + 1; i < end;)
				{
					this->result.emplace_back(this->instructions[i++]); // label
					const auto body = i;
					while (i < end && !is_label(this->instructions[i]))
					{
						i = opens_block(this->instructions[i]) ? find_block_end(this->instructions, i) + 1 : i + 1;
					}

					this->values = entry;
					this->walk(body, i);
				}

				this->values = entry;
				this->result.emplace_back(this->instructions[end]);
			}

			static bool is_label(const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_CASE || instruction.opcode.type == D3D10_SB_OPCODE_DEFAULT;
			}

			bool walk(const std::size_t begin, const std::size_t end) // true when the code always jumps away
			{
				for (auto i = begin; i < end; i++)
				{
					const auto& instruction = this->instructions[i];
					if (is_declaration(instruction))
					{
						this->result.emplace_back(instruction);
						continue;
					}

					switch (instruction.opcode.type)
					{
					case D3D10_SB_OPCODE_IF:
					{
						const auto block_end = find_block_end(this->instructions, i);
						if (this->walk_if(i, block_end))
						{
							return true;
						}

						i = block_end;
						break;
					}
					case D3D10_SB_OPCODE_LOOP:
					{
						const auto block_end = find_block_end(this->instructions, i);
						this->walk_loop(i, block_end);
						i = block_end;
						break;
					}
					case D3D10_SB_OPCODE_SWITCH:
					{
						const auto block_end = find_block_end(this->instructions, i);
						this->walk_switch(i, block_end);
						i = block_end;
						break;
					}
					case D3D10_SB_OPCODE_BREAKC:
					case D3D10_SB_OPCODE_CONTINUEC:
					{
						const auto taken = this->test(instruction);
						if (!taken)
						{
							this->result.emplace_back(instruction);
							break;
						}

						if (*taken)
						{
							auto jump = instruction;
							jump.opcode = {};
							jump.opcode.type = static_cast<std::uint16_t>(instruction.opcode.type == D3D10_SB_OPCODE_BREAKC ? D3D10_SB_OPCODE_BREAK : D3D10_SB_OPCODE_CONTINUE);
							jump.operands.clear();
							this->result.emplace_back(jump);
							return true;
						}
						break;
					}
					case D3D10_SB_OPCODE_DISCARD:
						if (!is_value(this->test(instruction), 0))
						{
							this->result.emplace_back(instruction);
						}
						break;
					case D3D10_SB_OPCODE_BREAK:
					case D3D10_SB_OPCODE_CONTINUE:
					case D3D10_SB_OPCODE_RET:
						this->result.emplace_back(instruction);
						return true;
					default:
						this->visit(instruction);
						break;
					}
				}

				return false;
			}
		};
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

	void fold_constants(instruction_list& instructions)
	{
		for (auto size = instructions.size() + 1; instructions.size() < size;)
		{
			size = instructions.size();
			instructions = constant_folder(instructions).run();
			remove_dead_code(instructions);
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
			if (!is_declaration(instruction))
			{
				std::ranges::for_each(instruction.operands, add);
			}
		}

		return result;
	}

	std::size_t first_code(const instruction_list& instructions)
	{
		const auto first = std::ranges::find_if(instructions, [](const instruction_t& instruction)
		{
			return !is_declaration(instruction);
		});

		return static_cast<std::size_t>(first - instructions.begin());
	}

	literal_row float_row(const float x, const float y, const float z, const float w)
	{
		return {std::bit_cast<std::uint32_t>(x), std::bit_cast<std::uint32_t>(y), std::bit_cast<std::uint32_t>(z), std::bit_cast<std::uint32_t>(w)};
	}

	void replace_range(instruction_list& instructions, const std::size_t begin, const std::size_t end, const instruction_list& code)
	{
		instructions.erase(instructions.begin() + begin, instructions.begin() + end);
		instructions.insert(instructions.begin() + begin, code.begin(), code.end());
	}

	void replace_constant(instruction_list& instructions, const constant_row& constant, const literal_row& values)
	{
		for (auto& instruction : instructions)
		{
			if (is_declaration(instruction))
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				replace_constant(operand, constant, values, is_integer_instruction(instruction));
			}
		}
	}

	void replace_constant(instruction_list& instructions, const constant_row& constant, const constant_row& value)
	{
		for (auto& instruction : instructions)
		{
			if (is_declaration(instruction))
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				relocate_constant_row(operand, constant.buffer, constant.row, value.row, value.buffer);
			}
		}
	}

	void redirect_constant(instruction_list& instructions, const constant_row& constant, const std::uint32_t temp)
	{
		for (auto& instruction : instructions)
		{
			if (is_declaration(instruction))
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == constant.buffer
					&& operand.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && operand.indices[1].value.uint32 == constant.row)
				{
					operand = as_temp(operand, temp);
				}
			}
		}
	}

	void remove_unused_declarations(instruction_list& instructions)
	{
		const auto usage = collect_usage(instructions);
		std::set<std::pair<std::uint32_t, std::uint32_t>> declared;
		std::erase_if(instructions, [&](const instruction_t& instruction)
		{
			if (!is_declaration(instruction) || instruction.operands.empty())
			{
				return false;
			}

			const auto slot = instruction.operands[0].indices[0].value.uint32;
			switch (instruction.operands[0].type)
			{
			case D3D10_SB_OPERAND_TYPE_RESOURCE:
				return !usage.textures.contains(slot) || !declared.emplace(instruction.operands[0].type, slot).second;
			case D3D10_SB_OPERAND_TYPE_SAMPLER:
				return !usage.samplers.contains(slot) || !declared.emplace(instruction.operands[0].type, slot).second;
			case D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER:
				return !usage.rows.contains(slot) && !usage.whole_buffers.contains(slot);
			default:
				return false;
			}
		});

		std::map<std::uint32_t, std::uint32_t> missing_buffers;
		for (const auto& [slot, rows] : usage.rows)
		{
			missing_buffers[slot] = *rows.rbegin() + 1;
		}

		for (auto& instruction : instructions)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER)
			{
				continue;
			}

			auto& size = instruction.operands[0].indices[1].value.uint32;
			const auto slot = instruction.operands[0].indices[0].value.uint32;
			const auto rows = missing_buffers.find(slot);
			if (rows != missing_buffers.end())
			{
				size = usage.whole_buffers.contains(slot) ? std::max(size, rows->second) : rows->second;
				missing_buffers.erase(rows);
			}
		}

		for (const auto& [slot, rows] : missing_buffers)
		{
			const auto declaration = assemble([&](auto& a)
			{
				a.dcl_constantbuffer(asm_::cb(slot, rows), asm_::immediate_indexed);
			});

			instructions.insert(instructions.begin() + first_code(instructions), declaration.begin(), declaration.end());
		}
	}

	bool reads_resource(const instruction_t& instruction, const std::uint32_t slot)
	{
		return !is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return is_resource(operand, slot);
		});
	}

	bool reads_temp(const instruction_t& instruction, const std::uint32_t temp, const std::uint8_t mask)
	{
		if (is_declaration(instruction))
		{
			return false;
		}

		const auto written = !instruction.operands.empty() && is_destination(instruction.operands[0]) ? instruction.operands[0].components.mask : std::uint8_t{0xF};
		return std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP && !is_destination(operand) && operand.indices[0].value.uint32 == temp
				&& (read_components(operand, written, instruction.opcode.type) & mask);
		});
	}

	bool writes_temp(const instruction_t& instruction, const std::uint32_t temp, const std::uint8_t mask)
	{
		return !is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP && is_destination(operand) && operand.indices[0].value.uint32 == temp
				&& (operand.components.mask & mask);
		});
	}

	bool reads_constant(const instruction_t& instruction, const constant_row& constant)
	{
		return !is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == constant.buffer
				&& operand.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && operand.indices[1].value.uint32 == constant.row;
		});
	}

	bool is_structured_load(const instruction_t& instruction, const std::uint32_t slot)
	{
		return instruction.opcode.type == D3D11_SB_OPCODE_LD_STRUCTURED && is_resource(instruction.operands[3], slot);
	}

	std::uint32_t literal_offset(const operand_t& operand)
	{
		if (operand.type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
		{
			throw std::runtime_error("structured load has a dynamic offset");
		}

		return operand.immediate_values[0].uint32;
	}

	std::size_t find_block_end(const instruction_list& instructions, const std::size_t begin)
	{
		auto depth = 0;
		for (auto i = begin; i < instructions.size(); i++)
		{
			switch (instructions[i].opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
				depth++;
				break;
			case D3D10_SB_OPCODE_ENDIF:
			case D3D10_SB_OPCODE_ENDLOOP:
			case D3D10_SB_OPCODE_ENDSWITCH:
				if (--depth == 0)
				{
					return i;
				}
				break;
			default:
				break;
			}
		}

		throw std::runtime_error("shader block has no end");
	}

	std::optional<std::size_t> find_block_else(const instruction_list& instructions, const std::size_t begin, const std::size_t end)
	{
		for (auto i = begin + 1; i < end; i++)
		{
			switch (instructions[i].opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
				i = find_block_end(instructions, i);
				break;
			case D3D10_SB_OPCODE_ELSE:
				return i;
			default:
				break;
			}
		}

		return {};
	}

	instruction_list get_else_code(const instruction_list& instructions, const std::size_t begin, const std::size_t end)
	{
		const auto else_position = find_block_else(instructions, begin, end);
		return else_position ? instruction_list(instructions.begin() + *else_position + 1, instructions.begin() + end) : instruction_list{};
	}

	alys::shader::operand_proxy constant_operand(const constant_row& constant)
	{
		return asm_::cb(constant.buffer, constant.row);
	}

	void emit_bytes_to_dword(alys::shader::assembler& a, const std::uint32_t temp)
	{
		const auto value = asm_::r(temp);
		a.mad(value.select("xyzw"), value.select("xyzw"), asm_::l(255.0f, 255.0f, 255.0f, 255.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
		a.ftou(value.select("xyzw"), value.select("xyzw"));
		a.ishl(value.select("yzw"), value.select("xyzw"), uint_literals(0, 8, 16, 24));
		a.or_(value.select("xz"), value.select("xxzx"), value.select("yxwx"));
		a.or_(value.select("x"), value.select("x"), value.select("z"));
	}

	void emit_halves_to_dwords(alys::shader::assembler& a, const std::uint32_t temp)
	{
		const auto value = asm_::r(temp);
		a.mad(value.select("xyzw"), value.select("xyzw"), asm_::l(65535.0f, 65535.0f, 65535.0f, 65535.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
		a.ftou(value.select("xyzw"), value.select("xyzw"));
		a.ishl(value.select("yw"), value.select("xyzw"), uint_literals(0, 16, 0, 16));
		a.or_(value.select("xy"), value.select("xzxx"), value.select("ywyy"));
	}

	std::uint32_t add_temps(instruction_list& instructions, const std::uint32_t count)
	{
		const auto declaration = std::ranges::find_if(instructions, [](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS;
		});

		if (declaration == instructions.end())
		{
			insert_prologue(instructions, assemble([&](auto& a)
			{
				a.dcl_temps(count);
			}));

			return 0;
		}

		auto& temps = declaration->operands[0].custom.u.value;
		const auto first = temps;
		temps += count;
		return first;
	}

	void compact_temps(instruction_list& instructions)
	{
		std::map<std::uint32_t, std::uint32_t> used;
		const std::function<void(operand_t&, bool)> visit = [&](operand_t& operand, const bool rename)
		{
			for (auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					index.extra_operand = std::make_shared<operand_t>(*index.extra_operand); // copies share it
					visit(*index.extra_operand, rename);
				}
			}

			if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
			{
				auto& temp = operand.indices[0].value.uint32;
				if (rename)
				{
					temp = used.at(temp);
				}
				else
				{
					used.emplace(temp, 0);
				}
			}
		};

		const auto visit_all = [&](const bool rename)
		{
			for (auto& instruction : instructions)
			{
				if (!is_declaration(instruction))
				{
					for (auto& operand : instruction.operands)
					{
						visit(operand, rename);
					}
				}
			}
		};

		visit_all(false);
		auto next = 0u;
		for (auto& temp : used | std::views::values)
		{
			temp = next++;
		}

		visit_all(true);
		std::erase_if(instructions, [&](instruction_t& instruction)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_DCL_TEMPS)
			{
				return false;
			}

			instruction.operands[0].custom.u.value = next;
			return next == 0;
		});
	}

	void insert_prologue(instruction_list& instructions, const instruction_list& code)
	{
		instructions.insert(instructions.begin() + first_code(instructions), code.begin(), code.end());
	}

	void replace_input(instruction_list& instructions, const std::uint32_t input, const std::uint32_t temp)
	{
		std::erase_if(instructions, [&](const instruction_t& instruction)
		{
			return is_input_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == input;
		});

		for (auto& instruction : instructions)
		{
			if (!is_declaration(instruction))
			{
				for (auto& operand : instruction.operands)
				{
					redirect_input(operand, input, temp);
				}
			}
		}
	}

	void relocate_slots(instruction_list& instructions, const std::uint32_t operand_type, const std::map<std::uint32_t, std::uint32_t>& slots)
	{
		for (auto& instruction : instructions)
		{
			for (auto& operand : instruction.operands)
			{
				const auto slot = operand.type == operand_type ? slots.find(operand.indices[0].value.uint32) : slots.end();
				if (slot != slots.end())
				{
					operand.indices[0].value.uint32 = slot->second;
				}
			}
		}
	}

	bool has_signature_element(alys::shader::shader_object& shader, const std::uint32_t chunk, const std::string& name, const std::uint32_t index)
	{
		return std::ranges::any_of(shader.get_signatures()[chunk], [&](const signature_element& element)
		{
			return element.name == name && element.semantic_index == index;
		});
	}

	void check_operands(const instruction_list& instructions, const std::string& name)
	{
		for (const auto& instruction : instructions)
		{
			if (is_declaration(instruction))
			{
				continue;
			}

			const auto unselected = std::ranges::any_of(instruction.operands, [](const operand_t& operand)
			{
				const auto is_register = operand.type == D3D10_SB_OPERAND_TYPE_TEMP || operand.type == D3D10_SB_OPERAND_TYPE_INPUT
					|| operand.type == D3D10_SB_OPERAND_TYPE_INDEXABLE_TEMP || operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER;
				return is_register && operand.components.type == D3D10_SB_OPERAND_4_COMPONENT
					&& operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE && !operand.components.mask;
			});

			if (unselected)
			{
				throw std::runtime_error(utils::string::va("shader \"%s\" has a register without components", name.data()));
			}
		}
	}

	void check_program(const std::string& program, const std::string& name)
	{
		if (!utils::shader_compiler::is_valid(program))
		{
			throw std::runtime_error(utils::string::va("shader \"%s\" is not a valid program", name.data()));
		}
	}

	void check_linkage(alys::shader::shader_object& vertex, alys::shader::shader_object& pixel, const std::string& name)
	{
		const auto& outputs = vertex.get_signatures()[alys::shader::chunk_osgn];
		for (const auto& input : pixel.get_signatures()[alys::shader::chunk_isgn])
		{
			if (input.name == "SV_IsFrontFace" || input.name == "SV_SampleIndex" || input.name == "SV_PrimitiveID")
			{
				continue;
			}

			const auto output = std::ranges::find_if(outputs, [&](const signature_element& element)
			{
				return element.name == input.name && element.semantic_index == input.semantic_index;
			});

			if (output == outputs.end() || output->register_ != input.register_ || (input.rw_mask & ~output->mask))
			{
				throw std::runtime_error(utils::string::va("shader \"%s\" reads %s%u, which the vertex shader does not write", name.data(),
					input.name.data(), input.semantic_index));
			}
		}
	}

	bool reads_input(const instruction_t& instruction, const std::uint32_t input)
	{
		return std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_INPUT && operand.indices[0].value.uint32 == input;
		});
	}

	std::uint32_t find_input(alys::shader::shader_object& shader, const char* name, const std::uint32_t index)
	{
		return find_signature_element(shader, alys::shader::chunk_isgn, [&](const signature_element& element)
		{
			return element.name == name && element.semantic_index == index;
		}, name).register_;
	}

	void collect_temps(const operand_t& operand, std::set<std::uint32_t>& temps)
	{
		for (const auto& index : operand.indices)
		{
			if (index.extra_operand)
			{
				collect_temps(*index.extra_operand, temps);
			}
		}

		if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
		{
			temps.insert(operand.indices[0].value.uint32);
		}
	}

	std::uint32_t find_free_slot(const instruction_list& instructions, const std::uint32_t type, std::set<std::uint32_t>& taken)
	{
		for (const auto& instruction : instructions)
		{
			if (is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == type)
			{
				taken.insert(instruction.operands[0].indices[0].value.uint32);
			}
		}

		auto slot = 0u;
		while (taken.contains(slot))
		{
			slot++;
		}

		taken.insert(slot);
		return slot;
	}

	namespace
	{
		void add_reads(const operand_t& operand, std::set<std::uint32_t>& reads)
		{
			for (const auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					add_reads(*index.extra_operand, reads);
				}
			}

			if (operand.type != D3D10_SB_OPERAND_TYPE_TEMP || operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE)
			{
				return;
			}

			const auto count = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE ? 4 : 1;
			for (auto i = 0; i < count; i++)
			{
				reads.insert(operand.indices[0].value.uint32 * 4 + operand.components.names[i]);
			}
		}
	}

	void check_block_inputs(const instruction_list& code, const char* name)
	{
		std::set<std::uint32_t> written;
		for (const auto& instruction : code)
		{
			std::set<std::uint32_t> reads;
			for (const auto& operand : instruction.operands)
			{
				add_reads(operand, reads);
			}

			for (const auto component : reads)
			{
				if (!written.contains(component))
				{
					throw std::runtime_error(utils::string::va("%s reads r%u.%c before writing it", name, component / 4, "xyzw"[component % 4]));
				}
			}

			for (const auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP && operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE)
				{
					for (auto component = 0u; component < 4; component++)
					{
						if (operand.components.mask & (1u << component))
						{
							written.insert(operand.indices[0].value.uint32 * 4 + component);
						}
					}
				}
			}
		}
	}
}
