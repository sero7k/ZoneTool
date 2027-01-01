#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::player_space
{
	constexpr auto half_width = 15.0f;
	constexpr auto step_height = 18.0f;

	std::optional<float> find_standing_floor(const map_source& map, const geometry::vec3& place, float reach); // below the place, with room for a standing player
}
