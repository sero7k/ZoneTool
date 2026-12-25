#pragma once

#include "../../include.hpp"

#include <iw7_h1/assets/collision_brushes.hpp>
#include <iw7_h1/assets/collision_models.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace shared = zonetool::iw7::converter::h1::clipmap;

	constexpr std::size_t max_verts = 326656; // 255 segments of 1024 and a 16 bit index

	struct placed_collision_model
	{
		std::string name;
		std::array<float, 3> origin;
		float inv_scaled_axis[3][3];
		shared::box bounds;
	};

	struct tree_leaf
	{
		std::uint64_t code; // of its place
		std::size_t slot;
		std::span<const std::uint32_t> items;
	};

	class triangle_tree
	{
	public:
		explicit triangle_tree(const std::vector<shared::collision_material>& materials);

		shared::collision_roots add(const std::vector<shared::collision_triangle>& triangles);
		bool has_addressable_verts() const;
		std::size_t vert_count() const;
		void write(target::ClipInfo& info, utils::memory::allocator& allocator) const;

	private:
		int add_partition(const std::vector<shared::collision_triangle>& triangles, std::span<const std::uint32_t> items);
		void build_node(std::size_t slot, const std::vector<shared::collision_triangle>& triangles, const std::vector<shared::box>& bounds,
			std::span<std::uint32_t> items, std::uint16_t material);
		std::uint8_t* make_walkable_edges(utils::memory::allocator& allocator) const;

		const std::vector<shared::collision_material>& materials_;
		shared::collision_output output_;
		std::vector<tree_leaf> leaves_;
	};

	void write_static_models(const std::vector<placed_collision_model>& models, target::ClipInfo& info, utils::memory::allocator& allocator);
}
