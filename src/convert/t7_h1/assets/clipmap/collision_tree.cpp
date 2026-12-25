#include <std_include.hpp>
#include "collision_tree.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		using shared::box;
		using shared::collision_triangle;
		using shared::vec3;

		constexpr std::uint32_t segment_size = 1024;
		constexpr std::uint32_t max_segment = 0xFF;
		constexpr std::uint32_t window_size = 60000; // a partition adds at most 48 verts to its 16 bit window

		std::uint64_t get_morton_code(const vec3& point, const box& bounds)
		{
			std::uint64_t code{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto size = std::max(bounds.max[axis] - bounds.min[axis], 1.0f);
				const auto cell = static_cast<std::uint32_t>((point[axis] - bounds.min[axis]) / size * 65535.0f);
				for (auto bit = 0; bit < 16; bit++)
				{
					code |= static_cast<std::uint64_t>(cell >> bit & 1) << (bit * 3 + axis);
				}
			}

			return code;
		}

		std::span<const std::array<vec3, 3>> get_triangles(const shared::collision_output& output, const target::CollisionPartition& partition)
		{
			return std::span(output.tri_verts).subspan(partition.firstTri, partition.triCount);
		}

		std::vector<std::uint32_t> order_partitions(const shared::collision_output& output)
		{
			box bounds;
			std::vector<vec3> centers;
			for (const auto& partition : output.partitions)
			{
				box partition_bounds;
				for (const auto& vert : get_triangles(output, partition) | std::views::join)
				{
					partition_bounds.include(vert);
				}

				bounds.include(centers.emplace_back(partition_bounds.center()));
			}

			std::vector<std::pair<std::uint64_t, std::uint32_t>> order;
			for (auto i = 0u; i < centers.size(); i++)
			{
				order.emplace_back(get_morton_code(centers[i], bounds), i);
			}

			std::ranges::sort(order);
			const auto indices = order | std::views::values;
			return {indices.begin(), indices.end()};
		}

		template <typename T>
		std::span<T> split_items(std::vector<box>::const_iterator bounds, const std::span<T> items)
		{
			box centers;
			for (const auto item : items)
			{
				centers.include(bounds[item].center());
			}

			const auto axis = centers.longest_axis();
			const auto half = items.size() / 2;
			std::ranges::nth_element(items, items.begin() + half, {}, [&](const T item)
			{
				return bounds[item].min[axis] + bounds[item].max[axis];
			});

			return items.first(half);
		}

		void build_model_node(std::vector<target::SModelAabbNode>& nodes, const std::size_t slot, const std::vector<box>& bounds,
			const std::span<std::uint16_t> items, std::vector<std::uint16_t>& order)
		{
			box node_bounds;
			for (const auto item : items)
			{
				node_bounds.include(bounds[item]);
			}

			shared::set_bounds(nodes[slot].bounds, node_bounds);
			if (items.size() <= 4)
			{
				nodes[slot].firstChild = static_cast<unsigned short>(order.size());
				nodes[slot].childCount = static_cast<unsigned short>(items.size());
				order.insert(order.end(), items.begin(), items.end());
				return;
			}

			const auto below = split_items(bounds.begin(), items);
			const auto first_child = nodes.size();
			nodes.resize(first_child + 2);
			nodes[slot].firstChild = static_cast<unsigned short>(bounds.size() + first_child);
			nodes[slot].childCount = 2;
			build_model_node(nodes, first_child, bounds, below, order);
			build_model_node(nodes, first_child + 1, bounds, items.subspan(below.size()), order);
		}
	}

	triangle_tree::triangle_tree(const std::vector<shared::collision_material>& materials)
		: materials_(materials)
	{
	}

	void triangle_tree::add_verts()
	{
		auto& output = this->output_;
		output.verts.clear();
		output.vert_lookup.clear();
		output.tri_indices.assign(output.tri_verts.size() * 3, 0);
		for (const auto index : order_partitions(output))
		{
			auto& partition = output.partitions[index];
			const auto vert_count = static_cast<std::uint32_t>(output.verts.size());
			const auto segment = vert_count > window_size ? std::min((vert_count - window_size) / segment_size, max_segment) : 0;
			const auto base = segment * segment_size;
			partition.firstVertSegment = static_cast<unsigned char>(segment);
			auto tri_index = static_cast<std::size_t>(partition.firstTri) * 3;
			for (const auto& vert : get_triangles(output, partition) | std::views::join)
			{
				const auto [found, is_new] = output.vert_lookup.try_emplace(vert, static_cast<std::uint32_t>(output.verts.size()));
				if (!is_new && found->second < base)
				{
					found->second = static_cast<std::uint32_t>(output.verts.size());
				}

				if (found->second == output.verts.size())
				{
					output.verts.push_back(vert);
				}

				output.tri_indices[tri_index++] = static_cast<std::uint16_t>(found->second - base);
			}
		}
	}

	int triangle_tree::add_partition(const std::vector<collision_triangle>& triangles, const std::span<const std::uint32_t> items)
	{
		auto& output = this->output_;
		target::CollisionPartition partition{};
		partition.triCount = static_cast<unsigned char>(items.size());
		partition.firstTri = static_cast<int>(output.tri_verts.size());
		for (const auto item : items)
		{
			const auto& source = triangles[item].verts;
			output.tri_verts.push_back({source[0], source[2], source[1]}); // front face order (0x4CEB40)
		}

		output.partitions.push_back(partition);
		return static_cast<int>(output.partitions.size() - 1);
	}

	void triangle_tree::build_node(const std::size_t slot, const std::vector<collision_triangle>& triangles, const std::vector<box>& bounds,
		const std::span<std::uint32_t> items, const std::uint16_t material)
	{
		box node_bounds;
		for (const auto item : items)
		{
			node_bounds.include(bounds[item]);
		}

		node_bounds.expand(0.01f);
		auto& trees = this->output_.aabb_trees;
		shared::set_bounds(trees[slot], node_bounds);
		trees[slot].materialIndex = material;
		if (items.size() <= 16)
		{
			trees[slot].childCount = 0;
			trees[slot].u.partitionIndex = this->add_partition(triangles, items);
			return;
		}

		const auto below = split_items(bounds.begin(), items);
		const auto first_child = trees.size();
		trees.resize(first_child + 2);
		trees[slot].childCount = 2;
		trees[slot].u.firstChildIndex = static_cast<int>(first_child);
		this->build_node(first_child, triangles, bounds, below, material);
		this->build_node(first_child + 1, triangles, bounds, items.subspan(below.size()), material);
	}

	shared::collision_roots triangle_tree::add(const std::vector<collision_triangle>& triangles)
	{
		auto& trees = this->output_.aabb_trees;
		shared::collision_roots roots{.first = static_cast<unsigned int>(trees.size())};
		std::map<std::uint16_t, std::vector<std::uint32_t>> by_material;
		std::vector<box> bounds;
		for (const auto& triangle : triangles)
		{
			by_material[triangle.material].push_back(static_cast<std::uint32_t>(bounds.size()));
			bounds.push_back(shared::triangle_bounds(triangle));
			roots.bounds.include(bounds.back());
			roots.contents |= this->materials_[triangle.material].contents;
		}

		roots.count = static_cast<unsigned int>(by_material.size());
		trees.resize(trees.size() + by_material.size());
		auto slot = roots.first;
		for (auto& [material, items] : by_material)
		{
			this->build_node(slot++, triangles, bounds, items, material);
		}

		return roots;
	}

	bool triangle_tree::has_addressable_verts() const
	{
		return this->output_.verts.size() <= max_segment * segment_size + 0x10000;
	}

	std::size_t triangle_tree::vert_count() const
	{
		return this->output_.verts.size();
	}

	std::uint8_t* triangle_tree::make_walkable_edges(utils::memory::allocator& allocator) const
	{
		const auto count = this->output_.tri_verts.size();
		auto* bits = allocator.allocate_array<std::uint8_t>(((count * 3 + 31) >> 3) & 0x1FFFFFFC);
		for (auto i = 0u; i < count; i++)
		{
			const auto& verts = this->output_.tri_verts[i];
			const auto normal = shared::cross(shared::operator-(verts[0], verts[2]), shared::operator-(verts[0], verts[1]));
			const auto size = shared::length(normal);
			if (size <= 0.0f || normal[2] < 0.7f * size)
			{
				continue;
			}

			for (auto bit = i * 3; bit < i * 3 + 3; bit++)
			{
				bits[bit >> 3] |= static_cast<std::uint8_t>(1 << (bit & 7));
			}
		}

		return bits;
	}

	void triangle_tree::write(target::ClipInfo& info, utils::memory::allocator& allocator) const
	{
		const auto& output = this->output_;
		info.pCollisionTree.aabbTreeCount = static_cast<int>(output.aabb_trees.size());
		info.pCollisionTree.aabbTrees = shared::copy_vector(output.aabb_trees, allocator);

		auto& data = info.pCollisionData;
		data.vertCount = static_cast<unsigned int>(output.verts.size());
		data.verts = allocator.allocate_array<target::vec3_t>(output.verts.size());
		for (auto i = 0u; i < output.verts.size(); i++)
		{
			std::ranges::copy(output.verts[i], data.verts[i]);
		}

		data.triCount = static_cast<int>(output.tri_verts.size());
		data.triIndices = shared::copy_vector(output.tri_indices, allocator);
		data.triEdgeIsWalkable = this->make_walkable_edges(allocator);
		data.partitionCount = static_cast<int>(output.partitions.size());
		data.partitions = shared::copy_vector(output.partitions, allocator);
	}

	void write_static_models(const std::vector<placed_collision_model>& models, target::ClipInfo& info, utils::memory::allocator& allocator)
	{
		std::vector<box> bounds;
		std::vector<std::uint16_t> items;
		for (const auto& model : models)
		{
			items.push_back(static_cast<std::uint16_t>(bounds.size()));
			bounds.push_back(model.bounds);
		}

		std::vector<target::SModelAabbNode> nodes(1);
		std::vector<std::uint16_t> order;
		if (!models.empty())
		{
			build_model_node(nodes, 0, bounds, items, order);
		}

		if (models.size() + nodes.size() > 0xFFFF)
		{
			throw std::runtime_error("clipmap: too many static models for the H1 static model tree");
		}

		std::unordered_map<std::string, target::XModel*> stubs;
		info.sCollisionData.numStaticModels = static_cast<unsigned int>(order.size());
		info.sCollisionData.staticModelList = allocator.allocate_array<target::cStaticModel_s>(order.size());
		for (auto i = 0u; i < order.size(); i++)
		{
			const auto& source = models[order[i]];
			auto& stub = stubs[source.name];
			if (!stub)
			{
				stub = allocator.allocate<target::XModel>();
				stub->name = allocator.duplicate_string(source.name);
			}

			auto& model = info.sCollisionData.staticModelList[i];
			model.xmodel = stub;
			std::ranges::copy(source.origin, model.origin);
			std::memcpy(model.invScaledAxis, source.inv_scaled_axis, sizeof(model.invScaledAxis));
			shared::set_bounds(model.absBounds, source.bounds);
		}

		info.sCollisionTree.numStaticModels = static_cast<unsigned short>(order.size());
		info.sCollisionTree.smodelNodeCount = static_cast<unsigned short>(nodes.size());
		info.sCollisionTree.smodelNodes = shared::copy_vector(nodes, allocator);
	}
}
