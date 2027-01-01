#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::particle_light
{
	void read(const map_source& map);
	geometry::vec3 find(const std::string& effect_name); // ambient light at its places, in the light units of BO3
}
