#include <std_include.hpp>
#include "light_fade.hpp"

#include <h1/structs.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t light_buffer = 1;
		constexpr std::uint32_t saturate_bit = 1u << (13 - 11);

		operand_t dest(const std::uint32_t reg, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {reg});
		}

		operand_t source(const std::uint32_t reg, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {reg});
		}

		operand_t constant(const std::uint32_t row, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components, {light_buffer, row});
		}

		operand_t literal(const float value)
		{
			return detail::create_literal_operand(value, value, value, value);
		}

		operand_t negated(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, D3D10_SB_OPERAND_MODIFIER_NEG, 0, 0});
			return operand;
		}

		instruction_t make(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
		{
			auto instruction = detail::create_instruction(opcode);
			instruction.operands = std::move(operands);
			instruction.opcode.controls |= saturate ? saturate_bit : 0u;
			return instruction;
		}

		bool is_same_temp(const operand_t& a, const operand_t& b)
		{
			return a.type == D3D10_SB_OPERAND_TYPE_TEMP && b.type == D3D10_SB_OPERAND_TYPE_TEMP && a.indices[0].value.uint32 == b.indices[0].value.uint32;
		}

		bool writes(const instruction_t& instruction, const operand_t& value, const std::uint32_t component_count = 1)
		{
			if (instruction.operands.empty() || !is_same_temp(instruction.operands[0], value))
			{
				return false;
			}

			return std::any_of(value.components.names, value.components.names + component_count, [&](const auto name) { return instruction.operands[0].components.mask >> name & 1; });
		}

		std::optional<std::uint32_t> find_light(const instruction_t& instruction, const std::uint32_t first_row) // the square of 1 / radius
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_MUL || instruction.operands[1].type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER
				|| instruction.operands[2].type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || instruction.operands[1].indices[0].value.uint32 != light_buffer)
			{
				return {};
			}

			const auto row = instruction.operands[1].indices[1].value.uint32;
			if (row != instruction.operands[2].indices[1].value.uint32 || row < first_row || row >= first_row + lights_per_pass)
			{
				return {};
			}

			return row - first_row;
		}

		std::size_t find_write(const std::vector<instruction_t>& light, std::size_t before, const operand_t& value)
		{
			while (before-- > 0)
			{
				if (writes(light[before], value))
				{
					return before;
				}
			}

			throw std::runtime_error("the distance to a light has no source");
		}

		std::vector<instruction_t> make_fade(const light_rows& rows, const std::uint32_t index, const operand_t& to_light, const operand_t& level, const std::uint32_t work) // as the shaders for one light
		{
			const auto type = constant(rows.types, std::string(4, "xyzw"[index]));
			const auto fade = rows.fade + index;
			const auto level_source = source(level.indices[0].value.uint32, std::string(4, "xyzw"[std::countr_zero(level.components.mask)]));
			return {
				make(D3D10_SB_OPCODE_DP3, {dest(work, 1), to_light, constant(rows.direction + index, "xyzx")}),
				make(D3D10_SB_OPCODE_DP3, {dest(work, 2), to_light, to_light}),
				make(D3D10_SB_OPCODE_EQ, {dest(work, 4), type, literal(static_cast<float>(zonetool::h1::GFX_LIGHT_TYPE_OMNI))}),
				make(D3D10_SB_OPCODE_MOVC, {dest(work, 1), source(work, "zzzz"), source(work, "yyyy"), source(work, "xxxx")}),
				make(D3D10_SB_OPCODE_MOVC, {dest(work, 2), source(work, "zzzz"), negated(constant(fade, "yyyy")), constant(fade, "yyyy")}),
				make(D3D10_SB_OPCODE_MAD, {dest(work, 1), source(work, "xxxx"), constant(fade, "xxxx"), source(work, "yyyy")}, true),
				make(D3D10_SB_OPCODE_LT, {dest(work, 4), type, literal(static_cast<float>(zonetool::h1::GFX_LIGHT_TYPE_SPOT))}),
				make(D3D10_SB_OPCODE_MOVC, {dest(work, 1), source(work, "zzzz"), literal(1.0f), source(work, "xxxx")}),
				make(D3D10_SB_OPCODE_MUL, {dest(work, 1), source(work, "xxxx"), source(work, "xxxx")}),
				make(D3D10_SB_OPCODE_MUL, {level, level_source, source(work, "xxxx")}),
			};
		}
	}

	std::uint32_t fade_lights(std::vector<instruction_t>& light, const light_rows& rows, const std::uint32_t work)
	{
		std::uint32_t count = 0;
		for (std::size_t i = 0; i + 1 < light.size(); i++)
		{
			const auto index = find_light(light[i], rows.position);
			if (!index || light[i + 1].opcode.type != D3D10_SB_OPCODE_MAD)
			{
				continue;
			}

			const auto& window = light[i + 1];
			const auto distance = find_write(light, i, window.operands[1]);
			const auto to_light = light[distance].operands[1];
			auto level = i + 2;
			while (level < light.size() && light[level].opcode.type != D3D10_SB_OPCODE_DIV)
			{
				level++;
			}

			if (light[distance].opcode.type != D3D10_SB_OPCODE_DP3 || !is_same_temp(to_light, light[distance].operands[2]) || level > i + 5
				|| std::any_of(light.begin() + distance, light.begin() + level, [&](const instruction_t& instruction) { return writes(instruction, to_light, 3); }))
			{
				throw std::runtime_error("a light has another falloff");
			}

			const auto fade = make_fade(rows, *index, to_light, light[level].operands[0], work);
			light.insert(light.begin() + level + 1, fade.begin(), fade.end());
			i = level + fade.size();
			count++;
		}

		return count;
	}
}
