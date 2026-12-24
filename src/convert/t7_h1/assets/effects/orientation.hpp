#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::effects
{
	using axes = std::array<std::array<float, 3>, 3>;

	axes angles_to_axes(const std::array<float, 3>& angles); // pitch, yaw, roll in radians
	std::array<float, 3> axes_to_angles(const axes& rotation);
	bool rotate_spawn_angles(const FxElemDef* elem, target::FxElemDef& result); // false when H1 angles cannot hold the rotation axis
}
