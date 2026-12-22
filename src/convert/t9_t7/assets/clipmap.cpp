#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "terrain.hpp"

namespace zonetool::t9::converter::t7::clipmap
{
	namespace
	{
		namespace target = zonetool::t7;

		vec3 subtract(const vec3& a, const vec3& b)
		{
			return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		float length(const vec3& v)
		{
			return std::sqrt(dot(v, v));
		}

		vec3 to_vec3(const float* v)
		{
			return {v[0], v[1], v[2]};
		}

		std::uint16_t get_material(std::vector<clip_material>& materials, const clip_material& material)
		{
			if (const auto found = std::ranges::find(materials, material); found != materials.end())
			{
				return static_cast<std::uint16_t>(found - materials.begin());
			}

			materials.push_back(material);
			return static_cast<std::uint16_t>(materials.size() - 1);
		}

		clip_material get_surface_material(const ClipMapTable* table, const std::uint32_t surface)
		{
			if (!table || !table->values1 || surface >= table->valueCount)
			{
				return {0, target::CONTENTS_SOLID};
			}

			const auto value = table->values1[surface];
			return {static_cast<std::uint32_t>(value), static_cast<std::uint32_t>(value >> 32)};
		}

		void add_mesh_triangles(const ClipMapMesh& mesh, const ClipMapTable* table, std::vector<collision_triangle>& triangles,
			std::vector<clip_material>& materials)
		{
			for (auto i = 0u; mesh.meshLeaves && mesh.meshIndices && mesh.meshVertices && i < mesh.meshLeafCount; i++)
			{
				const auto& leaf = mesh.meshLeaves[i];
				const auto first = static_cast<std::uint32_t>(leaf.firstTriangleHigh) << 9 | leaf.firstTriangleLow;
				const auto surface = get_surface_material(table, leaf.surface);
				if (!surface.contents)
				{
					continue;
				}

				const auto material = get_material(materials, surface);
				for (auto triangle = first; triangle < first + leaf.triangleCount && 3 * (triangle + 1) <= mesh.meshIndexCount; triangle++)
				{
					collision_triangle corners{};
					corners.material = material;
					auto valid = true;
					for (auto corner = 0; corner < 3 && valid; corner++)
					{
						const auto vertex = static_cast<std::uint32_t>(leaf.firstVertex) + mesh.meshIndices[3 * triangle + corner];
						valid = vertex < mesh.meshVertexCount;
						if (valid)
						{
							corners.verts[corner] = to_vec3(mesh.meshVertices[vertex]);
						}
					}

					if (valid)
					{
						triangles.push_back(corners);
					}
				}
			}
		}

		dvec3 to_dvec3(const vec3& v)
		{
			return {v[0], v[1], v[2]};
		}

		dvec3 subtract(const dvec3& a, const dvec3& b)
		{
			return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
		}

		dvec3 cross(const dvec3& a, const dvec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		double dot(const dvec3& a, const dvec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		std::vector<hull_plane> find_hull_planes(const std::vector<vec3>& points, const double epsilon)
		{
			std::vector<hull_plane> planes;
			for (auto i = 0u; i < points.size(); i++)
			{
				const auto a = to_dvec3(points[i]);
				for (auto j = i + 1; j < points.size(); j++)
				{
					for (auto k = j + 1; k < points.size(); k++)
					{
						const auto normal = cross(subtract(to_dvec3(points[j]), a), subtract(to_dvec3(points[k]), a));
						const auto length = std::sqrt(dot(normal, normal));
						if (length < epsilon * epsilon)
						{
							continue;
						}

						hull_plane plane{{normal[0] / length, normal[1] / length, normal[2] / length}, 0.0};
						plane.distance = dot(plane.normal, a);

						auto above = false;
						auto below = false;
						for (const auto& point : points)
						{
							const auto side = dot(plane.normal, to_dvec3(point)) - plane.distance;
							above |= side > epsilon;
							below |= side < -epsilon;
						}

						if (above && below)
						{
							continue;
						}

						if (above)
						{
							plane.normal = {-plane.normal[0], -plane.normal[1], -plane.normal[2]};
							plane.distance = -plane.distance;
						}

						const auto known = std::ranges::any_of(planes, [&](const hull_plane& other)
						{
							return dot(other.normal, plane.normal) > 1.0 - 1e-6 && std::abs(other.distance - plane.distance) < epsilon;
						});

						if (!known)
						{
							planes.push_back(plane);
						}
					}
				}
			}

			return planes;
		}

		void add_brush_face(const std::vector<vec3>& points, const vec3& normal, const float distance, const std::uint16_t material,
			std::vector<collision_triangle>& triangles)
		{
			std::vector<vec3> face;
			for (const auto& point : points)
			{
				if (std::abs(dot(normal, point) - distance) > 0.1f)
				{
					continue;
				}

				if (std::ranges::none_of(face, [&](const vec3& other) { return length(subtract(other, point)) < 0.01f; }))
				{
					face.push_back(point);
				}
			}

			if (face.size() < 3)
			{
				return;
			}

			vec3 center{};
			for (const auto& point : face)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					center[axis] += point[axis] / static_cast<float>(face.size());
				}
			}

			const auto reference = std::abs(normal[2]) < 0.9f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f};
			auto u = cross(reference, normal);
			const auto u_length = length(u);
			u = {u[0] / u_length, u[1] / u_length, u[2] / u_length};
			const auto w = cross(normal, u);
			std::ranges::sort(face, {}, [&](const vec3& point)
			{
				const auto offset = subtract(point, center);
				return std::atan2(dot(offset, w), dot(offset, u));
			});

			for (auto i = 1u; i + 1 < face.size(); i++)
			{
				collision_triangle triangle{{face[0], face[i], face[i + 1]}, material};
				if (dot(cross(subtract(face[i], face[0]), subtract(face[i + 1], face[0])), normal) < 0.0f)
				{
					std::swap(triangle.verts[1], triangle.verts[2]);
				}

				triangles.push_back(triangle);
			}
		}

		void add_brush_triangles(const ClipMapMesh& mesh, std::vector<clip_material>& materials, std::vector<collision_triangle>& triangles,
			const std::string& map_name)
		{
			auto skipped = 0u;
			auto empty = 0u;
			const auto brushes = read_mesh_brushes(mesh, skipped, empty);
			for (const auto& brush : brushes)
			{
				const auto faces = make_brush_faces(brush, get_material(materials, {0, brush.contents}));
				triangles.insert(triangles.end(), faces.begin(), faces.end());
			}

			ZONETOOL_INFO("clipmap \"%s\": %zu brushes as triangles, %u with no contents left out", map_name.data(), brushes.size(), empty);
			if (skipped)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %u brushes have fewer than 4 corners or no closed hull and are not converted", map_name.data(), skipped);
			}
		}

		void add_terrain_triangles(const TerrainRegionList* regions, const std::uint16_t material, std::vector<collision_triangle>& triangles, const std::string& map_name)
		{
			const auto first = triangles.size();
			for (const auto& tile : terrain::build_tiles(regions, 1, map_name))
			{
				for (auto i = 0u; i + 2 < tile.indices.size(); i += 3)
				{
					triangles.push_back({{tile.positions[tile.indices[i]], tile.positions[tile.indices[i + 1]], tile.positions[tile.indices[i + 2]]}, material});
				}
			}

			ZONETOOL_INFO("clipmap \"%s\": %zu terrain triangles", map_name.data(), triangles.size() - first);
		}

		box triangle_bounds(const collision_triangle& triangle)
		{
			box bounds;
			for (const auto& vert : triangle.verts)
			{
				bounds.include(vert);
			}

			return bounds;
		}

		void set_node_bounds(target::CollisionAabbTree& node, const box& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				node.origin[axis] = (bounds.min[axis] + bounds.max[axis]) * 0.5f;
				node.halfSize[axis] = (bounds.max[axis] - bounds.min[axis]) * 0.5f + 0.01f;
			}
		}

		std::uint32_t add_vertex(collision_output& output, const vec3& vert)
		{
			if (const auto itr = output.vert_lookup.find(vert); itr != output.vert_lookup.end())
			{
				return itr->second;
			}

			const auto index = static_cast<std::uint32_t>(output.verts.size());
			output.verts.push_back(vert);
			output.vert_lookup[vert] = index;
			return index;
		}

		int add_partition(collision_output& output, const std::vector<collision_triangle>& triangles, const std::span<const std::uint32_t> items)
		{
			target::CollisionPartition partition{};
			partition.triCount = static_cast<target::byte>(items.size());
			partition.firstTri = static_cast<int>(output.tri_verts.size());
			partition.fuind = static_cast<int>(output.unique_indices.size());

			std::set<std::uint32_t> unique;
			for (const auto item : items)
			{
				const auto& source = triangles[item].verts;
				const std::array<vec3, 3> verts{source[0], source[2], source[1]};
				for (const auto& vert : verts)
				{
					const auto index = add_vertex(output, vert);
					output.tri_indices.push_back(index);
					unique.insert(index);
				}

				output.tri_verts.push_back(verts);
			}

			output.unique_indices.insert(output.unique_indices.end(), unique.begin(), unique.end());
			partition.nuinds = static_cast<int>(unique.size());
			output.partitions.push_back(partition);
			return static_cast<int>(output.partitions.size() - 1);
		}

		void build_node(collision_output& output, const std::size_t slot, const std::vector<collision_triangle>& triangles,
			const std::vector<box>& bounds, std::span<std::uint32_t> items, const std::uint16_t material)
		{
			box node_bounds;
			box centers;
			for (const auto item : items)
			{
				node_bounds.include(bounds[item]);
				centers.include(vec3{(bounds[item].min[0] + bounds[item].max[0]) * 0.5f, (bounds[item].min[1] + bounds[item].max[1]) * 0.5f,
					(bounds[item].min[2] + bounds[item].max[2]) * 0.5f});
			}

			set_node_bounds(output.aabb_trees[slot], node_bounds);
			output.aabb_trees[slot].materialIndex = material;
			if (items.size() <= 16)
			{
				output.aabb_trees[slot].childCount = 0;
				output.aabb_trees[slot].u.partitionIndex = add_partition(output, triangles, items);
				return;
			}

			auto axis = 0;
			for (auto a = 1; a < 3; a++)
			{
				if (centers.max[a] - centers.min[a] > centers.max[axis] - centers.min[axis])
				{
					axis = a;
				}
			}

			const auto middle = items.begin() + static_cast<std::ptrdiff_t>(items.size() / 2);
			std::ranges::nth_element(items, middle, [&](const std::uint32_t a, const std::uint32_t b)
			{
				return bounds[a].min[axis] + bounds[a].max[axis] < bounds[b].min[axis] + bounds[b].max[axis];
			});

			const auto first_child = output.aabb_trees.size();
			output.aabb_trees.resize(first_child + 2);
			output.aabb_trees[slot].childCount = 2;
			output.aabb_trees[slot].u.firstChildIndex = static_cast<int>(first_child);
			const auto half = items.size() / 2;
			build_node(output, first_child, triangles, bounds, items.subspan(0, half), material);
			build_node(output, first_child + 1, triangles, bounds, items.subspan(half), material);
		}

		box add_collision(collision_output& output, const std::vector<collision_triangle>& triangles, const std::vector<clip_material>& materials,
			target::cLeaf_t& leaf)
		{
			std::map<std::uint16_t, std::vector<std::uint32_t>> by_material;
			std::vector<box> bounds(triangles.size());
			box world_bounds;
			for (auto i = 0u; i < triangles.size(); i++)
			{
				bounds[i] = triangle_bounds(triangles[i]);
				world_bounds.include(bounds[i]);
				by_material[triangles[i].material].push_back(i);
			}

			leaf.firstCollAabbIndex = static_cast<target::uint>(output.aabb_trees.size());
			leaf.collAabbCount = static_cast<target::uint>(by_material.size());
			for (const auto& [material, items] : by_material)
			{
				leaf.terrainContents |= materials[material].contents;
			}

			output.aabb_trees.resize(output.aabb_trees.size() + by_material.size());
			auto slot = leaf.firstCollAabbIndex;
			for (auto& [material, items] : by_material)
			{
				build_node(output, slot++, triangles, bounds, items, material);
			}

			if (!world_bounds.empty())
			{
				std::ranges::copy(world_bounds.min, leaf.mins);
				std::ranges::copy(world_bounds.max, leaf.maxs);
			}

			return world_bounds;
		}

		target::byte* make_walkable_edges(const collision_output& output, utils::memory::allocator& allocator)
		{
			const auto tri_count = output.tri_verts.size();
			const auto size = ((tri_count * 3 + 31) >> 3) & ~std::size_t{3};
			auto* bits = allocator.allocate_array<target::byte>(size);
			for (auto t = 0u; t < tri_count; t++)
			{
				const auto& verts = output.tri_verts[t];
				const auto normal = cross(subtract(verts[0], verts[2]), subtract(verts[0], verts[1]));
				const auto normal_length = length(normal);
				if (normal_length <= 0.0f || normal[2] < 0.7f * normal_length)
				{
					continue;
				}

				for (auto e = 0u; e < 3; e++)
				{
					const auto bit = t * 3 + e;
					bits[bit >> 3] |= static_cast<target::byte>(1 << (bit & 7));
				}
			}

			return bits;
		}

		template <typename T>
		T* copy_vector(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			if (values.empty())
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		void fill_materials(target::ClipInfo& info, const std::vector<clip_material>& materials, utils::memory::allocator& allocator)
		{
			info.numMaterials = static_cast<unsigned int>(materials.size());
			info.materials = allocator.allocate_array<target::ClipMaterial>(materials.size());
			for (auto i = 0u; i < materials.size(); i++)
			{
				info.materials[i].name = allocator.duplicate_string(std::format("t9_clip_{}", i));
				info.materials[i].surfaceFlags = static_cast<int>(materials[i].surface_flags);
				info.materials[i].contentFlags = static_cast<target::contents_t>(materials[i].contents);
			}
		}
	}

	namespace
	{
		struct submodel_brush
		{
			target::cbrush_t brush;
			std::uint32_t first_side;
			std::uint32_t first_vert;
		};

		struct submodel_collision
		{
			std::vector<target::cplane_t> planes;
			std::vector<target::cbrushside_t> sides;
			std::vector<std::uint32_t> side_planes;
			std::vector<vec3> verts;
			std::vector<submodel_brush> brushes;
			std::vector<target::cLeafBrushNode_t> nodes;
			std::vector<std::vector<std::uint16_t>> node_brushes;
			std::vector<target::cmodel_t> models;
		};

		int get_surface_flags(const std::uint32_t contents)
		{
			return contents & target::CONTENTS_GLASS ? 0x900000 : 0; // TODO: T9 brush surface types, 0x900000 on every stock glass brush side
		}

		target::cplane_t make_plane(const hull_plane& source)
		{
			target::cplane_t plane{};
			for (auto axis = 0; axis < 3; axis++)
			{
				plane.normal[axis] = static_cast<float>(source.normal[axis]);
				plane.signbits |= static_cast<target::byte>(plane.normal[axis] < 0.0f ? 1 << axis : 0);
			}

			plane.dist = static_cast<float>(source.distance);
			plane.type = 3;
			return plane;
		}

		bool is_axial(const hull_plane& plane)
		{
			return std::ranges::any_of(plane.normal, [](const double value) { return std::abs(value) > 1.0 - 1e-6; });
		}

		std::optional<mesh_brush> read_mesh_hull(const ClipMapMesh& mesh, const ClipMapTable* table)
		{
			std::uint32_t contents = 0;
			for (auto i = 0u; mesh.meshLeaves && i < mesh.meshLeafCount; i++)
			{
				contents |= get_surface_material(table, mesh.meshLeaves[i].surface).contents;
			}

			if (!contents || !mesh.meshVertices)
			{
				return {};
			}

			std::set<vec3> unique_points;
			for (auto i = 0u; i < mesh.meshVertexCount; i++)
			{
				unique_points.insert(to_vec3(mesh.meshVertices[i]));
			}

			if (unique_points.size() < 4 || unique_points.size() > 128)
			{
				return {};
			}

			mesh_brush brush{contents, std::vector<vec3>(unique_points.begin(), unique_points.end())};
			for (const auto& point : brush.points)
			{
				brush.bounds.include(point);
			}

			const auto& bounds = brush.bounds;
			const auto extent = std::max({bounds.max[0] - bounds.min[0], bounds.max[1] - bounds.min[1], bounds.max[2] - bounds.min[2]});
			brush.planes = find_hull_planes(brush.points, 0.02 + extent * 1e-5);
			if (brush.planes.size() < 4)
			{
				return {};
			}

			return brush;
		}

		void add_submodel(submodel_collision& output, const ClipMapMesh& mesh, const ClipMapTable* table, unsigned int& skipped, unsigned int& empty,
			unsigned int& hulls)
		{
			auto source_brushes = read_mesh_brushes(mesh, skipped, empty);
			if (source_brushes.empty())
			{
				if (auto hull = read_mesh_hull(mesh, table))
				{
					source_brushes.emplace_back(std::move(*hull)); // TODO: T9 triangle mesh as its convex hull
					hulls++;
				}
			}

			auto& model = output.models.emplace_back();
			box bounds;
			std::uint32_t contents = 0;
			auto& node_brushes = output.node_brushes.emplace_back();
			for (const auto& source : source_brushes)
			{
				auto& record = output.brushes.emplace_back();
				record.first_side = static_cast<std::uint32_t>(output.sides.size());
				record.first_vert = static_cast<std::uint32_t>(output.verts.size());
				auto& brush = record.brush;
				std::ranges::copy(source.bounds.min, brush.mins);
				std::ranges::copy(source.bounds.max, brush.maxs);
				brush.contents = static_cast<target::contents_t>(source.contents);
				for (auto side = 0; side < 2; side++)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						brush.axial_cflags[side][axis] = static_cast<target::contents_t>(source.contents);
						brush.axial_sflags[side][axis] = get_surface_flags(source.contents);
					}
				}

				for (const auto& plane : source.planes)
				{
					if (is_axial(plane))
					{
						continue;
					}

					output.side_planes.push_back(static_cast<std::uint32_t>(output.planes.size()));
					output.planes.push_back(make_plane(plane));
					auto& side = output.sides.emplace_back();
					side.cflags = static_cast<target::contents_t>(source.contents);
					side.sflags = get_surface_flags(source.contents);
				}

				brush.numsides = static_cast<target::uint>(output.sides.size() - record.first_side);
				brush.numverts = static_cast<target::uint>(source.points.size());
				output.verts.insert(output.verts.end(), source.points.begin(), source.points.end());
				node_brushes.push_back(static_cast<std::uint16_t>(output.brushes.size() - 1));
				bounds.include(source.bounds);
				contents |= source.contents;
			}

			auto& node = output.nodes.emplace_back();
			node.leafBrushCount = static_cast<__int16>(node_brushes.size());
			node.contents = static_cast<target::contents_t>(contents);
			if (bounds.empty())
			{
				return;
			}

			float extent[3]{};
			for (auto axis = 0; axis < 3; axis++)
			{
				model.mins[axis] = bounds.min[axis] - 1.0f; // stock glass models: brush bounds +1, leaf bounds +0.125
				model.maxs[axis] = bounds.max[axis] + 1.0f;
				model.leaf.mins[axis] = bounds.min[axis] - 0.125f;
				model.leaf.maxs[axis] = bounds.max[axis] + 0.125f;
				extent[axis] = std::max(std::abs(model.mins[axis]), std::abs(model.maxs[axis]));
			}

			model.radius = std::sqrt(extent[0] * extent[0] + extent[1] * extent[1] + extent[2] * extent[2]);
			model.leaf.brushContents = static_cast<target::contents_t>(contents);
			model.leaf.leafBrushNode = static_cast<target::intptr_t_0>(output.nodes.size() - 1);
		}

		void fill_submodels(target::clipMap_t& converted, submodel_collision& output, const target::cmodel_t& world_model, utils::memory::allocator& allocator)
		{
			auto& info = converted.info;
			info.planeCount = static_cast<int>(output.planes.size());
			info.planes = copy_vector(output.planes, allocator);
			info.numBrushSides = static_cast<target::uint>(output.sides.size());
			info.brushsides = copy_vector(output.sides, allocator);
			for (auto i = 0u; i < output.sides.size(); i++)
			{
				info.brushsides[i].plane = &info.planes[output.side_planes[i]];
			}

			info.numBrushVerts = static_cast<target::uint>(output.verts.size());
			info.brushVerts = reinterpret_cast<target::vec3_t*>(copy_vector(output.verts, allocator));
			info.numBrushes = static_cast<std::uint16_t>(output.brushes.size());
			info.brushes = allocator.allocate_array<target::cbrush_t>(output.brushes.size());
			info.brushBounds = allocator.allocate_array<target::Bounds>(output.brushes.size()); // zero for every stock glass brush
			info.brushContents = allocator.allocate_array<target::contents_t>(output.brushes.size());
			for (auto i = 0u; i < output.brushes.size(); i++)
			{
				auto& brush = info.brushes[i];
				brush = output.brushes[i].brush;
				brush.sides = brush.numsides ? &info.brushsides[output.brushes[i].first_side] : nullptr;
				brush.verts = brush.numverts ? &info.brushVerts[output.brushes[i].first_vert] : nullptr;
			}

			std::vector<std::uint16_t> leaf_brushes;
			info.leafbrushNodesCount = static_cast<target::uint>(output.nodes.size());
			info.leafbrushNodes = copy_vector(output.nodes, allocator);
			for (auto i = 0u; i < output.nodes.size(); i++)
			{
				info.leafbrushNodes[i].data.leaf.brushes = copy_vector(output.node_brushes[i], allocator);
				leaf_brushes.insert(leaf_brushes.end(), output.node_brushes[i].begin(), output.node_brushes[i].end());
			}

			info.numLeafBrushes = static_cast<target::uint>(leaf_brushes.size());
			info.leafbrushes = copy_vector(leaf_brushes, allocator);

			converted.numSubModels = static_cast<target::uint>(output.models.size() + 1);
			converted.cmodels = allocator.allocate_array<target::cmodel_t>(converted.numSubModels);
			converted.cmodels[0] = world_model;
			for (auto i = 0u; i < output.models.size(); i++)
			{
				converted.cmodels[i + 1] = output.models[i];
				converted.cmodels[i + 1].leaf.firstCollAabbIndex = static_cast<target::uint>(converted.aabbTreeCount);
			}
		}
	}

	namespace
	{
		std::uint64_t ground_cell_key(const int x, const int y)
		{
			return static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32 | static_cast<std::uint32_t>(y);
		}
	}

	std::vector<mesh_brush> read_mesh_brushes(const ClipMapMesh& mesh, unsigned int& skipped, unsigned int& empty)
	{
		std::vector<mesh_brush> brushes;
		for (auto i = 0u; mesh.brushVertexRanges && mesh.brushVertices && i < mesh.brushCount; i++)
		{
			const auto contents = mesh.brushes ? mesh.brushes[i].flags & 0x3FFFFFF : target::CONTENTS_SOLID; // bits 26..31: plane count
			if (!contents)
			{
				empty++;
				continue;
			}

			const auto& range = mesh.brushVertexRanges[i];
			const auto first_vertex = static_cast<std::uint32_t>(range.firstVertex);
			if (range.vertexCount < 4 || first_vertex + range.vertexCount > mesh.brushVertexCount)
			{
				skipped++;
				continue;
			}

			mesh_brush brush{contents};
			for (auto vertex = first_vertex; vertex < first_vertex + range.vertexCount; vertex++)
			{
				brush.points.push_back(to_vec3(mesh.brushVertices[vertex]));
				brush.bounds.include(brush.points.back());
			}

			const auto& bounds = brush.bounds;
			const auto extent = std::max({bounds.max[0] - bounds.min[0], bounds.max[1] - bounds.min[1], bounds.max[2] - bounds.min[2]});
			brush.planes = find_hull_planes(brush.points, 0.02 + extent * 1e-5);
			if (brush.planes.size() < 4)
			{
				skipped++;
				continue;
			}

			brushes.emplace_back(std::move(brush));
		}

		return brushes;
	}

	source_collision read_source_collision(const ClipMap* asset)
	{
		source_collision collision;
		add_mesh_triangles(asset->meshes[0], asset->table, collision.triangles, collision.materials);
		return collision;
	}

	std::vector<collision_triangle> make_brush_faces(const mesh_brush& brush, const std::uint16_t material)
	{
		std::vector<collision_triangle> triangles;
		for (const auto& plane : brush.planes)
		{
			const vec3 normal{static_cast<float>(plane.normal[0]), static_cast<float>(plane.normal[1]), static_cast<float>(plane.normal[2])};
			add_brush_face(brush.points, normal, static_cast<float>(plane.distance), material, triangles);
		}

		return triangles;
	}

	ground_query::ground_query(std::vector<collision_triangle> triangles) : triangles_(std::move(triangles))
	{
		for (auto i = 0u; i < this->triangles_.size(); i++)
		{
			const auto bounds = triangle_bounds(this->triangles_[i]);
			for (auto x = static_cast<int>(std::floor(bounds.min[0] / 256.0f)); x <= static_cast<int>(std::floor(bounds.max[0] / 256.0f)); x++)
			{
				for (auto y = static_cast<int>(std::floor(bounds.min[1] / 256.0f)); y <= static_cast<int>(std::floor(bounds.max[1] / 256.0f)); y++)
				{
					this->cells_[ground_cell_key(x, y)].push_back(i);
				}
			}
		}
	}

	std::optional<float> ground_query::find_surface_above(const float x, const float y, const float z, const float reach) const
	{
		const auto cell = this->cells_.find(ground_cell_key(static_cast<int>(std::floor(x / 256.0f)), static_cast<int>(std::floor(y / 256.0f))));
		if (cell == this->cells_.end())
		{
			return {};
		}

		std::optional<float> result;
		for (const auto index : cell->second)
		{
			const auto& verts = this->triangles_[index].verts;
			const auto d = (verts[1][1] - verts[2][1]) * (verts[0][0] - verts[2][0]) + (verts[2][0] - verts[1][0]) * (verts[0][1] - verts[2][1]);
			if (std::abs(d) < 1e-6f)
			{
				continue;
			}

			const auto w0 = ((verts[1][1] - verts[2][1]) * (x - verts[2][0]) + (verts[2][0] - verts[1][0]) * (y - verts[2][1])) / d;
			const auto w1 = ((verts[2][1] - verts[0][1]) * (x - verts[2][0]) + (verts[0][0] - verts[2][0]) * (y - verts[2][1])) / d;
			const auto w2 = 1.0f - w0 - w1;
			if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
			{
				continue;
			}

			const auto height = w0 * verts[0][2] + w1 * verts[1][2] + w2 * verts[2][2];
			if (height > z && height < z + reach)
			{
				result = std::max(result.value_or(-FLT_MAX), height);
			}
		}

		return result;
	}

	std::optional<ground_query> dump(const ClipMap* asset, const std::vector<const ClipMapMesh*>& submodels, const std::string& map_name)
	{
		if (!asset || !asset->meshes || !asset->meshCount)
		{
			ZONETOOL_WARNING("clipmap \"%s\": the T9 clip map has no mesh, the map has no collision", map_name.data());
			return {};
		}

		utils::memory::allocator allocator;
		const auto& mesh = asset->meshes[0];

		std::vector<collision_triangle> triangles;
		std::vector<clip_material> materials;
		add_mesh_triangles(mesh, asset->table, triangles, materials);
		const auto mesh_triangles = triangles.size();
		add_brush_triangles(mesh, materials, triangles, map_name);
		add_terrain_triangles(asset->regionList, get_material(materials, {0, target::CONTENTS_SOLID}), triangles, map_name);
		if (asset->meshCount > 1 + submodels.size())
		{
			ZONETOOL_WARNING("clipmap \"%s\": %zu T9 clip meshes after the first are not used by an entity and are not converted", map_name.data(),
				asset->meshCount - 1 - submodels.size());
		}

		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);
		auto* converted = allocator.allocate<target::clipMap_t>();
		converted->name = allocator.duplicate_string(world_name);
		converted->isInUse = 1;

		submodel_collision submodel_output;
		auto& node_plane = submodel_output.planes.emplace_back();
		node_plane.normal[2] = 1.0f;
		node_plane.type = 2;
		submodel_output.nodes.emplace_back();
		submodel_output.node_brushes.emplace_back();
		auto skipped_brushes = 0u;
		auto empty_brushes = 0u;
		auto hull_brushes = 0u;
		for (const auto* submodel : submodels)
		{
			add_submodel(submodel_output, *submodel, asset->table, skipped_brushes, empty_brushes, hull_brushes);
		}

		auto& info = converted->info;
		fill_materials(info, materials, allocator);

		converted->numLeafs = 2;
		converted->leafs = allocator.allocate_array<target::cLeaf_t>(2);
		collision_output output;
		const auto world_bounds = add_collision(output, triangles, materials, converted->leafs[1]);

		info.nuinds = static_cast<target::uint>(output.unique_indices.size());
		info.uinds = copy_vector(output.unique_indices, allocator);

		converted->numNodes = 1;
		converted->nodes = allocator.allocate_array<target::cNode_t>(1);
		converted->nodes[0].children[0] = -2;
		converted->nodes[0].children[1] = -2;

		converted->vertCount = static_cast<target::uint>(output.verts.size());
		converted->verts = reinterpret_cast<target::vec3_t*>(copy_vector(output.verts, allocator));
		converted->triCount = static_cast<int>(output.tri_verts.size());
		converted->triIndices = copy_vector(output.tri_indices, allocator);
		converted->triEdgeIsWalkable = make_walkable_edges(output, allocator);
		converted->partitionCount = static_cast<int>(output.partitions.size());
		converted->partitions = copy_vector(output.partitions, allocator);
		converted->aabbTreeCount = static_cast<int>(output.aabb_trees.size());
		converted->aabbTrees = copy_vector(output.aabb_trees, allocator);

		target::cmodel_t world_model{};
		if (!world_bounds.empty())
		{
			std::ranges::copy(world_bounds.min, world_model.mins);
			std::ranges::copy(world_bounds.max, world_model.maxs);
			world_model.radius = length(subtract(world_bounds.max, world_bounds.min)) * 0.5f;
		}

		fill_submodels(*converted, submodel_output, world_model, allocator);
		converted->nodes[0].plane = &info.planes[0];
		if (!submodels.empty())
		{
			ZONETOOL_INFO("clipmap \"%s\": %zu brush models, %u brushes, %u sides, %u skipped, %u empty, %u mesh hulls", map_name.data(), submodels.size(),
				info.numBrushes, info.numBrushSides, skipped_brushes, empty_brushes, hull_brushes);
		}

		converted->mapEnts = allocator.allocate<target::MapEnts>();
		converted->mapEnts->name = converted->name;
		converted->box_brush = allocator.allocate<target::cbrush_t>();

		ZONETOOL_INFO("clipmap \"%s\": %zu mesh and %zu brush triangles, %zu aabb nodes, %zu partitions, %zu verts", map_name.data(),
			mesh_triangles, triangles.size() - mesh_triangles, output.aabb_trees.size(), output.partitions.size(), output.verts.size());
		write_asset(target::ASSET_TYPE_CLIPMAP, converted, world_name);
		std::erase_if(triangles, [&](const collision_triangle& triangle)
		{
			return !(materials[triangle.material].contents & target::CONTENTS_PLAYER_MASK);
		});

		return ground_query(std::move(triangles));
	}
}
