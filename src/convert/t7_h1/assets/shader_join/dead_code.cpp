#include <std_include.hpp>
#include "dead_code.hpp"

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;

		constexpr std::uint32_t all_components = 15;
		constexpr std::uint32_t indexable_registers = 0x10000;

		void join(live_registers& to, const live_registers& from)
		{
			for (const auto& [index, components] : from)
			{
				to[index] |= components;
			}
		}

		bool is_temp(const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP || operand.type == D3D10_SB_OPERAND_TYPE_INDEXABLE_TEMP;
		}

		std::uint32_t register_of(const operand_t& operand)
		{
			return operand.indices[0].value.uint32 + (operand.type == D3D10_SB_OPERAND_TYPE_INDEXABLE_TEMP ? indexable_registers : 0);
		}

		bool is_loop(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_LOOP || opcode == D3D10_SB_OPCODE_SWITCH;
		}

		bool is_begin(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_IF || is_loop(opcode);
		}

		bool is_end(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_ENDIF || opcode == D3D10_SB_OPCODE_ENDLOOP || opcode == D3D10_SB_OPCODE_ENDSWITCH;
		}

		bool is_jump(const std::uint32_t opcode)
		{
			switch (opcode)
			{
			case D3D10_SB_OPCODE_BREAK:
			case D3D10_SB_OPCODE_BREAKC:
			case D3D10_SB_OPCODE_CONTINUE:
			case D3D10_SB_OPCODE_CONTINUEC:
			case D3D10_SB_OPCODE_CASE:
			case D3D10_SB_OPCODE_DEFAULT:
				return true;
			default:
				return false;
			}
		}

		bool has_effect(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_DISCARD || opcode == D3D10_SB_OPCODE_RET || opcode == D3D10_SB_OPCODE_RETC
				|| (opcode >= D3D11_SB_OPCODE_STORE_UAV_TYPED && opcode <= D3D11_SB_OPCODE_IMM_ATOMIC_UMIN && opcode != D3D11_SB_OPCODE_LD_RAW
					&& opcode != D3D11_SB_OPCODE_LD_STRUCTURED);
		}

		std::uint32_t destination_count(const std::uint32_t opcode)
		{
			switch (opcode)
			{
			case D3D10_SB_OPCODE_SINCOS:
			case D3D10_SB_OPCODE_UDIV:
			case D3D10_SB_OPCODE_IMUL:
			case D3D10_SB_OPCODE_UMUL:
			case D3D11_SB_OPCODE_UADDC:
			case D3D11_SB_OPCODE_USUBB:
			case D3D11_SB_OPCODE_SWAPC:
				return 2;
			default:
				return 1;
			}
		}

		bool is_componentwise(const std::uint32_t opcode)
		{
			switch (opcode)
			{
			case D3D10_SB_OPCODE_ADD:
			case D3D10_SB_OPCODE_AND:
			case D3D10_SB_OPCODE_DIV:
			case D3D10_SB_OPCODE_EQ:
			case D3D10_SB_OPCODE_EXP:
			case D3D10_SB_OPCODE_FRC:
			case D3D10_SB_OPCODE_FTOI:
			case D3D10_SB_OPCODE_FTOU:
			case D3D10_SB_OPCODE_GE:
			case D3D10_SB_OPCODE_IADD:
			case D3D10_SB_OPCODE_IEQ:
			case D3D10_SB_OPCODE_IGE:
			case D3D10_SB_OPCODE_ILT:
			case D3D10_SB_OPCODE_IMAD:
			case D3D10_SB_OPCODE_IMAX:
			case D3D10_SB_OPCODE_IMIN:
			case D3D10_SB_OPCODE_INE:
			case D3D10_SB_OPCODE_INEG:
			case D3D10_SB_OPCODE_ISHL:
			case D3D10_SB_OPCODE_ISHR:
			case D3D10_SB_OPCODE_ITOF:
			case D3D10_SB_OPCODE_LOG:
			case D3D10_SB_OPCODE_LT:
			case D3D10_SB_OPCODE_MAD:
			case D3D10_SB_OPCODE_MAX:
			case D3D10_SB_OPCODE_MIN:
			case D3D10_SB_OPCODE_MOV:
			case D3D10_SB_OPCODE_MOVC:
			case D3D10_SB_OPCODE_MUL:
			case D3D10_SB_OPCODE_NE:
			case D3D10_SB_OPCODE_NOT:
			case D3D10_SB_OPCODE_OR:
			case D3D10_SB_OPCODE_ROUND_NE:
			case D3D10_SB_OPCODE_ROUND_NI:
			case D3D10_SB_OPCODE_ROUND_PI:
			case D3D10_SB_OPCODE_ROUND_Z:
			case D3D10_SB_OPCODE_RSQ:
			case D3D10_SB_OPCODE_SQRT:
			case D3D10_SB_OPCODE_ULT:
			case D3D10_SB_OPCODE_UGE:
			case D3D10_SB_OPCODE_UMAX:
			case D3D10_SB_OPCODE_UMIN:
			case D3D10_SB_OPCODE_USHR:
			case D3D10_SB_OPCODE_UTOF:
			case D3D10_SB_OPCODE_XOR:
			case D3D11_SB_OPCODE_RCP:
				return true;
			default:
				return false;
			}
		}

		std::uint32_t read_components(const operand_t& operand, const std::uint32_t lanes)
		{
			switch (operand.components.selection_mode)
			{
			case D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE:
				return operand.components.mask;
			case D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE:
				return 1u << operand.components.names[0];
			default:
			{
				std::uint32_t mask = 0;
				for (auto i = 0u; i < 4; i++)
				{
					mask |= lanes & (1u << i) ? 1u << operand.components.names[i] : 0u;
				}
				return mask;
			}
			}
		}

		class remover
		{
		public:
			remover(const std::vector<instruction_t>& code, const live_registers& outputs)
				: code_(code), outputs_(outputs), kept_(code.size())
			{
			}

			std::vector<instruction_t> run()
			{
				auto live = this->outputs_;
				this->visit(0, this->code_.size(), live, {});

				std::vector<instruction_t> result;
				for (auto i = 0u; i < this->code_.size(); i++)
				{
					if (!this->kept_[i])
					{
						continue;
					}

					result.push_back(this->code_[i]);
					if (is_componentwise(this->code_[i].opcode.type))
					{
						result.back().operands[0].components.mask = static_cast<std::uint8_t>(this->kept_[i]);
					}
				}

				return result;
			}

		private:
			const std::vector<instruction_t>& code_;
			const live_registers& outputs_;
			std::vector<std::uint32_t> kept_; // written components

			std::size_t find_begin(std::size_t end) const
			{
				for (auto depth = 0;; end--)
				{
					const auto opcode = this->code_[end].opcode.type;
					depth += is_end(opcode) ? 1 : is_begin(opcode) ? -1 : 0;
					if (depth == 0)
					{
						return end;
					}
				}
			}

			std::optional<std::size_t> find_else(const std::size_t begin, const std::size_t end) const
			{
				auto depth = 0;
				for (auto i = begin + 1; i < end; i++)
				{
					const auto opcode = this->code_[i].opcode.type;
					if (depth == 0 && opcode == D3D10_SB_OPCODE_ELSE)
					{
						return i;
					}
					depth += is_begin(opcode) ? 1 : is_end(opcode) ? -1 : 0;
				}

				return {};
			}

			bool changes(const std::size_t begin, const std::size_t end, const live_registers& live) const
			{
				return std::any_of(this->code_.begin() + begin, this->code_.begin() + end, [&](const instruction_t& instruction)
				{
					const auto opcode = instruction.opcode.type;
					if (has_effect(opcode))
					{
						return true;
					}
					if (is_begin(opcode) || is_jump(opcode))
					{
						return false;
					}

					return std::ranges::any_of(instruction.operands | std::views::take(destination_count(opcode)), [&](const operand_t& operand)
					{
						const auto entry = is_temp(operand) ? live.find(register_of(operand)) : live.end();
						return operand.type == D3D10_SB_OPERAND_TYPE_OUTPUT || (entry != live.end() && (entry->second & operand.components.mask));
					});
				});
			}

			void read(const instruction_t& instruction, const std::size_t first, const std::uint32_t lanes, live_registers& live) const
			{
				for (auto i = 0u; i < instruction.operands.size(); i++)
				{
					auto operand = instruction.operands[i];
					const auto is_destination = i < first;
					for_each_operand(operand, [&](const operand_t& value)
					{
						if (is_temp(value) && (!is_destination || &value != &operand))
						{
							live[register_of(value)] |= read_components(value, &value == &operand ? lanes : all_components);
						}
					});
				}
			}

			void keep(const std::size_t index)
			{
				this->kept_[index] = all_components;
			}

			// Registers in "held" stay live in the whole block, because a jump can reach a reader of them.
			void visit(const std::size_t begin, const std::size_t end, live_registers& live, const live_registers& held)
			{
				for (auto i = end; i-- > begin;)
				{
					if (is_end(this->code_[i].opcode.type))
					{
						const auto start = this->find_begin(i);
						this->visit_block(start, i, live, held);
						i = start;
					}
					else
					{
						this->visit_instruction(i, live, held);
					}
				}
			}

			void visit_block(const std::size_t begin, const std::size_t end, live_registers& live, const live_registers& held)
			{
				const auto after = live;
				if (is_loop(this->code_[begin].opcode.type))
				{
					if (!this->changes(begin, end, live))
					{
						return;
					}

					for (auto changed = true; changed;)
					{
						auto inner_held = live;
						join(inner_held, held);
						auto inner = inner_held;
						this->visit(begin + 1, end, inner, inner_held);
						const auto before = live;
						join(live, inner);
						changed = live != before;
					}
				}
				else
				{
					const auto other = this->find_else(begin, end);
					auto first = after;
					auto second = after;
					this->visit(begin + 1, other.value_or(end), first, held);
					if (other)
					{
						this->visit(*other + 1, end, second, held);
					}
					live = first;
					join(live, second);

					const auto is_kept = [this](const std::size_t from, const std::size_t to) { return std::any_of(this->kept_.begin() + from, this->kept_.begin() + to, std::identity()); };
					if (other && is_kept(*other + 1, end))
					{
						this->keep(*other);
					}
				}

				if (std::none_of(this->kept_.begin() + begin + 1, this->kept_.begin() + end, std::identity()))
				{
					return;
				}

				this->keep(begin);
				this->keep(end);
				this->read(this->code_[begin], 0, all_components, live);
			}

			void visit_instruction(const std::size_t index, live_registers& live, const live_registers& held)
			{
				const auto& instruction = this->code_[index];
				const auto opcode = instruction.opcode.type;
				if (has_effect(opcode) || is_jump(opcode))
				{
					this->keep(index);
					if (opcode == D3D10_SB_OPCODE_RET || opcode == D3D10_SB_OPCODE_RETC)
					{
						join(live, this->outputs_);
					}
					this->read(instruction, 0, all_components, live);
					return;
				}

				std::uint32_t written = 0;
				const auto count = std::min<std::size_t>(destination_count(opcode), instruction.operands.size());
				for (auto i = 0u; i < count; i++)
				{
					const auto& destination = instruction.operands[i];
					const auto entry = is_temp(destination) ? live.find(register_of(destination)) : live.end();
					written |= entry == live.end() ? 0u : entry->second & destination.components.mask;
					if (destination.type == D3D10_SB_OPERAND_TYPE_OUTPUT)
					{
						written |= destination.components.mask;
					}
				}

				this->kept_[index] |= written;
				if (!this->kept_[index])
				{
					return;
				}

				for (auto i = 0u; i < count; i++)
				{
					const auto& destination = instruction.operands[i];
					if (destination.type != D3D10_SB_OPERAND_TYPE_TEMP)
					{
						continue;
					}

					const auto stays = held.find(register_of(destination));
					live[register_of(destination)] &= ~static_cast<std::uint32_t>(destination.components.mask) | (stays == held.end() ? 0u : stays->second);
				}

				this->read(instruction, count, is_componentwise(opcode) ? this->kept_[index] : all_components, live);
			}
		};
	}

	void for_each_operand(operand_t& operand, const std::function<void(operand_t&)>& callback)
	{
		callback(operand);
		for (auto i = 0u; i < operand.dimension; i++)
		{
			if (auto& extra = operand.indices[i].extra_operand)
			{
				extra = std::make_shared<operand_t>(*extra);
				for_each_operand(*extra, callback);
			}
		}
	}

	std::vector<instruction_t> remove_dead_code(const std::vector<instruction_t>& code, const live_registers& outputs)
	{
		return remover(code, outputs).run();
	}
}
