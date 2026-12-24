#pragma once

namespace zonetool::iw7::converter::h1::gfxworld
{
	struct world_model
	{
		unsigned int static_model;
		unsigned int first_surface;
		const XModel* model;
	};

	struct model_geometry
	{
		std::vector<GfxSurface> surfaces;
		std::vector<GfxSurfaceBounds> bounds;
		std::vector<unsigned int> group_sizes; // a leaf of the tree for each group
	};

	struct merged_world
	{
		GfxWorld* world;
		unsigned int first_model_surface;
		unsigned int model_surface_count;

		bool is_model_surface(const unsigned int surface) const
		{
			return surface - this->first_model_surface < this->model_surface_count;
		}
	};

	merged_world merge_static_models(GfxWorld* asset, Material* scene_copy_request, utils::memory::allocator& allocator);
}
