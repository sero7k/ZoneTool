#pragma once
#include "fog.hpp"

namespace zonetool::h1::converter::t7::sky
{
	bool build(const map_source& map, const std::optional<fog::fog_model>& fog, zonetool::t7::GfxSkyBox& skybox, zonetool::t7::GfxGlobalLightSettings& sun, utils::memory::allocator& allocator);
}
