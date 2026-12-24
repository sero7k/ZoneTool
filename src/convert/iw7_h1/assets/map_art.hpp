#pragma once

#include "vision.hpp"

namespace zonetool::iw7::converter::h1::map_art
{
	struct map_vision
	{
		std::string name;
		vision::vision_set values;
		float blend_time;
		std::string fog;
		std::string clut;
	};

	std::vector<map_vision> map_visions();
	void dump(const std::set<std::string>& script_visions);
}
