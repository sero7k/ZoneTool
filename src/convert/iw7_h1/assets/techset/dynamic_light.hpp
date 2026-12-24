#pragma once

#include "../map_data/lights.hpp"
#include "shader_stage.hpp"
#include "slots.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	using record_values = std::array<operand_t, sizeof(map_data::light_record) / sizeof(float)>;

	struct light_operands // sub_1405C4B60 of h1
	{
		alys::shader::operand_proxy position; // w: 1 / radius
		alys::shader::operand_proxy diffuse;
		alys::shader::operand_proxy half_axis; // w: bulb radius
		alys::shader::operand_proxy fade;
		alys::shader::operand_proxy direction;
		alys::shader::operand_proxy cone; // scale, offset, exponent, shadow strength
		alys::shader::operand_proxy::with_components surface_position;
	};

	struct shadow_operands
	{
		constant_row matrix;
		alys::shader::operand_proxy texel_size;
		alys::shader::operand_proxy screen_position;
		std::uint32_t texture;
		std::uint32_t sampler;
	};

	struct light_temps
	{
		std::uint32_t color; // w: attenuation
		std::uint32_t half_axis; // w: bulb radius
		std::uint32_t to_light; // w: squared distance
		std::uint32_t rotation; // z: shadow sum
		std::uint32_t shadow_position;
		std::uint32_t scratch;
	};

	const char* light_suffix(light_type type);
	void patch_light_pixel(shader_stage& stage, light_type type);
	void patch_light_vertex(shader_stage& stage, const instruction_list& pixel);
}
