#pragma once

namespace zonetool::t9::converter::t7::terrain
{
	struct tile
	{
		std::vector<std::array<float, 3>> positions;
		std::vector<std::uint16_t> indices;
		std::vector<std::uint8_t> layers;
		unsigned int width;
		unsigned int height;
		float mins[3];
		float maxs[3];
		float cell_size;
	};

	std::vector<std::optional<std::array<float, 3>>> read_layer_colors(const TerrainGfx* terrain);
	std::vector<tile> build_tiles(const TerrainRegionList* regions, unsigned int step, const std::string& map_name);
}
