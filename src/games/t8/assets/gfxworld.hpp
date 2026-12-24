#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class gfx_world
	{
	public:
		static void read(zone_reader& reader, GfxWorld* asset);
		static void dump(GfxWorld* asset);
	};
}
