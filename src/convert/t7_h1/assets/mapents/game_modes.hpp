#pragma once

#include "entities.hpp"

namespace zonetool::t7::converter::h1::mapents::game_modes
{
	struct trigger_box
	{
		std::array<float, 3> mins;
		std::array<float, 3> maxs;
	};

	std::vector<std::string> spawn_classes(const std::string& classname); // of H1
	void convert(std::vector<entity>& entities, const target::MapTriggers& triggers);
}
