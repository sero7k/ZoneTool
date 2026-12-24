#pragma once
#include "xmodel.hpp"

namespace zonetool::t8::converter::t9::lighting
{
	zonetool::t9::Lighting* convert(const Lighting* source, const ComWorld* lights, converted_assets& assets);
	const LightingProbeVolume* find_probe_volume(const Lighting* source);
}
