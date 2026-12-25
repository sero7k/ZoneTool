#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::atmosphere::fog
{
	using vec3 = std::array<float, 3>;

	struct fog_model // transmission = 1 - extinction * (1 - 2^-(absorption * depth))
	{
		vec3 radiance; // of thick fog
		vec3 haze_radiance;
		float haze_anisotropy;
		vec3 absorption;
		float extinction;
		float distance_scale; // depth = (distance * distance_scale - start) / half_distance
		float start;
		float half_distance;
		float base_height;
		float half_height;
		float sun_strength;
		vec3 sun_direction;
		float sky_distance;
	};

	std::string make_script(const map_source& source); // maps/createart/<map>_fog_hdr.gsc
	bool is_in_sky(const map_source& source); // the sky image holds the fog
}
