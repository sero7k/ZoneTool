#pragma once
#include "lighting.hpp"

namespace zonetool::t8::converter::t9::fx
{
	zonetool::t9::FxEffectDef* convert(const FxEffectDef* source, converted_assets& assets);
	zonetool::t9::Glasses* convert_glasses(const Glasses* source, converted_assets& assets);
	zonetool::t9::StaticLevelFxList* convert_placed(const StaticLevelFxList* source, converted_assets& assets);
}
