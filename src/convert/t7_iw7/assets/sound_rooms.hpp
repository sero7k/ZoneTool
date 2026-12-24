#pragma once

#include "../map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::sound_rooms
	{
		struct room_trigger
		{
			unsigned int model;
			std::string zone;
		};

		std::vector<room_trigger> find_triggers(const std::vector<map_entities::entity>& ents);
		void add_zones(zonetool::iw7::SoundTable& table, const std::string& map, const std::string& t7_map, const std::vector<map_entities::entity>& ents,
			utils::memory::allocator& allocator);
	}
}
