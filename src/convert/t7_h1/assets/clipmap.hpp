#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	void dump(const map_source& source); // col_map_mp, phys_worldmap and the collision models

	void convert_triggers(const map_source& source, target::MapTriggers& triggers, utils::memory::allocator& allocator);
	std::optional<unsigned int> volume_trigger(const map_source& source, unsigned int brush_model); // "*N" of an info_volume is "?result"
}
