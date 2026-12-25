#include <std_include.hpp>
#include "back_light.hpp"

namespace zonetool::t7::converter::h1::shader_join::back_light
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;

		constexpr auto saturate = 1u << (13 - 11);
		constexpr auto color_components = 3;

		std::optional<std::uint32_t> get_single_component(const operand_t& operand)
		{
			const auto& names = operand.components.names;
			const auto is_single = operand.type == D3D10_SB_OPERAND_TYPE_TEMP && operand.extensions.empty()
				&& std::ranges::all_of(names, [&](const std::uint8_t name) { return name == names[0]; });
			return is_single ? std::optional<std::uint32_t>(names[0]) : std::nullopt;
		}

		bool writes(const instruction_t& instruction, const std::uint32_t index, const std::uint32_t component)
		{
			return !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP
				&& instruction.operands[0].indices[0].value.uint32 == index && (instruction.operands[0].components.mask & (1u << component));
		}

		std::optional<std::size_t> find_writer(const std::vector<instruction_t>& light, const std::size_t reader, const std::uint32_t index, const std::uint32_t component)
		{
			for (auto i = reader; i-- > 0;)
			{
				if (writes(light[i], index, component))
				{
					return i;
				}
			}

			return {};
		}

		bool is_facing(const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DP3 && (instruction.opcode.controls & saturate);
		}

		bool reads_buffer(const operand_t& operand, const std::uint32_t buffer)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == buffer;
		}

		bool is_light_color(const std::vector<instruction_t>& light, const std::size_t reader, const operand_t& operand, const std::uint32_t light_buffer)
		{
			if (operand.type != D3D10_SB_OPERAND_TYPE_TEMP)
			{
				return reads_buffer(operand, light_buffer);
			}

			const auto writer = find_writer(light, reader, operand.indices[0].value.uint32, operand.components.names[0]);
			if (!writer)
			{
				return false;
			}

			const auto sources = light[*writer].operands | std::views::drop(1);
			const auto is_picked = [](const operand_t& source) { return source.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE_CONSTANT_BUFFER; };
			return std::ranges::any_of(sources, [&](const operand_t& source) { return reads_buffer(source, light_buffer); })
				&& std::ranges::any_of(sources, is_picked); // the lights beside the sun, one in each turn of a loop
		}
	}

	std::vector<term> find_terms(const std::vector<instruction_t>& light, const std::uint32_t light_buffer)
	{
		std::vector<term> result;
		for (std::size_t i = 0; i < light.size(); i++)
		{
			const auto& operands = light[i].operands;
			if (light[i].opcode.type != D3D10_SB_OPCODE_MUL || std::popcount(operands[0].components.mask) != color_components)
			{
				continue;
			}

			for (const auto& [factor, color] : {std::pair<std::size_t, std::size_t>{1, 2}, {2, 1}})
			{
				const auto component = get_single_component(operands[factor]);
				const auto dot = component ? find_writer(light, i, operands[factor].indices[0].value.uint32, *component) : std::nullopt;
				if (dot && is_facing(light[*dot]) && is_light_color(light, i, operands[color], light_buffer))
				{
					result.push_back({*dot, i, factor, color});
				}
			}
		}

		return result;
	}
}
