#pragma once
#include "target_world.hpp"

namespace zonetool::h1::converter::t7::sun
{
	void build(const map_source& map, const target_world::world_geometry& geometry, std::uint32_t light_count, zonetool::t7::GfxWorld& world, utils::memory::allocator& allocator);
}
