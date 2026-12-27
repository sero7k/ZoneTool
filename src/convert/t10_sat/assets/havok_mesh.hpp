#pragma once

#include "havok_tree.hpp"

namespace zonetool::t10::converter::sat::havok
{
	using vec3 = std::array<float, 3>;

	struct bounds
	{
		vec3 min{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		vec3 max{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

		void add(const vec3& point);
		void add(const bounds& other);
		int longest_axis() const;
	};

	struct mesh_primitive
	{
		std::array<vec3, 4> points;
		bool is_quad;
		std::uint32_t interior_triangles;
		std::uint16_t shape_tag;

		bounds box() const;
	};

	struct bvh_node
	{
		std::array<std::array<std::uint8_t, 4>, 3> low;
		std::array<std::array<std::uint8_t, 4>, 3> high;
		std::array<std::uint8_t, 4> data;
	};

	struct mesh_section
	{
		std::array<std::int32_t, 3> offset;
		vec3 bvh_scale;
		std::array<std::int32_t, 3> bvh_offset;
		std::vector<bvh_node> nodes;
		std::vector<std::array<std::uint8_t, 4>> primitives;
		std::vector<std::array<std::uint16_t, 3>> vertices;
		std::vector<std::uint8_t> interior;
		std::vector<std::uint16_t> shape_tags;
		bounds box;
	};

	struct convex_primitive
	{
		std::vector<vec3> points;
		float radius;
		float precision;
	};

	struct tree_child
	{
		bounds box;
		std::uint32_t data;
	};

	struct tree_node
	{
		std::vector<tree_child> children;
		bool is_leaf;
	};

	std::vector<tree_node> make_box_tree(const std::vector<bounds>& boxes);
	node make_simd_tree(const std::vector<tree_node>& nodes);
	node make_mesh_shape(const std::vector<mesh_primitive>& primitives, node properties);

	std::vector<mesh_primitive> read_compressed_mesh(const node& shape, const tree_reader& source);
	std::vector<convex_primitive> read_compressed_convexes(const node& shape, const tree_reader& source);
}
