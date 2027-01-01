#include <std_include.hpp>
#include "clip_source.hpp"
#include "collision_mesh.hpp"

namespace zonetool::h1::converter::t7::collision_mesh
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::triangle;
		using geometry::vec3;

		constexpr auto max_patch_triangles = 16u;
		constexpr auto flat_tolerance = 0.1f;
		constexpr auto walkable_slope = 0.7f;

		vec3 get_area_normal(const triangle& corners)
		{
			return geometry::cross(geometry::subtract(corners[1], corners[0]), geometry::subtract(corners[2], corners[0]));
		}

		double get_hull_area(std::vector<std::array<double, 2>> points)
		{
			std::ranges::sort(points);
			const auto turn = [](const auto& a, const auto& b, const auto& c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
			auto area = 0.0;
			for (auto side = 0; side < 2; side++)
			{
				std::vector<std::array<double, 2>> chain;
				for (const auto& point : points)
				{
					while (chain.size() >= 2 && turn(chain[chain.size() - 2], chain.back(), point) <= 0.0)
					{
						chain.pop_back();
					}

					chain.push_back(point);
				}

				for (auto i = 0u; i + 1 < chain.size(); i++)
				{
					area += (chain[i][0] * chain[i + 1][1] - chain[i][1] * chain[i + 1][0]) * 0.5;
				}

				std::ranges::reverse(points);
			}

			return area;
		}

		bool is_convex(const patch& triangles)
		{
			vec3 normal{};
			for (const auto& corners : triangles)
			{
				const auto part = get_area_normal(corners);
				normal = {normal[0] + part[0], normal[1] + part[1], normal[2] + part[2]};
			}

			const auto size = geometry::length(normal);
			if (size <= 0.0f)
			{
				return false;
			}

			normal = geometry::scale(normal, 1.0f / size);
			auto across = geometry::cross(std::abs(normal[2]) < 0.9f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f}, normal);
			across = geometry::scale(across, 1.0f / geometry::length(across));
			const auto up = geometry::cross(normal, across);

			auto lowest = 0.0f;
			auto highest = 0.0f;
			auto area = 0.0;
			std::vector<std::array<double, 2>> points;
			for (const auto& corners : triangles)
			{
				const auto part = geometry::dot(get_area_normal(corners), normal);
				if (part <= 0.0f)
				{
					return false;
				}

				area += part * 0.5;
				for (const auto& corner : corners)
				{
					const auto offset = geometry::subtract(corner, triangles.front().front());
					const auto height = geometry::dot(offset, normal);
					lowest = std::min(lowest, height);
					highest = std::max(highest, height);
					points.push_back({geometry::dot(offset, across), geometry::dot(offset, up)});
				}
			}

			return highest - lowest <= flat_tolerance && get_hull_area(std::move(points)) <= area * 1.01 + 0.01;
		}

		bool shares_edge(const patch& a, const patch& b)
		{
			auto shared = 0;
			std::set<vec3> corners;
			std::ranges::for_each(a | std::views::join, [&](const vec3& corner) { corners.insert(corner); });
			std::set<vec3> others;
			std::ranges::for_each(b | std::views::join, [&](const vec3& corner) { others.insert(corner); });
			for (const auto& corner : others)
			{
				shared += corners.contains(corner);
			}

			return shared >= 2;
		}

		void set_bounds(target::CollisionAabbTree& node, const patch& triangles)
		{
			geometry::box bounds;
			std::ranges::for_each(triangles | std::views::join, [&](const vec3& corner) { bounds.include(corner); });
			for (auto axis = 0; axis < 3; axis++)
			{
				node.origin[axis] = (bounds.min[axis] + bounds.max[axis]) * 0.5f;
				node.halfSize[axis] = (bounds.max[axis] - bounds.min[axis]) * 0.5f + 0.01f;
			}
		}
	}

	std::vector<patch> make_convex_patches(const std::vector<triangle>& triangles)
	{
		std::vector<patch> patches;
		for (const auto& corners : triangles)
		{
			if (geometry::length(get_area_normal(corners)) > 0.001f)
			{
				patches.push_back({corners});
			}
		}

		for (auto merged = true; merged;)
		{
			merged = false;
			for (auto a = 0u; a < patches.size(); a++)
			{
				for (auto b = a + 1; b < patches.size();)
				{
					auto joined = patches[a];
					joined.insert(joined.end(), patches[b].begin(), patches[b].end());
					if (joined.size() > max_patch_triangles || !shares_edge(patches[a], patches[b]) || !is_convex(joined))
					{
						b++;
						continue;
					}

					patches[a] = std::move(joined);
					patches.erase(patches.begin() + b);
					merged = true;
				}
			}
		}

		return patches;
	}

	builder::builder(const ClipInfo& source) : source_(source)
	{
		const std::span nodes(source.pCollisionTree.aabbTrees, source.pCollisionTree.aabbTreeCount);
		for (const auto& node : nodes)
		{
			auto& converted = this->nodes_.emplace_back();
			std::copy_n(node.midPoint, 3, converted.origin);
			std::copy_n(node.halfSize, 3, converted.halfSize);
			converted.materialIndex = node.materialIndex;
			converted.childCount = node.childCount;
			converted.u.firstChildIndex = node.u.firstChildIndex;
		}

		for (auto i = 0u; i < nodes.size(); i++)
		{
			if (!nodes[i].childCount)
			{
				this->convert_leaf(i, source.pCollisionData.partitions[nodes[i].u.partitionIndex]);
			}
		}
	}

	void builder::convert_leaf(const std::size_t node, const CollisionPartition& partition)
	{
		std::vector<triangle> triangles;
		for (auto i = 0u; i < partition.triCount; i++)
		{
			triangles.push_back(clip_source::read_triangle(this->source_.pCollisionData, partition, i));
		}

		const auto patches = make_convex_patches(triangles);
		if (patches.size() < 2)
		{
			this->set_partition(node, patches.empty() ? patch{triangles} : patches.front());
			return;
		}

		const auto first_child = this->nodes_.size();
		const auto parent = this->nodes_[node];
		this->nodes_[node].childCount = static_cast<std::uint16_t>(patches.size());
		this->nodes_[node].u.firstChildIndex = static_cast<int>(first_child);
		this->nodes_.resize(first_child + patches.size(), parent);
		for (auto i = 0u; i < patches.size(); i++)
		{
			this->nodes_[first_child + i].childCount = 0;
			set_bounds(this->nodes_[first_child + i], patches[i]);
			this->set_partition(first_child + i, patches[i]);
		}
	}

	void builder::set_partition(const std::size_t node, const patch& triangles)
	{
		target::CollisionPartition partition{};
		partition.triCount = static_cast<std::uint8_t>(triangles.size());
		partition.firstTri = static_cast<int>(this->indices_.size() / 3);
		partition.fuind = static_cast<int>(this->unique_indices_.size());
		std::set<std::uint32_t> unique;
		for (const auto& corners : triangles)
		{
			const auto normal = get_area_normal(corners);
			const auto is_walkable = normal[2] != 0.0f && -normal[2] >= walkable_slope * geometry::length(normal);
			for (const auto& corner : corners)
			{
				const auto index = this->add_vert(corner);
				unique.insert(index);
				this->indices_.push_back(index);
				this->walkable_edges_.push_back(is_walkable);
			}
		}

		partition.nuinds = static_cast<int>(unique.size());
		this->unique_indices_.insert(this->unique_indices_.end(), unique.begin(), unique.end());
		this->nodes_[node].u.partitionIndex = static_cast<int>(this->partitions_.size());
		this->partitions_.push_back(partition);
	}

	std::uint32_t builder::add_vert(const vec3& vert)
	{
		const auto [entry, added] = this->vert_lookup_.try_emplace(vert, static_cast<std::uint32_t>(this->verts_.size()));
		if (added)
		{
			this->verts_.push_back(vert);
		}

		return entry->second;
	}

	void builder::write(target::clipMap_t& converted, utils::memory::allocator& allocator)
	{
		converted.vertCount = static_cast<std::uint32_t>(this->verts_.size());
		converted.verts = reinterpret_cast<target::vec3_t*>(geometry::copy_array(this->verts_, allocator));
		converted.triCount = static_cast<int>(this->indices_.size() / 3);
		converted.triIndices = geometry::copy_array(this->indices_, allocator);
		converted.triEdgeIsWalkable = allocator.allocate_array<std::uint8_t>(((this->indices_.size() + 31) >> 3) & ~std::size_t{3});
		for (auto i = 0u; i < this->walkable_edges_.size(); i++)
		{
			converted.triEdgeIsWalkable[i >> 3] |= static_cast<std::uint8_t>(this->walkable_edges_[i] << (i & 7));
		}

		converted.partitionCount = static_cast<int>(this->partitions_.size());
		converted.partitions = geometry::copy_array(this->partitions_, allocator);
		converted.aabbTreeCount = static_cast<int>(this->nodes_.size());
		converted.aabbTrees = geometry::copy_array(this->nodes_, allocator);
		converted.info.nuinds = static_cast<std::uint32_t>(this->unique_indices_.size());
		converted.info.uinds = geometry::copy_array(this->unique_indices_, allocator);
	}
}
