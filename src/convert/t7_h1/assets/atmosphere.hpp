#pragma once

#include "gfxworld.hpp"

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/vision.hpp>

namespace zonetool::t7::converter::h1::atmosphere
{
	constexpr std::size_t max_exposure_zones = 8192; // trigger hulls have 16 bit indices

	struct lightset
	{
		std::string name;
		zonetool::iw7::converter::h1::vision::tonemap_set tonemap;
	};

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
