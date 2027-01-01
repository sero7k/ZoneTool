#pragma once
#include "ground.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	struct polygon
	{
		std::vector<std::int32_t> corners; // ground points, counterclockwise
		std::vector<std::int32_t> neighbors; // polygon across each side, -1: border
	};

	std::vector<polygon> make_polygons(const std::vector<ground_point>& ground);
}
