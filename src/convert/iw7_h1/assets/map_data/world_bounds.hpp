#pragma once

#include "vector3.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	box to_box(const Bounds& bounds);
	std::unordered_set<std::uint32_t> get_sky_surfaces(const GfxWorld* world);
	box get_geometry_bounds(const GfxWorld* world);
	box get_light_probe_bounds(const GfxWorld* world, float outliers);
}
