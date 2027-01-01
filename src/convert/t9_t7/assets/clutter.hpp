#pragma once

namespace zonetool::t9::converter::t7::clutter
{
	struct instance
	{
		const XModel* model;
		StaticModelPlacement placement;
	};

	struct patch // plants of one model that stand together
	{
		const XModel* model;
		std::vector<StaticModelPlacement> plants;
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
	std::vector<patch> join(std::span<const instance> plants, std::size_t max_models);
}
