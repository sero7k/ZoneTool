#pragma once

#include "gfxworld.hpp"

namespace zonetool::t7::converter::h1::decal_order
{
	void build(const map_source& source, std::vector<gfxworld::world_surface>& surfaces); // names the material of each layer
	std::uint8_t get_sort_key(const Material* asset, const std::string& name);
	void clear();
}
