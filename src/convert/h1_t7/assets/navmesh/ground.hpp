#pragma once
#include "../geometry.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	enum direction
	{
		EAST,
		NORTH,
		WEST,
		SOUTH,
	};

	struct ground_point // the middle of a standing player
	{
		geometry::vec3 position;
		std::array<std::int32_t, 2> cell;
		std::array<std::int32_t, 4> neighbors; // by direction, -1: no way
	};

	constexpr auto cell_size = 8.0f;

	std::vector<ground_point> find_ground(const map_source& map, const std::vector<geometry::vec3>& seeds); // all that is in reach on foot
}
