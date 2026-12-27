#pragma once

namespace zonetool::h1
{
	namespace converter::iw7
	{
		struct sight_triangle
		{
			float verts[3][3];
			float normal[3];
			float mins[3];
			float maxs[3];
		};

		struct sight_brush
		{
			std::vector<std::array<float, 4>> planes;
			float mins[3];
			float maxs[3];
		};

		struct world_sight
		{
			float bounds_min[3];
			float bounds_max[3];
			std::vector<sight_triangle> triangles;
			std::vector<sight_brush> brushes;
			std::unordered_map<std::uint64_t, std::vector<unsigned int>> triangle_buckets;
			std::unordered_map<std::uint64_t, std::vector<unsigned int>> brush_buckets;
		};

		namespace gfx_world
		{
			zonetool::iw7::GfxWorld* convert(GfxWorld* asset, utils::memory::allocator& allocator);
			void dump(GfxWorld* asset);
		}
	}
}
