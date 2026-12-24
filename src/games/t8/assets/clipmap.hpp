#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class clip_map
	{
	public:
		static void read(zone_reader& reader, clipMap_t* asset);
	};
}
