#pragma once
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::model_physics
{
	std::uint32_t convert_contents(std::uint32_t contents);
	void add_collision(zonetool::t7::XModel& converted, const XModel* source, const xmodel::physical_options& options, utils::memory::allocator& allocator);
	zonetool::t7::XSurfaceCollisionTree* make_collision_tree(const float (*positions)[3], const std::uint16_t (*triangles)[3], std::uint32_t first_triangle,
		std::uint32_t triangle_count, utils::memory::allocator& allocator);
	std::string dump(const PhysPreset* preset);
}
