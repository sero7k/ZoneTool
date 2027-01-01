#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::sound
{
	struct room
	{
		std::string name;
		bool indoor;
	};

	bool exists(const std::string& alias);
	std::vector<std::optional<room>> read_rooms(const MapEnts* map_ents); // one for each client trigger, none: no sound zone
	void dump(const map_source& map);
}
