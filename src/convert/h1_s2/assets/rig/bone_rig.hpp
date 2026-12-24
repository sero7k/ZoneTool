#pragma once

#include <formats/cast/bone_rig.hpp>

namespace zonetool::h1::converter::s2::bone_rig
{
	using namespace zonetool::bone_rig;

	struct stock_anim
	{
		cast::animation_t animation;
		std::uint32_t last_frame;
	};

	std::optional<skeleton> load_h1_skeleton(const char* name);
	std::optional<skeleton> load_s2_skeleton(const char* name);
	std::optional<stock_anim> load_stock_anim(const std::string& name);
}
