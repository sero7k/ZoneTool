#pragma once

namespace zonetool::t9::converter::t7::clutter
{
	struct instance
	{
		const XModel* model;
		StaticModelPlacement placement;
	};

	struct plant_groups // neighbours of one model that share a static model
	{
		const XModel* model;
		std::vector<std::vector<StaticModelPlacement>> groups;
	};

	struct joined_plants
	{
		std::vector<instance> single;
		std::vector<plant_groups> models;
		std::uint32_t group_size;
	};

	struct play_area
	{
		float mins[2];
		float maxs[2];
		std::vector<std::array<float, 3>> ground; // where a player can stand
	};

	bool is_in_range(const XModel* model, float scale, float distance);
	float get_distance(const play_area& area, const float* origin);
	std::vector<instance> build(const GfxWorld* world, const TerrainRegionList* regions, const TerrainGfx* terrain, const std::optional<play_area>& area, const std::string& map_name);
	joined_plants join(const std::vector<instance>& plants, std::size_t max_models);
}
