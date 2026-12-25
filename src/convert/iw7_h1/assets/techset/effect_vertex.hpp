#pragma once

#include "native.hpp"
#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	enum effect_input : std::uint32_t
	{
		EFFECT_INPUT_POSITION, // w atlas frame
		EFFECT_INPUT_COLOR,
		EFFECT_INPUT_UV,
		EFFECT_INPUT_NORMAL,
		EFFECT_INPUT_TANGENT,
	};

	enum particle_row : std::uint32_t // sub_140A95990
	{
		PARTICLE_POSITION, // w rotation
		PARTICLE_NORMAL, // w emissive scale
		PARTICLE_AXIS_U, // w frame blend
		PARTICLE_AXIS_V,
		PARTICLE_UV, // zw scale
		PARTICLE_NEXT_FRAME,
		PARTICLE_COLOR,
		PARTICLE_SIZE,
		PARTICLE_ROW_COUNT,
	};

	enum class packed_half
	{
		none,
		frame_blend,
		tangent_sign,
	};

	void patch_effect_vertex(shader_stage& stage, usage target_usage);
}
