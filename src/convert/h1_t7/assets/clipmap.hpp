#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::clipmap
{
	constexpr auto free_dynent_count = 500u; // sub_14146BEA0

	void dump(const map_source& map);

	std::optional<float> find_floor(const map_source& map, float x, float y, float z_from, float reach); // the highest floor from z_from down to z_from - reach
	bool is_blocked(const map_source& map, const geometry::vec3& start, const geometry::vec3& end);
}
