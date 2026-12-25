#pragma once

namespace zonetool::iw8::converter::iw7::gfxworld
{
	struct vertex_block
	{
		unsigned int first_vertex;
		unsigned int vertex_count;
	};

	struct decal_surface
	{
		std::string material;
		unsigned int source_surface;
		unsigned int first_vertex;
		unsigned int vertex_count;
		unsigned int base_index;
	};

	struct world_geometry
	{
		std::vector<zonetool::iw7::GfxWorldVertex> vertices;
		std::vector<unsigned short> indices;
		std::vector<vertex_block> blocks;
		std::vector<unsigned int> zone_index_base;
		std::vector<unsigned char> layer_data;
		std::vector<unsigned int> surface_layer_offsets;
		std::vector<decal_surface> decals; // before the transparent surfaces
	};

	struct static_model_range
	{
		unsigned int first;
		unsigned int count;
	};

	struct static_model_instance
	{
		const XModel* model;
		const GfxSModelInstanceData* data;
		const GfxStaticModel* static_model;
		const GfxStaticModelCollection* collection;
		unsigned char flags;
	};

	struct light_grid_probe
	{
		std::array<float, 3> origin;
		std::array<float, 27> coefficients;
		float sun_visibility;
	};

	zonetool::iw7::GfxPackedPlacement convert_placement(const GfxSModelInstanceData& instance);
	void dump(GfxWorld* asset);
}
