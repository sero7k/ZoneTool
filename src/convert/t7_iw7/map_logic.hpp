#pragma once

#include "map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::map_logic
	{
		struct level_script
		{
			std::string main;
			std::string functions;
			std::set<std::string> effects;
		};

		constexpr auto max_model_surfaces = 64u; // H1 draws about 95 surfaces of an entity

		std::vector<const XModel*> models(const std::vector<map_entities::entity>& ents);
		std::vector<const XModel*> destructible_models(const std::vector<map_entities::entity>& ents);
		std::vector<std::string> part_names(const XModel* model);
		std::set<std::string> effects(const std::vector<map_entities::entity>& ents);
		void convert_entities(std::vector<map_entities::entity>& ents);
		std::vector<std::string> dump_props(const std::string& map);
		level_script make_script(const std::vector<map_entities::entity>& ents);
	}
}
