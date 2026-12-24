#pragma once

#include "gfxworld.hpp"

namespace zonetool::t7::converter::h1::atmosphere
{
	struct exposure_volume
	{
		float mins[3];
		float maxs[3];
		std::string lightset;
	};

	struct light_settings
	{
		std::string lightset; // of the whole map
		std::string clut;
		std::vector<exposure_volume> volumes; // no overlap
		float blend_time;
	};

	const light_settings& get_light_settings(const map_source& source); // client triggers of the map
	void build_sky(gfxworld::world_build& build);
	void clear();
	void dump(const map_source& source); // vision, lightset, clut, fog and art scripts
}
