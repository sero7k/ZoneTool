#pragma once

#include "gfxworld.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	void bake_lightmaps(gfxworld::world_build& build); // can split vertices and surfaces
	void build_light_grid(gfxworld::world_build& build);
	void build_reflection_probes(gfxworld::world_build& build);
}
