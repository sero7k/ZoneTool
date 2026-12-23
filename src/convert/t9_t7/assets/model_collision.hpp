#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::model_collision
{
	using triangle = std::array<std::array<float, 3>, 3>;

	struct triangle_mesh
	{
		std::uint32_t contents;
		std::uint32_t surface_flags;
		std::vector<triangle> triangles;
	};

	std::optional<zonetool::t9::model_collision> read(const XModel* model);
	std::vector<triangle_mesh> read_meshes(const XModel* model);
	void add_surfaces(const XModel* asset, zonetool::t7::XModel& converted, utils::memory::allocator& allocator);
}
