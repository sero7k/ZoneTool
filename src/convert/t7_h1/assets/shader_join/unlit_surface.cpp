#include <std_include.hpp>
#include "unlit_surface.hpp"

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

		operand_t make_operand(const std::uint32_t type, const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(type, mask, {index});
		}

		operand_t make_source(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {index});
		}

		instruction_t make_instruction(const std::uint32_t opcode, std::vector<operand_t> operands)
		{
			auto instruction = detail::create_instruction(opcode);
			instruction.operands = std::move(operands);
			return instruction;
		}

		std::vector<instruction_t> make_targets(const std::uint32_t color, const unlit_blend blend)
		{
			const auto literal = [](const float x, const float y, const float z, const float w) { return detail::create_literal_operand(x, y, z, w); };
			const auto target = [](const std::uint32_t index, const std::uint32_t mask) { return make_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, index, mask); };
			const auto has_alpha = blend == unlit_blend::premultiplied || blend == unlit_blend::alpha;
			std::vector<instruction_t> result;
			if (blend == unlit_blend::alpha || blend == unlit_blend::additive_alpha)
			{
				result.push_back(make_instruction(D3D10_SB_OPCODE_MUL, {make_operand(D3D10_SB_OPERAND_TYPE_TEMP, color, 7), make_source(color, "xyzx"), make_source(color, "wwww")}));
			}

			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(0, 7), literal(0.0f, 0.0f, 0.0f, 0.0f)}));
			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(0, 8), has_alpha ? make_source(color, "wwww") : literal(0.0f, 0.0f, 0.0f, blend == unlit_blend::opaque ? 1.0f : 0.0f)}));
			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(1, 15), literal(0.0f, 0.0f, 1.0f, 0.0f)}));
			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(2, 15), literal(0.0f, 0.0f, 0.0f, 1.0f)}));
			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(3, 7), make_source(color, "xyzx")}));
			result.push_back(make_instruction(D3D10_SB_OPCODE_MOV, {target(3, 8), literal(0.0f, 0.0f, 0.0f, 0.0f)}));
			return result;
		}
	}

	std::string make_unlit_surface(const std::string& program, const unlit_blend blend)
	{
		auto shader = shader_object::parse(program);
		const auto rdef = shader.get_unknown_chunks()[rdef_chunk];
		auto& instructions = shader.get_instructions();
		auto temps = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
		const auto color = temps == instructions.end() ? 0u : temps->operands[0].custom.u.value;
		if (temps == instructions.end())
		{
			const auto first = std::ranges::find_if(instructions, [](const instruction_t& instruction) { return instruction.opcode.type < D3D10_SB_OPCODE_DCL_RESOURCE; });
			operand_t count{};
			count.custom.is_custom = true;
			temps = instructions.insert(first, make_instruction(D3D10_SB_OPCODE_DCL_TEMPS, {count}));
		}
		temps->operands[0].custom.u.value = color + 1;

		std::vector<instruction_t> result;
		for (auto instruction : instructions)
		{
			if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_OUTPUT)
			{
				for (auto i = 0u; i < 4; i++)
				{
					result.push_back(make_instruction(D3D10_SB_OPCODE_DCL_OUTPUT, {make_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, i, 15)}));
				}
				continue;
			}

			if (instruction.opcode.type == D3D10_SB_OPCODE_RET)
			{
				std::ranges::copy(make_targets(color, blend), std::back_inserter(result));
			}

			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_OUTPUT)
				{
					operand.type = D3D10_SB_OPERAND_TYPE_TEMP;
					operand.indices[0].value.uint32 = color;
				}
			}
			result.push_back(instruction);
		}

		instructions = std::move(result);
		shader.get_unknown_chunks()[rdef_chunk] = rdef;
		return shader.serialize();
	}
}
