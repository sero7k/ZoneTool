#pragma once

#include "map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::map_effects
	{
		std::string iw7_effect_name(const std::string& bo3_name);
		std::string loadfx_path(const std::string& bo3_name);

		std::vector<const XModel*> models(const std::vector<map_entities::entity>& ents);

		std::vector<std::string> convert(const std::vector<map_entities::entity>& ents, const std::string& map,
			const GfxWorld* world = nullptr);
	}
}
