#pragma once

namespace zonetool::t9::converter::t7::terrain
{
	struct tile
	{
		std::vector<std::array<float, 3>> positions;
		std::vector<std::uint16_t> indices;
		std::uint8_t first_layer; // of its list
		std::vector<std::uint8_t> layers; // indices of get_layers
		unsigned int width;
		unsigned int height;
		float mins[3];
		float maxs[3];
		float cell_size;
	};

	struct grime_layer
	{
		const WeatherGrimeConsts* consts;
		const WeatherGrimeImages* images;
	};

	std::optional<grime_layer> find_grime_layer(); // of the loaded map
	std::vector<const TerrainLayer*> get_layers(const TerrainGfx* terrain); // of all T9 tiles, each has its own list
	std::vector<std::optional<std::array<float, 3>>> read_layer_colors(const TerrainGfx* terrain);
	std::vector<tile> build_tiles(const TerrainRegionList* regions, const TerrainGfx* terrain, unsigned int step, const std::string& map_name);
}
