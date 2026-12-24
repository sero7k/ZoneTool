#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::comworld
{
	const target::ComWorld* get(const map_source& source); // light index order of the H1 GfxWorld
	void dump(const map_source& source);
}
