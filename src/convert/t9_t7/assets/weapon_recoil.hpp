#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::weapon_recoil
{
	struct reduction // for each further shot of a burst, only in ADS
	{
		float rate;
		float limit;
	};

	struct view_kick
	{
		float pitch_min;
		float pitch_max;
		float yaw_min;
		float yaw_max;
		reduction reduced;
	};

	std::optional<view_kick> convert(const WeaponTunables& source, float center_speed, float scale, bool can_reduce);
}
