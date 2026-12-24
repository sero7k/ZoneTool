#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::effects
{
	std::string use(const FxEffectDef* asset); // "" when it is not loaded
	std::string use(const char* name);
	void dump(const map_source& source); // the createfx scripts and the effects used so far
	void finish(); // the effects used after dump()
	void clear();
}
