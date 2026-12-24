#include <std_include.hpp>
#include "world_tree.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		constexpr auto leaf_size = 8u;

		target::Bounds join_bounds(const std::span<const tree_item> items)
		{
			target::Bounds result{};
			for (auto axis = 0; axis < 3 && !items.empty(); axis++)
			{
				auto min = std::numeric_limits<float>::max();
				auto max = std::numeric_limits<float>::lowest();
				for (const auto& item : items)
				{
					min = std::min(min, item.bounds.midPoint[axis] - item.bounds.halfSize[axis]);
					max = std::max(max, item.bounds.midPoint[axis] + item.bounds.halfSize[axis]);
				}

				result.midPoint[axis] = (min + max) * 0.5f;
				result.halfSize[axis] = (max - min) * 0.5f;
			}

			return result;
		}

		int find_split_axis(const std::span<const tree_item> items)
		{
			std::array<float, 3> extents{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto [min, max] = std::ranges::minmax(items | std::views::transform([&](const tree_item& item) { return item.bounds.midPoint[axis]; }));
				extents[axis] = max - min;
			}

			return static_cast<int>(std::ranges::max_element(extents) - extents.begin());
		}

		class tree_builder
		{
		public:
			explicit tree_builder(std::vector<tree_item> tree_items)
				: items(std::move(tree_items)), nodes(1), ranges(1)
			{
				this->ranges.front() = {0, this->items.size()};
			}

			void split(const std::size_t node, const std::size_t begin, const std::size_t end)
			{
				this->ranges[node] = {begin, end};
				if (end - begin <= leaf_size)
				{
					return;
				}

				const auto range = std::span(this->items).subspan(begin, end - begin);
				const auto axis = find_split_axis(range);
				const auto half = range.size() / 2;
				std::ranges::nth_element(range, range.begin() + half, {}, [&](const tree_item& item) { return item.bounds.midPoint[axis]; });
				const auto child = this->add_children(node);
				this->split(child, begin, begin + half);
				this->split(child + 1, begin + half, end);
			}

			std::size_t add_children(const std::size_t node)
			{
				const auto child = this->nodes.size();
				this->nodes[node].childCount = 2;
				this->nodes[node].childrenOffset = static_cast<int>((child - node) * sizeof(target::GfxAabbTree));
				this->nodes.resize(child + 2);
				this->ranges.resize(child + 2);
				return child;
			}

			std::vector<tree_item> items;
			std::vector<target::GfxAabbTree> nodes;
			std::vector<std::pair<std::size_t, std::size_t>> ranges;
		};
	}

	world_tree build_tree(std::vector<tree_item> items, const std::vector<tree_item>& skies, utils::memory::allocator& allocator)
	{
		const auto world_size = items.size();
		items.insert(items.end(), skies.begin(), skies.end());
		tree_builder builder(std::move(items));
		if (skies.empty())
		{
			builder.split(0, 0, world_size);
		}
		else
		{
			const auto child = builder.add_children(0);
			builder.split(child, 0, world_size);
			builder.ranges[child + 1] = {world_size, builder.items.size()};
		}

		world_tree result{};
		std::vector<unsigned short> models;
		std::vector<std::size_t> first_surface;
		for (const auto& item : builder.items)
		{
			first_surface.emplace_back(result.surfaces.size());
			if (item.model)
			{
				models.emplace_back(static_cast<unsigned short>(item.index));
			}
			else
			{
				result.surfaces.emplace_back(item.index);
			}
		}

		first_surface.emplace_back(result.surfaces.size());
		auto* model_indexes = allocator.allocate_array<unsigned short>(models.size());
		std::ranges::copy(models, model_indexes);
		for (auto i = 0u; i < builder.nodes.size(); i++)
		{
			const auto [begin, end] = builder.ranges[i];
			auto& node = builder.nodes[i];
			node.bounds = join_bounds(std::span(builder.items).subspan(begin, end - begin));
			node.startSurfIndex = static_cast<int>(first_surface[begin]);
			node.surfaceCount = static_cast<unsigned short>(first_surface[end] - first_surface[begin]);
			node.smodelIndexCount = static_cast<unsigned short>(end - begin - node.surfaceCount);
			node.smodelIndexes = node.smodelIndexCount ? model_indexes + (begin - first_surface[begin]) : nullptr;
		}

		result.nodes = std::move(builder.nodes);
		return result;
	}
}
