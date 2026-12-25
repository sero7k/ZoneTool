#pragma once
#include "gfxworld.hpp"

namespace zonetool::iw8::converter::iw7::decalvolume
{
	struct projected_point
	{
		std::array<float, 3> position;
		std::array<float, 3> normal;
		std::array<float, 2> lightmap;
		std::array<float, 3> local; // box coordinates, depth from -1 to 1
	};

	struct decal_volume
	{
		std::array<float, 3> center;
		std::array<std::array<float, 3>, 3> axes;
		std::array<float, 3> half_size;
		std::array<float, 6> uv_transform;
		std::array<float, 3> mask_range; // start, end, strength
		float depth_fade;
		unsigned int material;
		unsigned int mask;
		unsigned int sort;
	};

	struct pending_surface
	{
		std::vector<zonetool::iw7::GfxWorldVertex> vertices;
		unsigned int source_surface;
	};

	void project(const GfxWorld* asset, gfxworld::world_geometry& geometry, utils::memory::allocator& allocator);

	enum decal_texture : unsigned char
	{
		texture_color = 0,
		texture_normal = 9,
		texture_opacity = 27,
		texture_mask = 59,
	};

	enum decal_constant : unsigned char
	{
		constant_layer = 0,
		constant_tint = 9,
		constant_ranges = 54,
	};
}
