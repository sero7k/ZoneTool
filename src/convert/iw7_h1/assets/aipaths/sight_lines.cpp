#include <std_include.hpp>

#include "../../include.hpp"
#include "sight_lines.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	using clipmap::cross;
	using clipmap::dot;
	using clipmap::operator-;

	namespace
	{
		bool is_hit(const sight_triangle& triangle, const vec3& from, const vec3& direction)
		{
			const auto normal = cross(direction, triangle.edge2);
			const auto size = dot(triangle.edge1, normal);
			if (std::abs(size) < 1e-6f)
			{
				return false;
			}

			const auto offset = from - triangle.corner;
			const auto u = dot(offset, normal) / size;
			const auto side = cross(offset, triangle.edge1);
			const auto v = dot(direction, side) / size;
			const auto distance = dot(triangle.edge2, side) / size;
			return u >= 0.0f && v >= 0.0f && u + v <= 1.0f && distance > 0.0f && distance < 1.0f;
		}
	}

	sight_lines::sight_lines(const zonetool::h1::clipMap_t& clipmap, const box& bounds, const std::vector<sight_triangle>& blockers)
		: bounds_(bounds), triangles_(blockers)
	{
		for (auto axis = 0; axis < 3; axis++)
		{
			this->size_[axis] = static_cast<int>((bounds.max[axis] - bounds.min[axis]) / 64.0f) + 1;
		}

		const auto& world = clipmap.leafs[1];
		for (auto i = 0u; i < world.collAabbCount; i++)
		{
			this->add_tree(*clipmap.pInfo, world.firstCollAabbIndex + i);
		}

		this->fill_cells();
	}

	void sight_lines::add_tree(const zonetool::h1::ClipInfo& info, const unsigned int index)
	{
		const auto& tree = info.pCollisionTree.aabbTrees[index];
		if (tree.childCount)
		{
			for (auto i = 0; i < tree.childCount; i++)
			{
				this->add_tree(info, tree.u.firstChildIndex + i);
			}

			return;
		}

		if (!(info.materials[tree.materialIndex].contents & zonetool::h1::CONTENTS_SOLID))
		{
			return;
		}

		const auto& data = info.pCollisionData;
		const auto& partition = data.partitions[tree.u.partitionIndex];
		for (auto i = 0; i < partition.triCount; i++)
		{
			std::array<vec3, 3> corners{};
			for (auto j = 0; j < 3; j++)
			{
				const auto vertex = data.triIndices[3 * (partition.firstTri + i) + j] + 1024 * partition.firstVertSegment;
				std::ranges::copy(data.verts[vertex], corners[j].begin());
			}

			this->triangles_.push_back({corners[0], corners[1] - corners[0], corners[2] - corners[0]});
		}
	}

	void sight_lines::fill_cells()
	{
		const auto for_each_cell = [&](auto&& callback)
		{
			for (auto i = 0u; i < this->triangles_.size(); i++)
			{
				const auto& [corner, edge1, edge2] = this->triangles_[i];
				box area;
				area.include(corner);
				area.include(vec3{corner[0] + edge1[0], corner[1] + edge1[1], corner[2] + edge1[2]});
				area.include(vec3{corner[0] + edge2[0], corner[1] + edge2[1], corner[2] + edge2[2]});
				if (std::ranges::any_of(std::array{0, 1, 2}, [&](const int axis)
				{
					return area.max[axis] < this->bounds_.min[axis] || area.min[axis] > this->bounds_.max[axis];
				}))
				{
					continue;
				}

				const auto first = this->get_cell(area.min);
				const auto last = this->get_cell(area.max);
				for (auto z = first[2]; z <= last[2]; z++)
				{
					for (auto y = first[1]; y <= last[1]; y++)
					{
						for (auto x = first[0]; x <= last[0]; x++)
						{
							callback(this->get_index({x, y, z}), i);
						}
					}
				}
			}
		};

		this->first_items_.resize(static_cast<std::size_t>(this->size_[0]) * this->size_[1] * this->size_[2] + 1);
		for_each_cell([&](const std::size_t index, const std::uint32_t)
		{
			this->first_items_[index + 1]++;
		});

		std::partial_sum(this->first_items_.begin(), this->first_items_.end(), this->first_items_.begin());
		this->items_.resize(this->first_items_.back());
		auto next_items = this->first_items_;
		for_each_cell([&](const std::size_t index, const std::uint32_t triangle)
		{
			this->items_[next_items[index]++] = triangle;
		});
	}

	sight_lines::cell sight_lines::get_cell(const vec3& position) const
	{
		cell result{};
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto offset = std::clamp(position[axis], this->bounds_.min[axis], this->bounds_.max[axis]) - this->bounds_.min[axis];
			result[axis] = std::min(static_cast<int>(offset / 64.0f), this->size_[axis] - 1);
		}

		return result;
	}

	std::size_t sight_lines::get_index(const cell& position) const
	{
		return (static_cast<std::size_t>(position[2]) * this->size_[1] + position[1]) * this->size_[0] + position[0];
	}

	bool sight_lines::is_blocked(const cell& position, const vec3& from, const vec3& direction) const
	{
		const auto index = this->get_index(position);
		return std::any_of(this->items_.begin() + this->first_items_[index], this->items_.begin() + this->first_items_[index + 1],
			[&](const std::uint32_t triangle)
		{
			return is_hit(this->triangles_[triangle], from, direction);
		});
	}

	bool sight_lines::is_clear(const vec3& from, const vec3& to) const
	{
		const auto direction = to - from;
		auto position = this->get_cell(from);

		vec3 next{};
		vec3 distance{};
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto side = this->bounds_.min[axis] + static_cast<float>(position[axis] + (direction[axis] > 0.0f ? 1 : 0)) * 64.0f;
			next[axis] = direction[axis] != 0.0f ? (side - from[axis]) / direction[axis] : std::numeric_limits<float>::max();
			distance[axis] = direction[axis] != 0.0f ? 64.0f / std::abs(direction[axis]) : 0.0f;
		}

		while (true)
		{
			if (this->is_blocked(position, from, direction))
			{
				return false;
			}

			const auto axis = std::ranges::min_element(next) - next.begin();
			position[axis] += direction[axis] > 0.0f ? 1 : -1;
			if (next[axis] > 1.0f || position[axis] < 0 || position[axis] >= this->size_[axis])
			{
				return true;
			}

			next[axis] += distance[axis];
		}
	}
}
