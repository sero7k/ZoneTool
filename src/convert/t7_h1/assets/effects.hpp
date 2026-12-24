#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::effects
{
	std::string use(const FxEffectDef* asset);
	void dump(const map_source& source); // fx_map and the createfx scripts
}
