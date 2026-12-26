#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light::outdoor_image
{
	void build(gfxworld::world_build& build, const light_scene& scene);
}
