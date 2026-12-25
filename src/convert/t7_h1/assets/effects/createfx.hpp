#pragma once

#include "placement.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct effect_name
	{
		effect_key source;
		std::string target;
		std::vector<std::string> loop_sounds;
	};

	void write_createfx(const map_source& source, const std::vector<placement>& placements, const std::vector<effect_name>& effects);
	std::map<effect_key, std::string> effect_ids(const std::vector<effect_name>& effects); // to the level._effect id
	std::map<std::string, unsigned int> exploder_ids(const std::vector<placement>& placements); // H1 numbers them (0x14020B4A0)
}
