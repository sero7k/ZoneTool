#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	struct way_point
	{
		std::string name;
		std::string target;
		geometry::vec3 origin;
		float yaw;
		bool is_start;
	};

	std::vector<way_point> dump(const map_source& map, const std::vector<geometry::vec3>& seeds, const std::vector<std::array<geometry::vec3, 2>>& jumps); // the nodes of the jumps, in the order of the gameworld
}
