#pragma once

namespace zonetool::t9::converter::t7
{
	struct look_settings // matched with Cold War pictures of Standoff, "-look name=value,..." changes them for a map
	{
		float sky_light = 0.7f;
		float shade = 0.3f;
		float shade_limit = 1.8f;
		float sun_haze = 0.35f;
		float highlight_knee = 0.55f;
		float highlight_range = 0.65f;
	};

	const look_settings& get_look();
}
