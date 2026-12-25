#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::world_fog
	{
		struct fog
		{
			float radiance[3];
			float haze_radiance[3];
			float haze_anisotropy;
			float haze_start;
			float haze_fade_distance;
			float absorption[3];
			float extinction;
			float start;
			float half_distance;
			float base_height;
			float half_height;
			float sky_half_height;
			float sky_distance;
			float viewer_height;
			float sun_strength;
			float sun_direction[3];
		};

		struct exponential
		{
			float start;
			float half_distance;
			float max_opacity;
		};

		std::optional<fog> read(const GfxWorld* world);

		float phase(const fog& bank, float cos_to_sun);
		float haze_share(const fog& bank, float distance);
		void apply_to_sky(const fog& bank, const float direction[3], float (&rgb)[3]);
		exponential fit_exponential(const fog& bank);
	}
}
