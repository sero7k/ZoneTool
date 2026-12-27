#pragma once

#include "glasses.hpp"

namespace zonetool::t9::converter::t7::gfxworld
{
	const GfxWorld* find_world(const Districts* asset);
	std::uint32_t get_surface_count(const GfxWorld* world); // the other surfaces are in the space of their entity
	void dump(const Districts* asset, const std::string& map_name, unsigned int light_count, const TerrainRegionList* terrain, const TerrainGfx* terrain_gfx, const ClipMap* clip_map, const EntityList* entities, const NavMesh* navmesh,
		const std::vector<glasses::pane>& panes, const std::vector<const ClipMapMesh*>& brush_meshes);
}
