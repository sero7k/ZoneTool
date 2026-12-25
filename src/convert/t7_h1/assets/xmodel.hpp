#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::xmodel
{
	std::string use(const XModel* asset, float mesh_scale = 1.0f); // dumps it once, returns the H1 name
	void finish(const map_source& source);
	void clear();
}
