#pragma once
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::minimap
{
	enum class scene_part
	{
		world,
		terrain,
		model_first,
		model,
	};

	using scene_callback = std::function<void(const float*, const float*, const float*, const xmodel::triangle_uvs&, const Material*, scene_part)>;

	void for_each_scene_triangle(const Districts* districts, const TerrainRegionList* terrain, const std::string& map_name, const scene_callback& callback);
	std::string dump(const Districts* districts, const EntityList* entities, const TerrainRegionList* terrain, const Material* terrain_material, const std::string& map_name);
}
