#pragma once

#include "collision_geometry.hpp"

namespace zonetool::iw7::converter::h1::clipmap
{
	struct brush_side
	{
		vec3 normal;
		float dist;
		std::vector<std::uint8_t> neighbours;
	};

	struct collision_brush
	{
		box bounds;
		int contents{};
		std::uint16_t material{};
		std::uint16_t glass_piece{};
		std::array<std::vector<std::uint8_t>, 6> axial_neighbours;
		std::vector<brush_side> sides;
	};

	struct collision_shape
	{
		std::vector<collision_triangle> triangles;
		std::vector<collision_brush> brushes;
	};

	struct brush_tree
	{
		int root{};
		int contents{};
		box bounds;
	};

	struct hull_face
	{
		vec3 normal;
		float area;
		std::bitset<256> points;
	};

	struct hull_polygon
	{
		std::uint8_t side;
		std::vector<std::size_t> corners;
	};

	struct brush_split
	{
		int axis;
		float below_end;
		float above_begin;
		std::ptrdiff_t cost;
	};

	std::vector<std::array<vec3, 3>> triangulate_hull(const std::vector<vec3>& hull_points);
	std::optional<collision_brush> make_brush(const std::vector<vec3>& hull_points);
	collision_brush make_box_brush(const box& bounds);

	class brush_writer
	{
	public:
		brush_tree add(const std::vector<collision_brush>& brushes);
		void write(zonetool::h1::ClipInfo& info, utils::memory::allocator& allocator) const;

	private:
		std::size_t add_node(const std::vector<std::uint16_t>& items);
		std::optional<brush_split> find_split(const std::vector<std::uint16_t>& items) const;

		std::vector<collision_brush> brushes_;
		std::vector<zonetool::h1::cLeafBrushNode_s> nodes_{1};
		std::vector<std::vector<std::uint16_t>> leaf_lists_{1};
	};
}
