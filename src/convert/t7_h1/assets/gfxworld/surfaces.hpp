#pragma once

#include "../gfxworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	struct world_vertex_position // GfxWorldVertexData0
	{
		float xyz[3];
	};

	struct world_vertex_attributes // GfxWorldVertexData1
	{
		std::uint8_t color[4];
		float uv[2];
		std::uint32_t normal;
		std::uint32_t tangent;
	};
	static_assert(sizeof(world_vertex_attributes) == 20);

	struct box
	{
		std::array<float, 3> mins;
		std::array<float, 3> maxs;
	};

	bool casts_shadow(const Material* material);
	void add_surfaces(world_build& build);
	void add_volume_decals(world_build& build);
	void split_large_surfaces(world_build& build);
	void merge_surfaces(world_build& build);
	world_surface copy_triangles(const world_surface& surface, const std::vector<unsigned int>& triangles);
	target::Bounds get_bounds(const world_surface& surface);
	float get_max_edge_length(const world_surface& surface);
	target::GfxSurfaceBounds get_surface_bounds(const world_surface& surface);
}
