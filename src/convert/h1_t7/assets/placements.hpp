#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::placements
{
	struct effect
	{
		std::string name;
		geometry::vec3 origin;
		geometry::vec3 angles;
		float delay; // seconds, negative: runs since before the match
	};

	struct sound
	{
		std::string alias;
		geometry::vec3 origin;
		std::optional<std::array<float, 2>> pause; // seconds between two plays, none: a loop
	};

	struct list
	{
		std::vector<effect> effects;
		std::vector<sound> sounds;
	};

	const list& read(const std::string& map_name); // of the createfx script
}
