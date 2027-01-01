#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::effects
{
	struct placed_effect
	{
		std::string name;
		geometry::vec3 origin;
		geometry::vec3 angles;
	};

	std::string dump(const std::string& name); // name of the written effect, empty if nothing of it can be converted
	std::vector<placed_effect> dump_placed(const std::string& map_name);
}
