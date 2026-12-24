#pragma once

#include "collision_geometry.hpp"

#include <iw7/common/havok.hpp>

namespace zonetool::iw7::converter::h1::clipmap
{
	struct collision_hull
	{
		std::vector<vec3> points;
		std::uint16_t material;
	};

	struct shape_geometry
	{
		std::vector<collision_hull> hulls;
		std::vector<collision_triangle> triangles;
	};

	using shape_material = std::function<std::uint16_t(std::uint16_t tag, std::uint32_t surface_flags)>;

	bool read_shape(shape_geometry& output, const havok::binary::packfile_reader& reader, const void* shape, const shape_material& get_material);
	bool read_body(shape_geometry& output, const havok::binary::packfile_reader& reader, const hknpBodyCinfo& body, const shape_material& get_material);
	void append(shape_geometry& output, shape_geometry part, const placement& place);
	shape_geometry to_game_units(shape_geometry geometry);
}
