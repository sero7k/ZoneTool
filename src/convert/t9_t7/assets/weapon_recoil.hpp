#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::weapon_recoil
{
	struct kick_range
	{
		float pitch_min;
		float pitch_max;
		float yaw_min;
		float yaw_max;
	};

	std::optional<kick_range> convert(const WeaponTunables& source, float center_speed, float scale);
}
