#pragma once

#include "gfximage.hpp"

namespace zonetool::iw7::converter::iw8::gfxworld
{
	struct world_geometry
	{
		std::vector<unsigned char> positions;
		std::vector<unsigned char> aux;
		std::vector<unsigned short> indices;
		std::vector<zonetool::iw8::GfxWorldSurfData> surf_data;
		std::vector<unsigned int> base_index;
		std::vector<unsigned char> valid;
	};

	struct smodel_layout
	{
		const XModel* model;
		unsigned int first_surface;
		unsigned int surface_count;
		unsigned char lod_count;
		zonetool::iw8::GfxStaticModelLOD lod_info[6];
		float lod_dist[6];
	};

	struct world_probe_grid
	{
		std::vector<std::array<float, 27>> probes;
		const GfxGpuLightGridProbePosition* positions;
		std::unordered_map<std::uint64_t, std::vector<unsigned int>> cells;
	};

	struct baked_vertex
	{
		std::array<float, 3> position;
		std::array<float, 3> normal;
		std::array<float, 3> ambient;
		std::array<float, 3> highlight;
		std::array<float, 3> direction;
	};

	struct baked_vertex_stats
	{
		unsigned int vertices;
		unsigned int outside_lightmap;
		unsigned int invalid_direction;
	};

	using lightmap_cache = std::unordered_map<int, std::optional<gfximage::lightmap_texels>>;

	struct light_grid_volume
	{
		GfxPackedPlacement placement;
		float box_min[3];
		float box_size[3];
		unsigned int dimensions[3];
		unsigned int start[3];
	};

	void dump(GfxWorld* asset);
}
