#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	enum sun_shadow_block_slot : std::uint32_t
	{
		SUN_BLOCK_OBJECT_ROW = 4,
		SUN_BLOCK_OBJECT_ROW_COUNT = 4,
		SUN_BLOCK_STABLE_ROW = 10,
		SUN_BLOCK_STABLE_ROW_COUNT = 13,
		SUN_BLOCK_SHADOW_TEXTURE = 7,
		SUN_BLOCK_TRANSLUCENT_TEXTURE = 8,
		SUN_BLOCK_COMPARE_SAMPLER = 6,
		SUN_BLOCK_LINEAR_SAMPLER = 0,
		SUN_BLOCK_VISIBILITY_TEMP = 2,
		SUN_BLOCK_WEIGHT_TEMP = 5,
	};

	struct sun_shadow_block
	{
		instruction_list code;
		std::uint32_t position_temp;
		std::uint32_t screen_input;
		std::set<std::uint32_t> temps;
	};

	struct sun_shadow_remap
	{
		std::map<std::uint32_t, std::uint32_t> temps;
		std::map<std::uint32_t, std::uint32_t> inputs;
		std::map<std::uint32_t, std::uint32_t> textures;
		std::map<std::uint32_t, std::uint32_t> samplers;
		std::uint32_t object_row;
		std::uint32_t stable_row;
	};

	// result: x visibility, y cascade weight
	instruction_list add_sun_shadow(shader_stage& stage, std::uint32_t result);
}
