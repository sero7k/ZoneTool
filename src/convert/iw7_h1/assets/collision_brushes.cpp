#include <std_include.hpp>

#include "../include.hpp"
#include "collision_brushes.hpp"

namespace zonetool::iw7::converter::h1::clipmap
{
	namespace
	{
		namespace target = zonetool::h1;

		using precise_points = std::vector<std::array<double, 3>>;
		using hull_triangle = std::array<std::size_t, 3>;

		bool is_on_plane(const float distance)
		{
			return std::abs(distance) < 0.1f;
		}

		std::vector<vec3> merge_points(const std::vector<vec3>& points)
		{
			std::vector<vec3> merged;
			for (const auto& point : points)
			{
				const auto known = std::ranges::any_of(merged, [&](const vec3& other)
				{
					return is_on_plane(length(point - other));
				});
				if (!known)
				{
					merged.push_back(point);
				}
			}

			return merged;
		}

		double distance_to_triangle(const precise_points& points, const hull_triangle& triangle, const std::size_t point)
		{
			const auto normal = cross(points[triangle[1]] - points[triangle[0]], points[triangle[2]] - points[triangle[0]]);
			return dot(normal, points[point] - points[triangle[0]]) / length(normal);
		}

		std::vector<hull_triangle> make_tetrahedron(const precise_points& points)
		{
			const auto find_farthest = [&](const auto& distance)
			{
				return static_cast<std::size_t>(std::ranges::max_element(points, {}, distance) - points.begin());
			};

			const auto a = find_farthest([&](const auto& point) { return length(point - points[0]); });
			const auto b = find_farthest([&](const auto& point) { return length(point - points[a]); });
			const auto c = find_farthest([&](const auto& point) { return length(cross(point - points[a], points[b] - points[a])); });
			const auto normal = cross(points[b] - points[a], points[c] - points[a]);
			const auto d = find_farthest([&](const auto& point) { return std::abs(dot(normal, point - points[a])); });
			const auto distance = distance_to_triangle(points, {a, b, c}, d);
			if (!(std::abs(distance) > 0.01))
			{
				return {};
			}

			if (distance > 0.0)
			{
				return {{a, c, b}, {a, d, c}, {c, d, b}, {b, d, a}};
			}

			return {{a, b, c}, {a, d, b}, {b, d, c}, {c, d, a}};
		}

		void add_hull_point(std::vector<hull_triangle>& triangles, const precise_points& points, const std::size_t point)
		{
			const auto visible = std::ranges::partition(triangles, [&](const hull_triangle& triangle)
			{
				return !(distance_to_triangle(points, triangle, point) > 0.0000001);
			});

			std::set<std::pair<std::size_t, std::size_t>> edges;
			for (const auto& [a, b, c] : visible)
			{
				edges.insert({{a, b}, {b, c}, {c, a}});
			}

			triangles.erase(visible.begin(), visible.end());
			for (const auto& [a, b] : edges)
			{
				if (!edges.contains({b, a}))
				{
					triangles.push_back({a, b, point});
				}
			}
		}

		std::optional<hull_face> make_supporting_face(const std::vector<vec3>& points, const std::size_t a, const std::size_t b, const std::size_t c)
		{
			const auto normal = cross(points[b] - points[a], points[c] - points[a]);
			const auto area = length(normal);
			if (area < 0.01f)
			{
				return {};
			}

			hull_face face{scale_point(normal, 1.0f / area), area, {}};
			auto front = false;
			auto back = false;
			for (auto i = 0u; i < points.size(); i++)
			{
				const auto distance = dot(face.normal, points[i] - points[a]);
				if (is_on_plane(distance))
				{
					face.points.set(i);
					continue;
				}

				(distance > 0.0f ? front : back) = true;
				if (front && back)
				{
					return {};
				}
			}

			if (front)
			{
				face.normal = scale_point(face.normal, -1.0f);
			}

			return face;
		}

		std::vector<hull_face> find_faces(const std::vector<vec3>& points)
		{
			std::vector<hull_face> candidates;
			for (auto a = 0u; a < points.size(); a++)
			{
				for (auto b = a + 1; b < points.size(); b++)
				{
					for (auto c = b + 1; c < points.size(); c++)
					{
						if (const auto face = make_supporting_face(points, a, b, c))
						{
							candidates.push_back(*face);
						}
					}
				}
			}

			std::ranges::sort(candidates, std::greater{}, [](const hull_face& face)
			{
				return std::make_pair(face.points.count(), face.area);
			});

			std::vector<hull_face> faces;
			for (const auto& candidate : candidates)
			{
				const auto covered = std::ranges::any_of(faces, [&](const hull_face& face)
				{
					return (candidate.points & ~face.points).none();
				});
				if (!covered)
				{
					faces.push_back(candidate);
				}
			}

			return faces;
		}

		std::vector<std::size_t> find_corners(const std::vector<vec3>& points, const std::vector<hull_face>& faces, const hull_face& face)
		{
			std::vector<std::size_t> corners;
			vec3 sum{};
			for (auto i = 0u; i < points.size(); i++)
			{
				if (face.points[i] && std::ranges::count_if(faces, [&](const hull_face& other) { return other.points[i]; }) >= 3)
				{
					corners.push_back(i);
					sum = {sum[0] + points[i][0], sum[1] + points[i][1], sum[2] + points[i][2]};
				}
			}

			if (corners.size() < 3)
			{
				return {};
			}

			const auto center = scale_point(sum, 1.0f / static_cast<float>(corners.size()));
			const auto tangent = points[corners[0]] - center;
			const auto bitangent = cross(face.normal, tangent);
			std::ranges::sort(corners, std::greater{}, [&](const std::size_t corner)
			{
				const auto offset = points[corner] - center;
				return std::atan2(dot(offset, bitangent), dot(offset, tangent));
			});

			return corners;
		}

		std::optional<int> find_axial_side(const std::vector<vec3>& points, const std::vector<std::size_t>& corners, const vec3& normal, const box& bounds)
		{
			for (auto side = 0; side < 6; side++)
			{
				const auto axis = side >> 1;
				const auto plane = side & 1 ? bounds.max[axis] : bounds.min[axis];
				const auto facing = side & 1 ? normal[axis] : -normal[axis];
				if (facing > 0.7f && std::ranges::all_of(corners, [&](const std::size_t corner) { return is_on_plane(points[corner][axis] - plane); }))
				{
					return side;
				}
			}

			return {};
		}

		float distance_to_side(const collision_brush& brush, const std::uint8_t side, const vec3& point)
		{
			if (side >= 6)
			{
				const auto& plane = brush.sides[side - 6];
				return plane.dist - dot(plane.normal, point);
			}

			const auto axis = side >> 1;
			return side & 1 ? brush.bounds.max[axis] - point[axis] : point[axis] - brush.bounds.min[axis];
		}

		vec3 side_normal(const collision_brush& brush, const std::uint8_t side)
		{
			if (side >= 6)
			{
				return brush.sides[side - 6].normal;
			}

			vec3 normal{};
			normal[side >> 1] = side & 1 ? 1.0f : -1.0f;
			return normal;
		}

		bool sides_meet_at(const collision_brush& brush, const std::uint8_t a, const std::uint8_t b, const std::uint8_t c, const vec3& corner)
		{
			const auto normal_a = side_normal(brush, a);
			const auto normal_b = side_normal(brush, b);
			const auto normal_c = side_normal(brush, c);
			const auto bc = scale_point(cross(normal_b, normal_c), distance_to_side(brush, a, corner));
			const auto ca = scale_point(cross(normal_c, normal_a), distance_to_side(brush, b, corner));
			const auto ab = scale_point(cross(normal_a, normal_b), distance_to_side(brush, c, corner));
			const vec3 offset{bc[0] + ca[0] + ab[0], bc[1] + ca[1] + ab[1], bc[2] + ca[2] + ab[2]};
			return length(offset) < 0.5f * std::abs(dot(normal_a, cross(normal_b, normal_c)));
		}

		void add_bevel(collision_brush& brush, const std::vector<vec3>& points, const vec3& start, const vec3& end, vec3 normal)
		{
			const auto normal_length = length(normal);
			if (normal_length < 0.5f)
			{
				return;
			}

			normal = scale_point(normal, 1.0f / normal_length);
			if (std::ranges::any_of(normal, [](const float value) { return std::abs(value) > 0.999f; }))
			{
				return;
			}

			const auto dist = std::max(dot(normal, start), dot(normal, end));
			const auto cuts_hull = std::ranges::any_of(points, [&](const vec3& point)
			{
				return dot(normal, point) - dist > 0.1f;
			});
			const auto known = std::ranges::any_of(brush.sides, [&](const brush_side& side)
			{
				return dot(side.normal, normal) > 0.9999f && is_on_plane(side.dist - dist);
			});
			if (!cuts_hull && !known)
			{
				brush.sides.push_back({normal, dist, {}});
			}
		}

		void add_edge_bevels(collision_brush& brush, const std::vector<vec3>& points, const vec3& start, const vec3& end)
		{
			const auto edge_length = length(end - start);
			if (edge_length < 0.5f)
			{
				return;
			}

			const auto direction = scale_point(end - start, 1.0f / edge_length);
			if (std::ranges::any_of(direction, [](const float value) { return std::abs(value) > 0.999f; }))
			{
				return;
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				for (const auto sign : {-1.0f, 1.0f})
				{
					vec3 axial{};
					axial[axis] = sign;
					add_bevel(brush, points, start, end, cross(direction, axial));
				}
			}
		}

		unsigned int add_plane(std::vector<target::cplane_s>& planes, std::map<std::array<float, 4>, unsigned int>& lookup, const brush_side& side)
		{
			const auto& normal = side.normal;
			const std::array key{normal[0], normal[1], normal[2], side.dist};
			const auto [itr, inserted] = lookup.try_emplace(key, static_cast<unsigned int>(planes.size()));
			if (inserted)
			{
				const auto axial = std::ranges::find(normal, 1.0f) - normal.begin();
				planes.push_back({{normal[0], normal[1], normal[2]}, side.dist, static_cast<unsigned char>(axial)});
			}

			return itr->second;
		}
	}

	std::vector<std::array<vec3, 3>> triangulate_hull(const std::vector<vec3>& hull_points)
	{
		const auto merged = merge_points(hull_points);
		if (merged.size() < 4)
		{
			return {};
		}

		precise_points points;
		for (const auto& point : merged)
		{
			points.push_back({point[0], point[1], point[2]});
		}

		auto triangles = make_tetrahedron(points);
		for (auto i = 0u; i < points.size(); i++)
		{
			add_hull_point(triangles, points, i);
		}

		std::vector<std::array<vec3, 3>> result;
		for (const auto& [a, b, c] : triangles)
		{
			result.push_back({merged[a], merged[b], merged[c]});
		}

		return result;
	}

	std::optional<collision_brush> make_brush(const std::vector<vec3>& hull_points)
	{
		const auto points = merge_points(hull_points);
		if (points.size() < 4 || points.size() > 256)
		{
			return {};
		}

		collision_brush brush;
		for (const auto& point : points)
		{
			brush.bounds.include(point);
		}

		if (std::ranges::min(brush.bounds.max - brush.bounds.min) < 0.25f)
		{
			return {};
		}

		const auto faces = find_faces(points);
		std::bitset<6> axial_sides;
		std::vector<hull_polygon> polygons;
		std::map<std::pair<std::size_t, std::size_t>, std::uint8_t> edges;
		for (const auto& face : faces)
		{
			const auto corners = find_corners(points, faces, face);
			const auto axial_side = find_axial_side(points, corners, face.normal, brush.bounds);
			const auto side = axial_side.value_or(static_cast<int>(6 + brush.sides.size()));
			if (corners.empty() || side > 0xFF || (axial_side && axial_sides[side]))
			{
				return {};
			}

			if (axial_side)
			{
				axial_sides.set(side);
			}
			else
			{
				auto dist = dot(face.normal, points[corners[0]]);
				for (const auto corner : corners)
				{
					dist = std::max(dist, dot(face.normal, points[corner]));
				}

				brush.sides.push_back({face.normal, dist, {}});
			}

			for (auto i = 0u; i < corners.size(); i++)
			{
				const auto edge = std::make_pair(corners[i], corners[(i + 1) % corners.size()]);
				if (!edges.try_emplace(edge, static_cast<std::uint8_t>(side)).second)
				{
					return {};
				}
			}

			polygons.push_back({static_cast<std::uint8_t>(side), corners});
		}

		if (polygons.size() < 4 || edges.size() > 0xFF)
		{
			return {};
		}

		for (const auto& [side, corners] : polygons)
		{
			auto& neighbours = side < 6 ? brush.axial_neighbours[side] : brush.sides[side - 6].neighbours;
			for (auto i = 0u; i < corners.size(); i++)
			{
				const auto neighbour = edges.find(std::make_pair(corners[(i + 1) % corners.size()], corners[i]));
				if (neighbour == edges.end())
				{
					return {};
				}

				neighbours.push_back(neighbour->second);
			}

			for (auto i = 0u; i < corners.size(); i++)
			{
				const auto previous = neighbours[(i + corners.size() - 1) % corners.size()];
				if (!sides_meet_at(brush, side, previous, neighbours[i], points[corners[i]]))
				{
					return {};
				}
			}
		}

		for (const auto& [edge, side] : edges)
		{
			if (edge.first < edge.second)
			{
				add_edge_bevels(brush, points, points[edge.first], points[edge.second]);
			}
		}

		return brush;
	}

	collision_brush make_box_brush(const box& bounds)
	{
		collision_brush brush;
		brush.bounds = bounds;
		brush.axial_neighbours =
		{{
			{2, 4, 3, 5},
			{2, 5, 3, 4},
			{0, 5, 1, 4},
			{0, 4, 1, 5},
			{0, 2, 1, 3},
			{0, 3, 1, 2},
		}};
		return brush;
	}

	brush_tree brush_writer::add(const std::vector<collision_brush>& brushes)
	{
		brush_tree tree;
		if (brushes.empty())
		{
			return tree;
		}

		const auto first = this->brushes_.size();
		if (first + brushes.size() > 0xFFFF)
		{
			throw std::runtime_error("clipmap: too many collision brushes for the H1 brush index");
		}

		std::vector<std::uint16_t> items;
		for (const auto& brush : brushes)
		{
			items.push_back(static_cast<std::uint16_t>(first + items.size()));
			tree.contents |= brush.contents;
			tree.bounds.include(brush.bounds);
		}

		this->brushes_.insert(this->brushes_.end(), brushes.begin(), brushes.end());
		tree.root = static_cast<int>(this->add_node(items));
		return tree;
	}

	std::optional<brush_split> brush_writer::find_split(const std::vector<std::uint16_t>& items) const
	{
		if (items.size() <= 4)
		{
			return {};
		}

		std::optional<brush_split> best;
		const auto count = static_cast<std::ptrdiff_t>(items.size());
		for (auto axis = 0; axis < 3; axis++)
		{
			std::vector<float> mins;
			std::vector<float> maxs;
			for (const auto item : items)
			{
				mins.push_back(this->brushes_[item].bounds.min[axis]);
				maxs.push_back(this->brushes_[item].bounds.max[axis]);
			}

			std::ranges::sort(mins);
			std::ranges::sort(maxs);
			for (const auto below_end : maxs)
			{
				const auto below = std::ranges::upper_bound(maxs, below_end) - maxs.begin();
				const auto above_begin = std::ranges::lower_bound(mins, below_end);
				const auto above = mins.end() - above_begin;
				const auto straddling = count - below - above;
				if (!above || straddling < 0)
				{
					continue;
				}

				const auto cost = std::max(below, above) + straddling;
				if (!best || cost < best->cost)
				{
					best = brush_split{axis, below_end, *above_begin, cost};
				}
			}
		}

		return best;
	}

	std::size_t brush_writer::add_node(const std::vector<std::uint16_t>& items)
	{
		const auto index = this->nodes_.size();
		this->nodes_.emplace_back();
		this->leaf_lists_.emplace_back();
		for (const auto item : items)
		{
			this->nodes_[index].contents |= this->brushes_[item].contents;
		}

		const auto split = this->find_split(items);
		if (!split)
		{
			this->nodes_[index].leafBrushCount = static_cast<short>(items.size());
			this->leaf_lists_[index] = items;
			return index;
		}

		std::vector<std::uint16_t> above;
		std::vector<std::uint16_t> below;
		std::vector<std::uint16_t> straddling;
		for (const auto item : items)
		{
			const auto& bounds = this->brushes_[item].bounds;
			const auto is_below = bounds.max[split->axis] <= split->below_end;
			const auto is_above = bounds.min[split->axis] >= split->above_begin;
			(is_below ? below : is_above ? above : straddling).push_back(item);
		}

		if (!straddling.empty())
		{
			this->nodes_[index].leafBrushCount = -1;
			this->add_node(straddling); // follows its parent
		}

		const std::array children{this->add_node(above) - index, this->add_node(below) - index};
		if (children[1] > 0xFFFF)
		{
			throw std::runtime_error("clipmap: the brush tree exceeds the H1 child offset range");
		}

		auto& node = this->nodes_[index];
		node.axis = static_cast<unsigned char>(split->axis);
		node.data.children.dist = (split->above_begin + split->below_end) * 0.5f;
		node.data.children.range = (split->above_begin - split->below_end) * 0.5f;
		node.data.children.childOffset[0] = static_cast<unsigned short>(children[0]);
		node.data.children.childOffset[1] = static_cast<unsigned short>(children[1]);
		return index;
	}

	void brush_writer::write(target::ClipInfo& info, utils::memory::allocator& allocator) const
	{
		std::vector<target::cplane_s> planes{{{0.0f, 0.0f, 1.0f}, 0.0f, 2}}; // bsp node plane
		std::map<std::array<float, 4>, unsigned int> plane_lookup;

		auto& data = info.bCollisionData;
		if (!this->brushes_.empty())
		{
			for (const auto& brush : this->brushes_)
			{
				data.numBrushSides += static_cast<unsigned int>(brush.sides.size());
				for (const auto& neighbours : brush.axial_neighbours)
				{
					data.numBrushEdges += static_cast<unsigned int>(neighbours.size());
				}

				for (const auto& side : brush.sides)
				{
					data.numBrushEdges += static_cast<unsigned int>(side.neighbours.size());
				}
			}

			data.numBrushes = static_cast<unsigned int>(this->brushes_.size());
			data.brushes = allocator.allocate_array<target::cbrush_t>(data.numBrushes);
			data.brushBounds = allocator.allocate_array<target::Bounds>(data.numBrushes);
			data.brushContents = allocator.allocate_array<int>(data.numBrushes);
			data.brushEdges = allocator.allocate_array<target::cbrushedge_t>(data.numBrushEdges);
			data.brushSides = data.numBrushSides ? allocator.allocate_array<target::cbrushside_t>(data.numBrushSides) : nullptr;
		}

		auto* side = data.brushSides;
		auto* edge = data.brushEdges;
		for (auto i = 0u; i < this->brushes_.size(); i++)
		{
			const auto& source = this->brushes_[i];
			auto& brush = data.brushes[i];
			brush.numsides = static_cast<unsigned short>(source.sides.size());
			brush.glassPieceIndex = source.glass_piece;
			brush.sides = source.sides.empty() ? nullptr : side;
			brush.baseAdjacentSide = edge;
			for (auto axial = 0; axial < 6; axial++)
			{
				const auto& neighbours = source.axial_neighbours[axial];
				brush.axialMaterialNum[axial & 1][axial >> 1] = static_cast<short>(source.material);
				brush.firstAdjacentSideOffsets[axial & 1][axial >> 1] = static_cast<unsigned char>(edge - brush.baseAdjacentSide);
				brush.edgeCount[axial & 1][axial >> 1] = static_cast<unsigned char>(neighbours.size());
				edge = std::ranges::copy(neighbours, edge).out;
			}

			for (const auto& source_side : source.sides)
			{
				side->planeIndex = add_plane(planes, plane_lookup, source_side);
				side->materialNum = source.material;
				side->firstAdjacentSideOffset = static_cast<unsigned char>(edge - brush.baseAdjacentSide);
				side->edgeCount = static_cast<unsigned char>(source_side.neighbours.size());
				edge = std::ranges::copy(source_side.neighbours, edge).out;
				side++;
			}

			set_bounds(data.brushBounds[i], source.bounds);
			data.brushContents[i] = source.contents;
		}

		info.planeCount = static_cast<int>(planes.size());
		info.planes = copy_vector(planes, allocator);

		auto& tree = info.bCollisionTree;
		tree.leafbrushNodesCount = static_cast<unsigned int>(this->nodes_.size());
		tree.leafbrushNodes = copy_vector(this->nodes_, allocator);
		std::vector<target::LeafBrush> leaf_brushes;
		for (auto i = 0u; i < this->nodes_.size(); i++)
		{
			const auto& list = this->leaf_lists_[i];
			if (!list.empty())
			{
				tree.leafbrushNodes[i].data.leaf.brushes = copy_vector(list, allocator); // the dump cuts a leafbrushes alias
				leaf_brushes.insert(leaf_brushes.end(), list.begin(), list.end());
			}
		}

		if (!leaf_brushes.empty())
		{
			tree.numLeafBrushes = static_cast<unsigned int>(leaf_brushes.size());
			tree.leafbrushes = copy_vector(leaf_brushes, allocator);
		}
	}
}
