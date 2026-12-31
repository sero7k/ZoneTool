#pragma once

#include "look.hpp"

namespace zonetool::t9::converter::t7
{
	inline std::array<float, 3> bt2020_to_bt709(const std::array<float, 3>& light)
	{
		return {std::max(1.6604908f * light[0] - 0.58764106f * light[1] - 0.07284982f * light[2], 0.0f),
			std::max(-0.12455049f * light[0] + 1.1329001f * light[1] - 0.008349404f * light[2], 0.0f),
			std::max(-0.018150762f * light[0] - 0.10057885f * light[1] + 1.1187296f * light[2], 0.0f)};
	}

	inline std::array<float, 3> bt709_to_bt2020(const std::array<float, 3>& light)
	{
		return {0.62740403f * light[0] + 0.32928303f * light[1] + 0.04331309f * light[2],
			0.06909734f * light[0] + 0.9195404f * light[1] + 0.011362314f * light[2],
			0.016391449f * light[0] + 0.08801328f * light[1] + 0.8955953f * light[2]};
	}

	inline std::array<float, 3> scene_to_target(const std::array<float, 3>& light) // the T9 scene is BT.2020
	{
		return get_look().wide_scene > 0.0f ? bt2020_to_bt709(light) : light;
	}

	inline std::array<float, 3> target_to_scene(const std::array<float, 3>& light)
	{
		return get_look().wide_scene > 0.0f ? bt709_to_bt2020(light) : light;
	}
}
