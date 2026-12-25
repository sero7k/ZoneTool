#pragma once

#include "../gfxworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	bool draws_as_surfaces(const GfxStaticModelDrawInst& inst);
	bool add_model_surfaces(world_build& build, const GfxStaticModelDrawInst& inst); // a large model needs a lightmap, not one light grid sample
}
