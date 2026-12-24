#pragma once

namespace zonetool::t9::converter::t7
{
	struct look_settings // matched with Cold War pictures of Standoff, "-look name=value,..." changes them for a map
	{
		std::array<float, 3> sky_light{0.88f, 0.88f, 0.82f};
		std::array<float, 3> sky_haze{0.24f, 0.394f, 0.633f}; // light in the air, share of the median sky
		std::array<float, 3> sky_clear{0.241f, 0.162f, 0.105f}; // share of the sky that passes
		float sky_white = 0.94f; // light round the sun, share of the median sky
		float sun_glow = 0.03f;
		std::array<float, 3> sun_light{1.246f, 0.985f, 0.742f};
		float direct_light = 1.3f; // weaker rough diffuse (cda0b752)
		float exposure = 1.47f; // Cold War pictures of Standoff, Nuketown, Raid and Hijacked
		float shade = 0.3f;
		float shade_limit = 1.8f;
		float sun_haze = 0.35f;
		float highlight_knee = 0.75f;
		float highlight_range = 0.25f;
		float mist = 0.3f;
		float mist_light = 0.85f;
		float leaf_light = 0.6f;
		float leaf_shadow_offset = 2.0f; // units
		float effect_glow = 1200.0f;
		float effect_flash = 2048.0f;
		float lens_flare = 0.1f;
	};

	const look_settings& get_look();
}
