#pragma once
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::model_physics
{
	using triangle = std::array<std::array<float, 3>, 3>;

	struct bullet_shape
	{
		std::uint32_t bone;
		std::uint32_t contents;
		std::uint32_t surface_flags;
		std::vector<triangle> triangles;
	};

	std::uint32_t convert_contents(std::uint32_t contents);
	std::vector<bullet_shape> read_bullet_shapes(const XModel* model);
	bool stops_bullets(const XModel* source);
	void add_static_collision(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator);
	void add_collision(zonetool::t7::XModel& converted, const std::vector<xmodel::model_part>& parts, float scale, utils::memory::allocator& allocator);
	zonetool::t7::XSurfaceCollisionTree* make_collision_tree(const float (*positions)[3], const std::uint16_t (*triangles)[3], std::uint32_t first_triangle,
		std::uint32_t triangle_count, utils::memory::allocator& allocator);
	std::string dump(const PhysPreset* preset);
	const PhysPreset* find_preset(const XModel* model);
}
