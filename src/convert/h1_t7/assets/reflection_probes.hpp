#pragma once
#include "light_volume.hpp"

namespace zonetool::h1::converter::t7::reflection_probes
{
	bool build(const GfxWorld* source, const light_volume::volume& light, const std::string& map_name, zonetool::t7::GfxReflectionProbeArray& probes, utils::memory::allocator& allocator);
}
