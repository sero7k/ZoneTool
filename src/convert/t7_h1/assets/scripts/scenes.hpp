#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::scenes
{
	struct scene_note
	{
		std::pair<std::string, std::string> key; // name and tag
		std::vector<float> starts;
		std::vector<float> stops;
	};

	struct play_time
	{
		float start;
		float seconds;
	};

	struct scene_script
	{
		std::vector<std::string> anims;
		std::set<std::string> effects; // of H1
		std::string effect_cases;
		std::string sound_cases;
	};

	scene_script read(const map_source& source); // of the auto-run scenes
}
