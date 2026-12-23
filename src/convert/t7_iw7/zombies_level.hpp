#pragma once

#include "map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::zombies_level
	{
		std::string main_body();
		std::string functions(const std::vector<map_entities::entity>& ents, const std::string& t7_map);

		std::vector<std::string> dump_map_script(const std::string& map);
		void dump_base(const std::string& map);
		std::vector<std::string> dump_hud_tables(const std::string& map);
		std::vector<std::string> dump_impact_effects(const std::string& map);
	}
}
