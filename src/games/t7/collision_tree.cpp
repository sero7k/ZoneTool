#include <std_include.hpp>
#include "collision_tree.hpp"

namespace zonetool::t7::collision_tree
{
	namespace
	{
		struct box
		{
			point min{FLT_MAX, FLT_MAX, FLT_MAX};
			point max{-FLT_MAX, -FLT_MAX, -FLT_MAX};

			void include(const box& other)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					this->min[axis] = std::min(this->min[axis], other.min[axis]);
					this->max[axis] = std::max(this->max[axis], other.max[axis]);
				}
			}
		};

		struct entry
		{
			std::uint32_t triangle;
			box bounds;
		};

		int find_longest_axis(const box& bounds)
		{
			auto longest = 0;
			for (auto axis = 1; axis < 3; axis++)
			{
				longest = bounds.max[axis] - bounds.min[axis] > bounds.max[longest] - bounds.min[longest] ? axis : longest;
			}

			return longest;
		}

		XSurfaceCollisionAabb pack(const box& bounds, const XSurfaceCollisionTree& tree)
		{
			XSurfaceCollisionAabb result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto scale = [&](const float value) { return std::clamp((value + tree.trans[axis]) * tree.scale[axis], 0.0f, 65535.0f); };
				result.mins[axis] = static_cast<std::uint16_t>(std::floor(scale(bounds.min[axis])));
				result.maxs[axis] = static_cast<std::uint16_t>(std::ceil(scale(bounds.max[axis])));
			}

			return result;
		}
	}

	XSurfaceCollisionTree* make(const point* positions, const std::uint16_t* indices, const std::uint32_t first_triangle, const std::uint32_t triangle_count, utils::memory::allocator& allocator)
	{
		constexpr auto max_leaf_triangles = 16u;
		std::vector<entry> entries;
		box bounds;
		for (auto i = first_triangle; i < first_triangle + triangle_count; i++)
		{
			auto& item = entries.emplace_back(entry{i, {}});
			for (auto corner = 0u; corner < 3; corner++)
			{
				const auto& position = positions[indices[i * 3 + corner]];
				item.bounds.include({position, position});
			}

			bounds.include(item.bounds);
		}

		auto* tree = allocator.allocate<XSurfaceCollisionTree>();
		for (auto axis = 0; axis < 3; axis++)
		{
			tree->trans[axis] = -bounds.min[axis];
			tree->scale[axis] = 65535.0f / std::max(bounds.max[axis] - bounds.min[axis], 0.01f);
		}

		std::vector<XSurfaceCollisionNode> nodes(1);
		std::vector<std::pair<std::size_t, std::size_t>> ranges{{0, entries.size()}};
		for (std::size_t index = 0; index < nodes.size(); index++)
		{
			const auto [begin, end] = ranges[index];
			box node_bounds;
			std::for_each(entries.begin() + begin, entries.begin() + end, [&](const entry& item) { node_bounds.include(item.bounds); });
			nodes[index].aabb = pack(node_bounds, *tree);
			if (end - begin <= max_leaf_triangles)
			{
				nodes[index].childBeginIndex = static_cast<std::uint16_t>(begin);
				nodes[index].childCount = static_cast<std::uint16_t>(0x8000 | (end - begin));
				continue;
			}

			const auto axis = find_longest_axis(node_bounds);
			const auto middle = (begin + end) / 2;
			std::ranges::nth_element(entries.begin() + begin, entries.begin() + middle, entries.begin() + end, {}, [&](const entry& item) { return item.bounds.min[axis] + item.bounds.max[axis]; });
			nodes[index].childBeginIndex = static_cast<std::uint16_t>(nodes.size());
			nodes[index].childCount = 2;
			nodes.resize(nodes.size() + 2);
			ranges.emplace_back(begin, middle);
			ranges.emplace_back(middle, end);
		}

		tree->nodeCount = static_cast<std::uint32_t>(nodes.size());
		tree->nodes = allocator.allocate_array<XSurfaceCollisionNode>(nodes.size());
		std::ranges::copy(nodes, tree->nodes);
		tree->leafCount = static_cast<std::uint32_t>(entries.size());
		tree->leafs = allocator.allocate_array<XSurfaceCollisionLeaf>(entries.size());
		std::ranges::transform(entries, tree->leafs, [](const entry& item) { return XSurfaceCollisionLeaf{static_cast<std::uint16_t>(0x8000 | item.triangle)}; });
		return tree;
	}
}
