#pragma once

#include "gfxworld.hpp"

namespace zonetool::t7::converter::h1::atmosphere
{
	void build_sky(gfxworld::world_build& build);
	void dump(const map_source& source); // vision, lightset, clut, fog and art scripts
}
