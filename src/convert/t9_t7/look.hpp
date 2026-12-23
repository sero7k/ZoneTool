#pragma once

namespace zonetool::t9::converter::t7
{
	struct look_settings // matched with Cold War pictures of Standoff, "-look name=value,..." changes them for a map
	{
		std::array<float, 3> sky_light{0.88f, 0.88f, 0.82f};
		std::array<float, 3> sun_light{1.1f, 0.985f, 0.87f};
		float direct_light = 1.3f; // weaker rough diffuse (cda0b752)
		float shade = 0.3f;
		float shade_limit = 1.8f;
		float sun_haze = 0.35f;
		float highlight_knee = 0.55f;
		float highlight_range = 0.65f;
		float mist = 0.3f;
		float mist_light = 0.85f;
		float leaf_light = 0.6f;
	};

	const look_settings& get_look();
}
