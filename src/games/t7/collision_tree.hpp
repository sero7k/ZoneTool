#pragma once
#include "t7.hpp"

namespace zonetool::t7::collision_tree // of a rigid vertex list, traced by bullets
{
	using point = std::array<float, 3>;

	XSurfaceCollisionTree* make(const point* positions, const std::uint16_t* indices, std::uint32_t first_triangle, std::uint32_t triangle_count, utils::memory::allocator& allocator);
}
