#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class game_map
	{
	public:
		static void read(zone_reader& reader, GameMap* asset);
	};
}
