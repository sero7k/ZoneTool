#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::loadscreen
{
	void dump(const map_source& source); // zone <map>_load, call it when no csv row of the map zone is left to write
}
