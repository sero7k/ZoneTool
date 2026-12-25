#include <std_include.hpp>
#include "light_cone.hpp"

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t light_buffer = 1;
		constexpr std::uint32_t scale_component = 3;

		std::uint32_t slot_of(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		bool is_temp(const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP;
		}

		operand_t dest(const std::uint32_t reg, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {reg});
		}

		operand_t source(const std::uint32_t reg, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {reg});
		}

		bool is_scale(const instruction_t& instruction, const std::uint32_t mask) // cucScaleVector, of the shadow map position from the middle
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_MUL && is_temp(instruction.operands[0]) && instruction.operands[0].components.mask == mask
				&& is_temp(instruction.operands[1]) && instruction.operands[2].type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER
				&& slot_of(instruction.operands[2]) == light_buffer && instruction.operands[2].components.names[0] == scale_component;
		}

		std::optional<std::size_t> find_scale(const std::vector<instruction_t>& light, const std::size_t sample, const std::uint32_t mask)
		{
			constexpr std::size_t reach = 10;
			for (auto i = sample; i-- > sample - std::min(sample, reach);)
			{
				if (is_scale(light[i], mask))
				{
					return i;
				}
			}

			return {};
		}

		bool reads_image(const std::vector<instruction_t>& light, const std::size_t sample) // color, minus 1, times the strength plus 1
		{
			if (light[sample].opcode.type != D3D10_SB_OPCODE_SAMPLE || sample + 2 >= light.size())
			{
				return false;
			}

			const auto& add = light[sample + 1];
			const auto& mad = light[sample + 2];
			const auto color = slot_of(light[sample].operands[0]);
			return add.opcode.type == D3D10_SB_OPCODE_ADD && add.operands[2].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && slot_of(add.operands[0]) == color
				&& mad.opcode.type == D3D10_SB_OPCODE_MAD && mad.operands[1].type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER
				&& mad.operands[3].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && slot_of(mad.operands[0]) == color;
		}
	}

	void read_light_cones(std::vector<instruction_t>& light, const std::uint32_t work)
	{
		for (auto i = light.size(); i-- > 0;)
		{
			if (!reads_image(light, i))
			{
				continue;
			}

			const auto across = find_scale(light, i, 1), down = find_scale(light, i, 2);
			if (!across || !down)
			{
				throw std::runtime_error("the light image has no scale");
			}

			const auto color = light[i + 2].operands[0];
			auto read = light[i];
			read.operands[0] = dest(work, 8);
			read.operands[1] = source(work, "xyxx");
			read.operands[2] = detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {slot_of(read.operands[2])});
			auto shape = detail::create_instruction(D3D10_SB_OPCODE_MUL);
			shape.operands = {color, source(slot_of(color), "xyzw"), source(work, "wwww")};
			light.insert(light.begin() + static_cast<std::ptrdiff_t>(i) + 3, {std::move(read), std::move(shape)});

			for (const auto scale : {std::max(*across, *down), std::min(*across, *down)})
			{
				auto position = detail::create_instruction(D3D10_SB_OPCODE_ADD);
				position.operands = {dest(work, light[scale].operands[0].components.mask), light[scale].operands[1], detail::create_literal_operand(0.5f, 0.5f, 0.5f, 0.5f)};
				light.insert(light.begin() + static_cast<std::ptrdiff_t>(scale), std::move(position));
			}
		}
	}
}
