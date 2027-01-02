#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::target_world // the parts that BO3 wants of every world, whatever its source
{
	struct world_geometry
	{
		std::vector<zonetool::t7::GfxSurface> surfaces; // opaque, decal, forward, trans
		std::array<std::uint32_t, 4> list_end;
		std::vector<bool> are_occluders; // one for each surface
		std::vector<float> albedos; // one for each surface
		std::vector<zonetool::t7::GfxSurface> brush_surfaces;
		std::vector<zonetool::t7::GfxBrushModel> brush_models; // brush model 1 and up, startSurfIndex in brush_surfaces
		std::vector<zonetool::t7::GfxStaticModelDrawInst> static_models;
		geometry::box bounds;
	};

	void build(const world_geometry& geometry, std::uint32_t dynent_count, zonetool::t7::GfxWorld& world, utils::memory::allocator& allocator);
	void build_umbra_tome(const world_geometry& geometry, const geometry::box& view_volume, zonetool::t7::GfxWorld& world, utils::memory::allocator& allocator);
}
