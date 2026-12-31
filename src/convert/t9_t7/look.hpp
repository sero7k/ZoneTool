#pragma once

namespace zonetool::t9::converter::t7
{
	struct look_settings // matched with Cold War pictures of Standoff, "-look name=value,..." changes them for a map
	{
		std::array<float, 3> sky_light{0.88f, 0.88f, 0.82f};
		float sky_picture = 0.4f; // of its T9 scale
		std::array<float, 3> sun_light{1.0f, 1.0f, 1.0f};
		float direct_light = 1.3f; // weaker rough diffuse (cda0b752)
		float sun_haze = 0.35f;
		float highlight_knee = 0.75f;
		float highlight_range = 0.25f;
		float mist = 0.3f;
		float mist_light = 0.85f;
		float leaf_light = 0.6f;
		float leaf_shadow_offset = 2.0f; // units
		float effect_glow = 1200.0f;
		float effect_flash = 2048.0f;
		float effect_muzzle = 6.5f;
		float lens_flare = 0.1f;
		float native_sea = 1.0f; // 0: the water shader of BO3
		float picture_meter = 1.14f; // EV over the meter of the picture: 1 fits 78 Cold War cameras of 4 maps, 0.14 is between the meters of the games. 0: baked meter
		float wide_scene = 1.0f; // 0: the source scene has the primaries of BO3
		float probe_blur = 1.0f; // 0: the source reads the probe levels as BO3
	};

	const look_settings& get_look();
	void set_default_look(const look_settings& settings); // before the first use
}
