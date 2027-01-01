#include <std_include.hpp>
#include "clip_source.hpp"

namespace zonetool::h1::converter::t7::clip_source
{
	namespace
	{
		using geometry::box;
		using geometry::triangle;
		using geometry::vec3;

		constexpr auto corner_tolerance = 0.05;
		constexpr auto cell_size = 128.0f;
		constexpr auto max_size = 32768.0f; // the vista and the sky hold no player

		std::vector<bool> find_model_brushes(const clipMap_t* clip_map) // these move with their entity
		{
			const auto& tree = clip_map->info.bCollisionTree;
			std::vector<bool> found(clip_map->info.bCollisionData.numBrushes);
			for (auto model = 1u; model < clip_map->numSubModels; model++)
			{
				std::vector<std::uint32_t> stack{static_cast<std::uint32_t>(clip_map->cmodels[model].leaf.leafBrushNode)};
				while (!stack.empty())
				{
					const auto index = stack.back();
					stack.pop_back();
					if (!index || index >= tree.leafbrushNodesCount)
					{
						continue;
					}

					const auto& node = tree.leafbrushNodes[index];
					if (node.leafBrushCount > 0)
					{
						for (const auto brush : std::span(node.data.leaf.brushes, node.leafBrushCount))
						{
							found[brush] = true;
						}

						continue;
					}

					if (node.leafBrushCount < 0)
					{
						stack.push_back(index + 1);
					}

					stack.push_back(index + node.data.children.childOffset[0]);
					stack.push_back(index + node.data.children.childOffset[1]);
				}
			}

			return found;
		}

		std::set<int> find_model_partitions(const clipMap_t* clip_map)
		{
			const auto& tree = clip_map->info.pCollisionTree;
			std::set<int> found;
			for (auto model = 1u; model < clip_map->numSubModels; model++)
			{
				const auto& leaf = clip_map->cmodels[model].leaf;
				std::vector<int> stack(leaf.collAabbCount);
				std::iota(stack.begin(), stack.end(), static_cast<int>(leaf.firstCollAabbIndex));
				while (!stack.empty())
				{
					const auto& node = tree.aabbTrees[stack.back()];
					stack.pop_back();
					if (!node.childCount)
					{
						found.insert(node.u.partitionIndex);
						continue;
					}

					for (auto i = 0; i < node.childCount; i++)
					{
						stack.push_back(node.u.firstChildIndex + i);
					}
				}
			}

			return found;
		}

		std::optional<float> trace_solid(const std::vector<plane>& planes, const vec3& start, const vec3& end)
		{
			auto enter = 0.0f;
			auto leave = 1.0f;
			for (const auto& side : planes)
			{
				const auto from = geometry::dot(side.normal, start) - side.distance;
				const auto to = geometry::dot(side.normal, end) - side.distance;
				if (from > 0.0f && to > 0.0f)
				{
					return {};
				}

				if (from > 0.0f)
				{
					enter = std::max(enter, from / (from - to));
				}
				else if (to > 0.0f)
				{
					leave = std::min(leave, from / (from - to));
				}
			}

			return enter <= leave ? std::optional(enter) : std::nullopt;
		}

		std::optional<float> trace_triangle(const triangle& corners, const vec3& start, const vec3& end)
		{
			const auto way = geometry::subtract(end, start);
			const auto first = geometry::subtract(corners[1], corners[0]);
			const auto second = geometry::subtract(corners[2], corners[0]);
			const auto p = geometry::cross(way, second);
			const auto determinant = geometry::dot(first, p);
			if (std::abs(determinant) < 1e-6f)
			{
				return {};
			}

			const auto offset = geometry::subtract(start, corners[0]);
			const auto u = geometry::dot(offset, p) / determinant;
			const auto q = geometry::cross(offset, first);
			const auto v = geometry::dot(way, q) / determinant;
			const auto fraction = geometry::dot(second, q) / determinant;
			return u >= 0.0f && v >= 0.0f && u + v <= 1.0f && fraction >= 0.0f && fraction <= 1.0f ? std::optional(fraction) : std::nullopt;
		}

		box clamp_box(box bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				bounds.min[axis] = std::clamp(bounds.min[axis], -max_size, max_size);
				bounds.max[axis] = std::clamp(bounds.max[axis], -max_size, max_size);
			}

			return bounds;
		}

		template <typename F>
		void for_each_cell(const box& bounds, F&& callback)
		{
			const auto get_cell = [](const float value) { return static_cast<int>(std::floor(value / cell_size)); };
			for (auto x = get_cell(bounds.min[0]); x <= get_cell(bounds.max[0]); x++)
			{
				for (auto y = get_cell(bounds.min[1]); y <= get_cell(bounds.max[1]); y++)
				{
					callback(std::pair(x, y));
				}
			}
		}
	}

	std::vector<plane> read_brush_planes(const ClipInfo& info, const std::uint32_t brush)
	{
		const auto bounds = geometry::to_box(info.bCollisionData.brushBounds[brush]);
		std::vector<plane> planes;
		for (auto axis = 0; axis < 3; axis++)
		{
			vec3 normal{};
			normal[axis] = -1.0f;
			planes.push_back({normal, -bounds.min[axis]});
		}

		for (auto axis = 0; axis < 3; axis++)
		{
			vec3 normal{};
			normal[axis] = 1.0f;
			planes.push_back({normal, bounds.max[axis]});
		}

		const auto& source = info.bCollisionData.brushes[brush];
		for (const auto& side : std::span(source.sides, source.numsides))
		{
			const auto& side_plane = info.planes[side.planeIndex];
			planes.push_back({geometry::to_vec3(side_plane.normal), side_plane.dist});
		}

		return planes;
	}

	std::vector<vec3> find_corners(const std::vector<plane>& planes)
	{
		using dvec3 = std::array<double, 3>;
		const auto to_double = [](const vec3& v) { return dvec3{v[0], v[1], v[2]}; };
		const auto cross = [](const dvec3& a, const dvec3& b) { return dvec3{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; };
		const auto dot = [](const dvec3& a, const dvec3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };

		std::vector<dvec3> corners;
		for (auto i = 0u; i < planes.size(); i++)
		{
			for (auto j = i + 1; j < planes.size(); j++)
			{
				const auto a = to_double(planes[i].normal);
				const auto b = to_double(planes[j].normal);
				const auto ab = cross(a, b);
				for (auto k = j + 1; k < planes.size(); k++)
				{
					const auto c = to_double(planes[k].normal);
					const auto determinant = dot(ab, c);
					if (std::abs(determinant) < 1e-5)
					{
						continue;
					}

					const auto bc = cross(b, c);
					const auto ca = cross(c, a);
					dvec3 corner{};
					for (auto axis = 0; axis < 3; axis++)
					{
						corner[axis] = (bc[axis] * planes[i].distance + ca[axis] * planes[j].distance + ab[axis] * planes[k].distance) / determinant;
					}

					const auto is_inside = std::ranges::all_of(planes, [&](const plane& side) { return dot(to_double(side.normal), corner) <= side.distance + corner_tolerance; });
					const auto is_known = std::ranges::any_of(corners, [&](const dvec3& other)
					{
						return std::abs(other[0] - corner[0]) < corner_tolerance && std::abs(other[1] - corner[1]) < corner_tolerance && std::abs(other[2] - corner[2]) < corner_tolerance;
					});
					if (is_inside && !is_known)
					{
						corners.push_back(corner);
					}
				}
			}
		}

		std::vector<vec3> result;
		std::ranges::transform(corners, std::back_inserter(result), [](const dvec3& v) { return vec3{static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])}; });
		return result;
	}

	triangle read_triangle(const PatchesCollisionData& patches, const CollisionPartition& partition, const std::uint32_t index)
	{
		const auto* indices = &patches.triIndices[(partition.firstTri + index) * 3];
		const auto first_vertex = static_cast<std::uint32_t>(partition.firstVertSegment) << 16;
		const auto get_corner = [&](const int corner) { return geometry::to_vec3(patches.verts[first_vertex + indices[corner]]); };
		return {get_corner(0), get_corner(1), get_corner(2)};
	}

	solid_query::solid_query(const clipMap_t* clip_map)
	{
		const auto& info = clip_map->info;
		const auto model_brushes = find_model_brushes(clip_map);
		for (auto i = 0u; i < info.bCollisionData.numBrushes; i++)
		{
			if (!model_brushes[i] && static_cast<std::uint32_t>(info.bCollisionData.brushContents[i]) & player_contents)
			{
				const auto index = static_cast<std::uint32_t>(this->solids_.size());
				this->solids_.push_back(read_brush_planes(info, i));
				for_each_cell(clamp_box(geometry::to_box(info.bCollisionData.brushBounds[i])), [&](const auto& key) { this->cells_[key].solids.push_back(index); });
			}
		}

		const auto model_partitions = find_model_partitions(clip_map);
		for (const auto& node : std::span(info.pCollisionTree.aabbTrees, info.pCollisionTree.aabbTreeCount))
		{
			if (node.childCount || model_partitions.contains(node.u.partitionIndex) || !(static_cast<std::uint32_t>(info.materials[node.materialIndex].contents) & player_contents))
			{
				continue;
			}

			const auto& partition = info.pCollisionData.partitions[node.u.partitionIndex];
			for (auto i = 0u; i < partition.triCount; i++)
			{
				const auto index = static_cast<std::uint32_t>(this->triangles_.size());
				const auto& corners = this->triangles_.emplace_back(read_triangle(info.pCollisionData, partition, i));
				box bounds;
				std::ranges::for_each(corners, [&](const vec3& corner) { bounds.include(corner); });
				for_each_cell(clamp_box(bounds), [&](const auto& key) { this->cells_[key].triangles.push_back(index); });
			}
		}
	}

	std::optional<float> solid_query::trace(const vec3& start, const vec3& end) const
	{
		box way;
		way.include(start);
		way.include(end);
		std::optional<float> nearest;
		const auto add = [&](const std::optional<float> fraction)
		{
			if (fraction && (!nearest || *fraction < *nearest))
			{
				nearest = fraction;
			}
		};

		for_each_cell(way, [&](const auto& key)
		{
			const auto cell = this->cells_.find(key);
			if (cell == this->cells_.end())
			{
				return;
			}

			std::ranges::for_each(cell->second.solids, [&](const std::uint32_t index) { add(trace_solid(this->solids_[index], start, end)); });
			std::ranges::for_each(cell->second.triangles, [&](const std::uint32_t index) { add(trace_triangle(this->triangles_[index], start, end)); });
		});

		return nearest;
	}
}
