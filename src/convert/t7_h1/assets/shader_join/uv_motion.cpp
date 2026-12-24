#include <std_include.hpp>
#include "uv_motion.hpp"

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::shader_object;
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t rdef_chunk = 'FEDR';

		operand_t literal(const float value)
		{
			return detail::create_literal_operand(value, value, value, value);
		}

		struct uv_input
		{
			std::uint32_t slot;
			std::uint32_t first;
		};

		class uv_code
		{
		public:
			uv_code(const uv_motion& motion, const uv_input& input, const std::uint32_t first_temp)
				: motion_(motion), input_(input), result_(first_temp), work_(first_temp + 1), turn_(first_temp + 2)
			{
			}

			std::vector<instruction_t> build()
			{
				this->scroll();
				if (this->motion_.constants.contains("uvMotionToggle"))
				{
					this->flip();
				}

				return std::move(this->list_);
			}

		private:
			const uv_motion& motion_;
			uv_input input_;
			std::uint32_t result_;
			std::uint32_t work_;
			std::uint32_t turn_;
			std::vector<instruction_t> list_;

			void op(const std::uint32_t opcode, const std::uint32_t to, const std::uint32_t mask, std::vector<operand_t> sources, const bool saturate = false)
			{
				auto instruction = detail::create_instruction(opcode);
				instruction.opcode.controls |= saturate ? 1u << (13 - 11) : 0u;
				instruction.operands = {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {to})};
				instruction.operands.insert(instruction.operands.end(), sources.begin(), sources.end());
				this->list_.push_back(instruction);
			}

			operand_t temp(const std::uint32_t index, const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {index});
			}

			operand_t constant(const std::string& name, const std::uint32_t component = 0) const
			{
				const auto index = this->motion_.constants.at(name) / 4 + component;
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, std::string(4, "xyzw"[index % 4]), {0u, index / 4});
			}

			operand_t pair(const std::string& name) const
			{
				const auto index = this->motion_.constants.at(name) / 4;
				const auto first = "xyzw"[index % 4], second = "xyzw"[(index + 1) % 4];
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, std::string{first, second, first, second}, {0u, index / 4});
			}

			operand_t time() const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "wwww", {this->motion_.time_slot, this->motion_.time_row});
			}

			operand_t uv() const
			{
				const auto first = "xyzw"[this->input_.first], second = "xyzw"[this->input_.first + 1];
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, std::string{first, second, first, second}, {this->input_.slot});
			}

			void scroll()
			{
				this->op(D3D10_SB_OPCODE_ADD, this->work_, 3, {this->uv(), literal(-0.5f)});
				this->op(D3D10_SB_OPCODE_ADD, this->work_, 3, {this->temp(this->work_, "xyxy"), this->pair("offsetUVs")});
				this->op(D3D10_SB_OPCODE_MUL, this->work_, 3, {this->temp(this->work_, "xyxy"), this->pair("scaleUVs")});

				this->op(D3D10_SB_OPCODE_MAD, this->turn_, 1, {this->constant("rotateUVs", 1), this->time(), literal(1.0f)});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 1, {this->temp(this->turn_, "xxxx"), this->constant("rotateUVs")});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 1, {this->temp(this->turn_, "xxxx"), literal(0.0174533f)});
				this->op(D3D10_SB_OPCODE_SINCOS, this->turn_, 4, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 1u, {this->turn_}), this->temp(this->turn_, "xxxx")});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 2, {this->temp(this->turn_, "zzzz"), literal(-1.0f)});
				this->op(D3D10_SB_OPCODE_DP2, this->result_, 1, {this->temp(this->turn_, "xzxx"), this->temp(this->work_, "xyxx")});
				this->op(D3D10_SB_OPCODE_DP2, this->result_, 2, {this->temp(this->turn_, "yxyy"), this->temp(this->work_, "xyxx")});

				this->op(D3D10_SB_OPCODE_MUL, this->work_, 3, {this->pair("scrollUVs"), this->time()});
				this->op(D3D10_SB_OPCODE_MAD, this->result_, 3, {this->temp(this->work_, "xyxy"), this->pair("scaleUVs"), this->temp(this->result_, "xyxy")});

				this->op(D3D10_SB_OPCODE_MUL, this->work_, 1, {this->constant("zoomRate"), this->time()});
				this->op(D3D10_SB_OPCODE_SINCOS, this->work_, 2, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 1u, {this->work_}), this->temp(this->work_, "xxxx")});
				this->op(D3D10_SB_OPCODE_MAD, this->work_, 1, {this->temp(this->work_, "xxxx"), literal(-0.5f), literal(0.5f)});
				this->op(D3D10_SB_OPCODE_MUL, this->work_, 2, {this->constant("zoomUVs"), literal(-1.0f)});
				this->op(D3D10_SB_OPCODE_ADD, this->work_, 2, {this->temp(this->work_, "yyyy"), this->constant("zoomUVs", 1)});
				this->op(D3D10_SB_OPCODE_MAD, this->work_, 1, {this->temp(this->work_, "xxxx"), this->temp(this->work_, "yyyy"), this->constant("zoomUVs")});
				this->op(D3D10_SB_OPCODE_DIV, this->result_, 3, {this->temp(this->result_, "xyxy"), this->temp(this->work_, "xxxx")});
				this->op(D3D10_SB_OPCODE_ADD, this->result_, 3, {this->temp(this->result_, "xyxy"), literal(0.5f)});
				this->op(D3D10_SB_OPCODE_MOV, this->work_, 3, {this->temp(this->result_, "xyxy")}, true);
				this->op(D3D10_SB_OPCODE_MOVC, this->result_, 3, {this->pair("clampU"), this->temp(this->work_, "xyxy"), this->temp(this->result_, "xyxy")});
			}

			void flip()
			{
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 1, {this->constant("columnCount"), this->constant("rowCount")});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 2, {this->temp(this->turn_, "xxxx"), this->constant("imageTime")});
				this->op(D3D10_SB_OPCODE_DIV, this->turn_, 2, {this->time(), this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_FRC, this->turn_, 2, {this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 1, {this->temp(this->turn_, "xxxx"), this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_ROUND_NE, this->turn_, 1, {this->temp(this->turn_, "xxxx")});
				this->op(D3D10_SB_OPCODE_DIV, this->turn_, 2, {this->temp(this->turn_, "xxxx"), this->constant("columnCount")});
				this->op(D3D10_SB_OPCODE_ROUND_Z, this->work_, 2, {this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_FRC, this->turn_, 2, {this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_MUL, this->turn_, 2, {this->temp(this->turn_, "yyyy"), this->constant("columnCount")});
				this->op(D3D10_SB_OPCODE_ROUND_NE, this->work_, 1, {this->temp(this->turn_, "yyyy")});
				this->op(D3D10_SB_OPCODE_ADD, this->work_, 3, {this->temp(this->work_, "xyxy"), this->uv()});
				this->op(D3D10_SB_OPCODE_DIV, this->work_, 1, {this->temp(this->work_, "xxxx"), this->constant("columnCount")});
				this->op(D3D10_SB_OPCODE_DIV, this->work_, 2, {this->temp(this->work_, "yyyy"), this->constant("rowCount")});
				this->op(D3D10_SB_OPCODE_LT, this->turn_, 1, {literal(0.5f), this->constant("uvMotionToggle")});
				this->op(D3D10_SB_OPCODE_MOVC, this->result_, 3, {this->temp(this->turn_, "xxxx"), this->temp(this->work_, "xyxy"), this->temp(this->result_, "xyxy")});
			}
		};

		uv_input find_uv(shader_object& shader)
		{
			for (const auto& element : shader.get_signature(alys::shader::chunk_isgn))
			{
				if (element.name == "TEXCOORD" && element.semantic_index == 0)
				{
					return {element.register_, static_cast<std::uint32_t>(std::countr_zero(static_cast<std::uint32_t>(element.mask)))};
				}
			}

			throw std::runtime_error("the surface shader has no texture coordinate");
		}

		bool reads_uv(const operand_t& operand, const uv_input& input)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_INPUT && operand.indices[0].value.uint32 == input.slot
				&& operand.components.selection_mode != D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE
				&& (operand.components.names[0] == input.first || operand.components.names[0] == input.first + 1);
		}

		void replace_uv(operand_t& operand, const uv_input& input, const std::uint32_t moved)
		{
			operand.type = D3D10_SB_OPERAND_TYPE_TEMP;
			operand.indices[0].value.uint32 = moved;
			for (auto& name : operand.components.names)
			{
				name = static_cast<std::uint8_t>(name == input.first + 1 ? D3D10_SB_4_COMPONENT_Y : D3D10_SB_4_COMPONENT_X);
			}
		}
	}

	std::string add_uv_motion(const std::string& program, const uv_motion& motion)
	{
		auto shader = shader_object::parse(program);
		const auto rdef = shader.get_unknown_chunks()[rdef_chunk];
		const auto input = find_uv(shader);
		auto& instructions = shader.get_instructions();
		const auto temps = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
		if (temps == instructions.end())
		{
			throw std::runtime_error("the surface shader has no temps");
		}

		for (auto& instruction : instructions)
		{
			if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER && instruction.operands.at(0).indices[0].value.uint32 == 0)
			{
				auto& rows = instruction.operands[0].indices[1].value.uint32;
				rows = std::max(rows, std::ranges::max(motion.constants | std::views::values) / 16 + 1);
			}
		}

		const auto moved = temps->operands[0].custom.u.value;
		temps->operands[0].custom.u.value = moved + 3;
		for (auto it = temps + 1; it != instructions.end(); ++it)
		{
			for (auto& operand : it->operands)
			{
				if (reads_uv(operand, input))
				{
					replace_uv(operand, input, moved);
				}
			}
		}

		const auto code = uv_code(motion, input, moved).build();
		instructions.insert(temps + 1, code.begin(), code.end());
		shader.get_unknown_chunks()[rdef_chunk] = rdef;
		return shader.serialize();
	}
}
