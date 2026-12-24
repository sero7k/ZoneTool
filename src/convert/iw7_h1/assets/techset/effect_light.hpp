#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	struct effect_lightmap
	{
		std::uint32_t slot;
		bool harmonic;
	};

	struct effect_light
	{
		shader_stage& stage;
		bool harmonic;
		std::uint32_t total; // 3 rows
		std::uint32_t world; // w sun visibility
		std::uint32_t radiance;
		std::uint32_t direction; // w inverse radius
		std::uint32_t axis; // w bulb radius
		std::uint32_t cell;
		std::uint32_t range;
		std::uint32_t scratch;
		std::uint32_t texel;
		std::uint32_t value;
		std::uint32_t volume_slot;
		std::uint32_t volume_sampler;
		std::uint32_t grid_slot;
		std::uint32_t record_slot;
		std::uint32_t profile_slot;
		std::uint32_t profile_sampler;
	};

	void patch_effect_light(shader_stage& vertex, shader_stage* pixel);
}
