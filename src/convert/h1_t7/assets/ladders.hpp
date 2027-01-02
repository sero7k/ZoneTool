#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::ladders // the movement of BO3 has none, the map script climbs them
{
	struct ladder
	{
		geometry::vec3 bottom;
		geometry::vec3 normal;
		float height;
		float half_width;
	};

	std::vector<ladder> find(const map_source& map);
	std::string make_script(const map_source& map); // climb_ladders and its helpers, empty without a ladder
}
