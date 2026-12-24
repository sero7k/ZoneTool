#pragma once

#include "placement.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct effect_name
	{
		std::string source;
		std::string target;
	};

	void write_createfx(const map_source& source, const std::vector<placement>& placements, const std::vector<effect_name>& effects);
	std::map<std::string, std::string> effect_ids(const std::vector<effect_name>& effects); // T7 name to level._effect id
	std::map<std::string, unsigned int> exploder_ids(const std::vector<placement>& placements); // H1 numbers them (0x14020B4A0)
}
