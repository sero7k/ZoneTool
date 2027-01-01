#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::fog
{
	struct fog_model // exponent: ln 2 * density * (distance_scale * distance - start) / half_distance
	{
		geometry::vec3 air; // density of each channel
		geometry::vec3 haze;
		float light;
		float haze_anisotropy;
		float extinction;
		float distance_scale;
		float start;
		float half_distance;
		float base_height;
		float half_height; // 0: the same at every height
		float sky_distance;
		float sky_start; // sine of the angle where the fog begins to fade
		float sky_range; // 0: no fade
		geometry::vec3 sun_direction;
	};

	std::optional<fog_model> read(const std::string& map_name);
	void build(const fog_model& source, zonetool::t7::GfxWorld& world, utils::memory::allocator& allocator);
	geometry::vec3 add_to_sky(const fog_model& source, const geometry::vec3& direction, const geometry::vec3& color); // in the light units of MWR
}
