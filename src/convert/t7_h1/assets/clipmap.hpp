#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	void dump(const map_source& source); // col_map_mp, phys_worldmap and the collision models

	void convert_triggers(const map_source& source, target::MapTriggers& triggers, utils::memory::allocator& allocator);
	std::map<unsigned int, unsigned int> volume_triggers(const map_source& source); // "*first" of an info_volume is "?second"
	std::optional<unsigned int> water_trigger(const map_source& source); // "?value", all water brushes of the world
}
