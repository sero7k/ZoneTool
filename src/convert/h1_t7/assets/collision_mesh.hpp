#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::collision_mesh
{
	using patch = std::vector<geometry::triangle>;

	std::vector<patch> make_convex_patches(const std::vector<geometry::triangle>& triangles);

	class builder // BO3 traces a partition as one convex hull (sub_1423A73C0)
	{
	public:
		explicit builder(const ClipInfo& source);
		void write(zonetool::t7::clipMap_t& converted, utils::memory::allocator& allocator);

	private:
		const ClipInfo& source_;
		std::vector<zonetool::t7::CollisionAabbTree> nodes_;
		std::vector<zonetool::t7::CollisionPartition> partitions_;
		std::vector<geometry::vec3> verts_;
		std::vector<std::uint32_t> indices_;
		std::vector<std::uint32_t> unique_indices_;
		std::vector<std::uint8_t> walkable_edges_;
		std::map<geometry::vec3, std::uint32_t> vert_lookup_;

		void convert_leaf(std::size_t node, const CollisionPartition& partition);
		void set_partition(std::size_t node, const patch& triangles);
		std::uint32_t add_vert(const geometry::vec3& vert);
	};
}
