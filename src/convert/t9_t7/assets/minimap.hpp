#pragma once

namespace zonetool::t9::converter::t7::minimap
{
	std::string dump(const Districts* districts, const EntityList* entities, const TerrainRegionList* terrain, const Material* terrain_material, const std::string& map_name);
}
