#pragma once
#include "sea.hpp"

namespace zonetool::t9::converter::t7::sun
{
	void build(const Districts* asset, const GfxWorld* source, const TerrainRegionList* terrain, const std::string& map_name, unsigned int light_count, const EntityList* entities, zonetool::t7::GfxWorld& world,
		utils::memory::allocator& allocator);
	std::optional<sea::sea_light> get_sea_light(const Districts* asset);
	std::array<float, 3> get_white_balance(const Districts* asset);
}
