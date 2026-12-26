#pragma once

#include "gfxworld.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	void bake_lightmaps(gfxworld::world_build& build); // splits vertices and surfaces
	void build_reflection_probes(gfxworld::world_build& build);
	void build_light_grid(gfxworld::world_build& build);
	void build_outdoor_image(gfxworld::world_build& build); // the game stops without it when an effect reads it (0x6B3F80)
	unsigned char find_reflection_probe(const gfxworld::world_build& build, const float* origin); // 0: global probe
	void clear();
}
