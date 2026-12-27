#pragma once
#include "lighting.hpp"

namespace zonetool::t8::converter::t9::gfxworld
{
	zonetool::t9::Districts* convert(const GfxWorld* source, zonetool::t9::Lighting* lighting, converted_assets& assets);
}
