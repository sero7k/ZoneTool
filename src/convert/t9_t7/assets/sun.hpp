#pragma once

namespace zonetool::t9::converter::t7::sun
{
	void build(const Districts* asset, const TerrainRegionList* terrain, const std::string& map_name, unsigned int light_count, const EntityList* entities, zonetool::t7::GfxWorld& world,
		utils::memory::allocator& allocator);
}
