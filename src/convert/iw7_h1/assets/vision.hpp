#pragma once

namespace zonetool::iw7::converter::h1::vision
{
	using vec3 = std::array<float, 3>;

	struct color_band
	{
		vec3 scale{1.0f, 1.0f, 1.0f};
		vec3 balance{};
		float saturation = 0.0f;

		bool operator==(const color_band&) const = default;
	};

	struct grading_set
	{
		vec3 white_point{1.0f, 1.0f, 1.0f};
		std::array<std::string, 2> tables;
		color_band low;
		color_band mid;
		color_band high;
		float low_min = 0.0f;
		float low_max = 1.0f;
		float high_min = 1.0f;
		float high_max = 0.0f;
		float mid_midpoint = 0.5f;
		float mid_range = 0.0f;
		float mid_falloff = 0.5f;
		float preserve_luminance = 1.0f;
		float levels_in_min = 0.0f;
		float levels_in_gamma = 1.0f;
		float levels_in_max = 255.0f;
		float levels_out_min = 0.0f;
		float levels_out_max = 255.0f;

		bool operator==(const grading_set&) const = default;
	};

	struct fog_set
	{
		float density = 70000.0f;
		float start_distance = 0.1f;
		float color_intensity = 1.0f;
		vec3 color{1.0f, 1.0f, 1.0f};
		float max_opacity = 1.0f;
		float sun_density = 70000.0f;
		float sun_color_intensity = 1.0f;
		vec3 sun_color{1.0f, 1.0f, 1.0f};
		vec3 sun_direction{1.0f, 0.0f, 0.0f};
		float sun_begin_angle = 0.0f;
		float sun_end_angle = 360.0f;
		float sky_intensity = 0.0f;
		float sky_min_angle = 0.0f;
		float sky_max_angle = 90.0f;

		bool operator==(const fog_set&) const = default;
	};

	struct tonemap_set
	{
		float mode = 2.0f;
		float automatic = 0.0f;
		float adjust_curve = 0.0f;
		float exposure = 10.0f;
		float auto_exposure_adjust = 0.0f;
		float max_exposure = -10.0f;
		float exposure_adjust = 0.0f;
		float adapt_speed = 0.02f;
		float black = 0.0f;
		float white = 512.0f;
		float crossover = 2.0f;
		float shoulder = 0.95f;
		float toe = 0.2f;
		vec3 curve_ev{2.84f, 7.823f, 12.81f};
		vec3 curve_adjust{-3.17f, -0.0651f, 1.47f};
		float min_adjust = -3.17f;
		float max_adjust = 2.3f;
		float grain_strength = 0.0f;
		float veil_strength = 0.0f;

		bool operator==(const tonemap_set&) const = default;
	};

	struct rim_light_set
	{
		float scale = 0.0f;
		float start_distance = 0.0f;
		float distance = 0.0f;
		float fill = 0.0f;

		bool operator==(const rim_light_set&) const = default;
	};

	struct dust_set
	{
		float heading = 0.0f;
		float pitch = -90.0f;
		float tiling = 0.1f;
		float intensity = 0.0f;
		float power = 1.0f;
		float smooth_min = 0.5f;
		float smooth_max = 1.0f;

		bool operator==(const dust_set&) const = default;
	};

	struct vision_set
	{
		tonemap_set tonemap;
		grading_set grading;
		fog_set fog;
		rim_light_set rim_light;
		dust_set dust;
		float ssao_strength = 1.0f;
		float mdao_cull_distance = 1000.0f;
		float mdao_fadeout_distance = 900.0f;
		float sun_sample_size_near = 0.25f;
		float sky_intensity = 1.0f;
		vec3 sky_tint{1.0f, 1.0f, 1.0f};
		float exposure_bounds = 16.0f;
		float gray_reference = 0.18f;

		bool operator==(const vision_set&) const = default;
	};

	vision_set parse(const std::string& source);
	std::optional<vision_set> find(const std::string& name);
	vision_set map_vision();
}
