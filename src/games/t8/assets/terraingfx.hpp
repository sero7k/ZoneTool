#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class terrain_gfx
	{
	public:
		static void read(zone_reader& reader, TerrainGfx* asset);
	};
}
