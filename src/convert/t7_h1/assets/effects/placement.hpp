#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct exploder
	{
		std::string name;
		std::string sound;
		int delay_ms;
		bool on_at_start;
	};

	struct placement
	{
		std::string effect; // T7 name
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		int delay_ms;
		std::vector<exploder> exploders;
		std::vector<std::string> game_modes; // every mode when empty
	};

	std::vector<placement> read_placements(const map_source& source); // the fx entities
	std::vector<placement> read_scene_placements(const map_source& source); // where the moving props play effects, only for the light
}
