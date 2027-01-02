#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "dynents.hpp"
#include "map_rules.hpp"
#include "model_physics.hpp"
#include "terrain.hpp"
#include "xmodel.hpp"
#include <t9/assets/xcollision.hpp>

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

		std::vector<brush_side> read_brush_sides(const ClipMapMesh& mesh, const ClipMapTable* table, const std::uint32_t index)
		{
			std::vector<brush_side> sides;
			if (!mesh.bits || !mesh.values5 || !mesh.brushes)
			{
				return sides;
			}

			const auto plane_count = mesh.brushes[index].flags >> 26;
			for (auto i = 0u; i < plane_count + 6; i++) // -x, +x, -y, +y, -z, +z, planes
			{
				const auto slot = mesh.values5[index] + i;
				const auto surface = static_cast<std::uint32_t>(mesh.bits[slot / 6] >> (slot % 6 * 10)) & 0x3FF;
				auto& side = sides.emplace_back();
				side.surface_flags = get_surface_material(table, surface).surface_flags;
				if (i < 6)
				{
					side.normal[i / 2] = i % 2 ? 1.0f : -1.0f;
				}
				else if (mesh.planes && mesh.brushFirstPlane)
				{
					std::copy_n(mesh.planes[mesh.brushFirstPlane[index] + i - 6], 3, side.normal.begin());
				}
			}

			return sides;
		}

		std::vector<mesh_brush> read_world_brushes(const ClipMapMesh& mesh, const ClipMapTable* table, const std::string& map_name)
		{
			auto skipped = 0u;
			auto empty = 0u;
			auto brushes = read_mesh_brushes(mesh, table, skipped, empty);
			ZONETOOL_INFO("clipmap \"%s\": %zu world brushes, %u with no contents left out", map_name.data(), brushes.size(), empty);
			if (skipped)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %u brushes have fewer than 4 corners or no closed hull and are not converted", map_name.data(), skipped);
			}

			return brushes;
		}

		vec3 triangle_normal(const collision_triangle& triangle)
		{
			return cross(subtract(triangle.verts[1], triangle.verts[0]), subtract(triangle.verts[2], triangle.verts[0]));
		}

		double hull_area(std::vector<std::array<double, 2>> points)
		{
			std::ranges::sort(points);
			const auto turn = [](const auto& a, const auto& b, const auto& c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
			std::vector<std::array<double, 2>> hull;
			for (auto side = 0; side < 2; side++)
			{
				const auto first = hull.size();
				for (const auto& point : points)
				{
					while (hull.size() >= first + 2 && turn(hull[hull.size() - 2], hull.back(), point) <= 0.0)
					{
						hull.pop_back();
					}

					hull.push_back(point);
				}

				hull.pop_back();
				std::ranges::reverse(points);
			}

			auto area = 0.0;
			for (auto i = 0u; i < hull.size(); i++)
			{
				const auto& a = hull[i];
				const auto& b = hull[(i + 1) % hull.size()];
				area += (a[0] * b[1] - a[1] * b[0]) * 0.5;
			}

			return area;
		}

		bool is_convex_patch(const std::vector<collision_triangle>& triangles, const std::span<const std::uint32_t> items, const float thickness)
		{
			vec3 normal{};
			for (const auto item : items)
			{
				const auto part = triangle_normal(triangles[item]);
				normal = {normal[0] + part[0], normal[1] + part[1], normal[2] + part[2]};
			}

			const auto normal_length = length(normal);
			if (normal_length <= 0.0f)
			{
				return false;
			}

			normal = {normal[0] / normal_length, normal[1] / normal_length, normal[2] / normal_length};
			const auto reference = std::abs(normal[2]) < 0.9f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f};
			auto u = cross(reference, normal);
			const auto u_length = length(u);
			u = {u[0] / u_length, u[1] / u_length, u[2] / u_length};
			const auto w = cross(normal, u);

			const auto origin = triangles[items[0]].verts[0];
			auto lowest = 0.0f;
			auto highest = 0.0f;
			auto area = 0.0;
			std::vector<std::array<double, 2>> points;
			for (const auto item : items)
			{
				const auto part = dot(triangle_normal(triangles[item]), normal);
				if (part <= 0.0f)
				{
					return false;
				}

				area += part * 0.5;
				for (const auto& vert : triangles[item].verts)
				{
					const auto offset = subtract(vert, origin);
					const auto height = dot(offset, normal);
					lowest = std::min(lowest, height);
					highest = std::max(highest, height);
					points.push_back({dot(offset, u), dot(offset, w)});
				}
			}

			return highest - lowest <= thickness && hull_area(std::move(points)) <= area * 1.01 + 0.01;
		}

		void add_patches(const std::vector<collision_triangle>& triangles, std::span<std::uint32_t> items, const float thickness, std::vector<collision_patch>& patches)
		{
			if (items.size() == 1 || (items.size() <= 16 && is_convex_patch(triangles, items, thickness)))
			{
				patches.emplace_back(items.begin(), items.end());
				return;
			}

			box centers;
			const auto get_center = [&](const std::uint32_t item, const int axis)
			{
				const auto& verts = triangles[item].verts;
				return (verts[0][axis] + verts[1][axis] + verts[2][axis]) / 3.0f;
			};
			for (const auto item : items)
			{
				centers.include(vec3{get_center(item, 0), get_center(item, 1), get_center(item, 2)});
			}

			auto axis = 0;
			for (auto a = 1; a < 3; a++)
			{
				if (centers.max[a] - centers.min[a] > centers.max[axis] - centers.min[axis])
				{
					axis = a;
				}
			}

			const auto half = items.size() / 2;
			std::ranges::nth_element(items, items.begin() + static_cast<std::ptrdiff_t>(half), {}, [&](const std::uint32_t item) { return get_center(item, axis); });
			add_patches(triangles, items.subspan(0, half), thickness, patches);
			add_patches(triangles, items.subspan(half), thickness, patches);
		}

		void merge_patches(const std::vector<collision_triangle>& triangles, const std::size_t max_triangles, const float thickness, std::vector<collision_patch>& patches)
		{
			using corner = std::array<int, 3>;
			std::map<std::pair<corner, corner>, std::vector<std::uint32_t>> edges;
			const auto round = [](const vec3& v) { return corner{static_cast<int>(std::lround(v[0] * 16.0f)), static_cast<int>(std::lround(v[1] * 16.0f)), static_cast<int>(std::lround(v[2] * 16.0f))}; };
			const auto get_edge = [&](const std::uint32_t item, const int side)
			{
				return std::pair(round(triangles[item].verts[side]), round(triangles[item].verts[(side + 1) % 3]));
			};

			std::vector<std::uint32_t> owners(patches.size());
			std::iota(owners.begin(), owners.end(), 0u);
			const auto find_owner = [&](std::uint32_t patch)
			{
				while (owners[patch] != patch)
				{
					patch = owners[patch] = owners[owners[patch]];
				}

				return patch;
			};

			for (auto i = 0u; i < patches.size(); i++)
			{
				for (const auto item : patches[i])
				{
					for (auto side = 0; side < 3; side++)
					{
						edges[get_edge(item, side)].push_back(i);
					}
				}
			}

			for (auto merged = true; merged;)
			{
				merged = false;
				for (const auto& [edge, neighbors] : edges)
				{
					const auto opposite = edges.find(std::pair(edge.second, edge.first)); // the triangle on the other side of the edge
					if (edge.second < edge.first || opposite == edges.end())
					{
						continue;
					}

					for (const auto a : neighbors)
					{
						for (const auto b : opposite->second)
						{
							const auto first = find_owner(a), second = find_owner(b);
							if (first == second || patches[first].size() + patches[second].size() > max_triangles)
							{
								continue;
							}

							auto joined = patches[first];
							joined.insert(joined.end(), patches[second].begin(), patches[second].end());
							if (is_convex_patch(triangles, joined, thickness))
							{
								patches[first] = std::move(joined);
								patches[second].clear();
								owners[second] = first;
								merged = true;
							}
						}
					}
				}
			}

			std::erase_if(patches, [](const collision_patch& patch) { return patch.empty(); });
		}

		std::vector<collision_patch> make_mesh_patches(const std::vector<collision_triangle>& triangles)
		{
			std::map<std::array<int, 5>, std::vector<std::uint32_t>> planes;
			for (auto i = 0u; i < triangles.size(); i++)
			{
				const auto normal = triangle_normal(triangles[i]);
				const auto normal_length = length(normal);
				if (normal_length < 0.001f)
				{
					continue;
				}

				const auto distance = dot(normal, triangles[i].verts[0]) / normal_length;
				planes[{triangles[i].material, static_cast<int>(std::lround(normal[0] / normal_length * 64.0f)), static_cast<int>(std::lround(normal[1] / normal_length * 64.0f)),
					static_cast<int>(std::lround(normal[2] / normal_length * 64.0f)), static_cast<int>(std::lround(distance))}].push_back(i);
			}

			std::map<std::uint16_t, std::vector<collision_patch>> by_material;
			for (auto& [plane, items] : planes)
			{
				add_patches(triangles, items, 0.1f, by_material[static_cast<std::uint16_t>(plane[0])]);
			}

			std::vector<collision_patch> patches;
			for (auto& neighbors : by_material | std::views::values)
			{
				merge_patches(triangles, 16, 0.1f, neighbors);
				std::ranges::move(neighbors, std::back_inserter(patches));
			}

			return patches;
		}

		std::vector<std::uint16_t> get_layer_materials(const TerrainGfx* terrain, std::vector<clip_material>& materials)
		{
			std::vector<std::uint16_t> layers;
			for (const auto* layer : terrain::get_layers(terrain))
			{
				layers.push_back(get_material(materials, {layer->material ? layer->material->surfaceTypeBits : 0, target::CONTENTS_SOLID}));
			}

			return layers;
		}

		bool is_far_tile(const terrain::tile& tile, const std::optional<mapents::minimap_frame>& play_area)
		{
			const auto margin = 8192.0f;
			return play_area && (tile.maxs[0] < play_area->mins[0] - margin || tile.mins[0] > play_area->maxs[0] + margin || tile.maxs[1] < play_area->mins[1] - margin
				|| tile.mins[1] > play_area->maxs[1] + margin);
		}

		void add_terrain_patches(const TerrainRegionList* regions, const TerrainGfx* terrain, std::vector<clip_material>& materials, std::vector<collision_triangle>& triangles,
			std::vector<collision_patch>& patches, const std::optional<mapents::minimap_frame>& play_area, const std::string& map_name)
		{
			const auto layers = get_layer_materials(terrain, materials);
			const auto plain = get_material(materials, {0, target::CONTENTS_SOLID});
			const auto first = triangles.size();
			const auto first_patch = patches.size();
			const auto tiles = terrain::build_tiles(regions, terrain, 4, map_name);
			const auto far_tiles = terrain::build_tiles(regions, terrain, 16, map_name);
			for (auto t = 0u; t < tiles.size(); t++)
			{
				const auto& tile = is_far_tile(tiles[t], play_area) ? far_tiles[t] : tiles[t];
				std::map<std::pair<std::uint32_t, std::uint16_t>, std::vector<std::uint32_t>> blocks;
				for (auto i = 0u; i + 2 < tile.indices.size(); i += 3)
				{
					const auto corner = tile.indices[i - i % 6];
					const auto layer = tile.layers[corner];
					const auto material = layer < layers.size() ? layers[layer] : plain;
					auto& block = blocks[{corner / tile.width / 2 * tile.width + corner % tile.width / 4, material}];
					block.push_back(static_cast<std::uint32_t>(triangles.size()));
					triangles.push_back({{tile.positions[tile.indices[i]], tile.positions[tile.indices[i + 2]], tile.positions[tile.indices[i + 1]]}, material});
				}

				for (auto& [index, items] : blocks)
				{
					add_patches(triangles, items, 0.5f, patches);
				}
			}

			ZONETOOL_INFO("clipmap \"%s\": %zu terrain triangles in %zu patches", map_name.data(), triangles.size() - first, patches.size() - first_patch);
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
				const auto& verts = triangles[item].verts;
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
			const std::vector<collision_patch>& patches, const std::vector<box>& bounds, std::span<std::uint32_t> items, const std::uint16_t material)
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
			if (items.size() == 1)
			{
				output.aabb_trees[slot].childCount = 0;
				output.aabb_trees[slot].u.partitionIndex = add_partition(output, triangles, patches[items[0]]); // a solid convex hull (sub_1423A73C0)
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
			build_node(output, first_child, triangles, patches, bounds, items.subspan(0, half), material);
			build_node(output, first_child + 1, triangles, patches, bounds, items.subspan(half), material);
		}

		box add_collision(collision_output& output, const std::vector<collision_triangle>& triangles, const std::vector<collision_patch>& patches,
			const std::vector<clip_material>& materials, target::cLeaf_t& leaf)
		{
			std::map<std::uint16_t, std::vector<std::uint32_t>> by_material;
			std::vector<box> bounds(patches.size());
			box world_bounds;
			for (auto i = 0u; i < patches.size(); i++)
			{
				for (const auto item : patches[i])
				{
					bounds[i].include(triangle_bounds(triangles[item]));
				}

				world_bounds.include(bounds[i]);
				by_material[triangles[patches[i][0]].material].push_back(i);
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
				build_node(output, slot++, triangles, patches, bounds, items, material);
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
			brush.sides.push_back({{}, get_surface_material(table, mesh.meshLeaves[0].surface).surface_flags});
			for (const auto& point : brush.points)
			{
				brush.bounds.include(point);
			}

			brush.planes = find_brush_planes(brush);
			if (brush.planes.size() < 4)
			{
				return {};
			}

			return brush;
		}

		bool is_on_hull(const collision_triangle& triangle, const mesh_brush& hull)
		{
			const auto normal = triangle_normal(triangle);
			const auto normal_length = length(normal);
			return normal_length < 0.001f || std::ranges::any_of(hull.planes, [&](const hull_plane& plane)
			{
				return dot(plane.normal, to_dvec3(normal)) < -0.98 * normal_length // collision triangles face into the solid
					&& std::ranges::all_of(triangle.verts, [&](const vec3& vert) { return std::abs(dot(plane.normal, to_dvec3(vert)) - plane.distance) < 0.5; });
			});
		}

		std::vector<mesh_brush> read_mesh_shell(const std::vector<collision_triangle>& triangles, const std::vector<clip_material>& materials)
		{
			constexpr auto thickness = 2.0f;
			std::vector<mesh_brush> brushes;
			for (const auto& patch : make_mesh_patches(triangles))
			{
				vec3 normal{};
				std::set<vec3> points;
				for (const auto item : patch)
				{
					const auto part = triangle_normal(triangles[item]);
					normal = {normal[0] + part[0], normal[1] + part[1], normal[2] + part[2]};
					points.insert(triangles[item].verts.begin(), triangles[item].verts.end());
				}

				const auto normal_length = length(normal);
				const auto& material = materials[triangles[patch.front()].material];
				mesh_brush brush{material.contents, {points.begin(), points.end()}};
				for (const auto& point : points)
				{
					brush.points.push_back({point[0] + normal[0] / normal_length * thickness, point[1] + normal[1] / normal_length * thickness,
						point[2] + normal[2] / normal_length * thickness});
				}

				std::ranges::for_each(brush.points, [&brush](const vec3& point) { brush.bounds.include(point); });
				brush.sides.push_back({{}, material.surface_flags});
				brush.planes = find_brush_planes(brush);
				if (brush.planes.size() >= 4)
				{
					brushes.push_back(std::move(brush));
				}
			}

			return brushes;
		}

		std::vector<mesh_brush> read_mesh_shape(const ClipMapMesh& mesh, const ClipMapTable* table, const std::size_t used_brushes)
		{
			constexpr auto max_shell_brushes = 512u;
			constexpr auto max_submodel_brushes = 0xFFFFu - max_world_brushes; // 16 bit brush index
			std::vector<collision_triangle> triangles;
			std::vector<clip_material> materials;
			add_mesh_triangles(mesh, table, triangles, materials);
			auto hull = read_mesh_hull(mesh, table);
			if (hull && std::ranges::all_of(triangles, [&hull](const collision_triangle& triangle) { return is_on_hull(triangle, *hull); }))
			{
				return {std::move(*hull)};
			}

			auto shell = read_mesh_shell(triangles, materials);
			if (shell.size() <= max_shell_brushes && used_brushes + shell.size() + max_shell_brushes <= max_submodel_brushes)
			{
				return shell;
			}

			ZONETOOL_WARNING("clipmap: a brush model of %zu triangles needs %zu brushes, BO3 gets %s", triangles.size(), shell.size(), hull ? "its convex hull" : "no collision for it");
			return hull ? std::vector{std::move(*hull)} : std::vector<mesh_brush>{};
		}

		bool blocks_player(const mesh_brush& brush)
		{
			return (brush.contents & target::CONTENTS_PLAYER_MASK) != 0;
		}

		DirectX::XMVECTOR get_rotation(const StaticModelPlacement& placement)
		{
			const auto stored = DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(placement.quat));
			return DirectX::XMQuaternionEqual(stored, DirectX::XMVectorZero()) ? DirectX::XMQuaternionIdentity() : DirectX::XMQuaternionNormalize(stored);
		}

		float get_scale(const StaticModelPlacement& placement)
		{
			return placement.scale > 0.0f ? placement.scale : 1.0f;
		}

		mesh_brush place_brush(const mesh_brush& source, const StaticModelPlacement& placement)
		{
			const auto rotation = get_rotation(placement);
			const auto scale = get_scale(placement);
			const auto origin = to_vec3(placement.origin);
			const auto rotate = [&](const vec3& v)
			{
				vec3 result{};
				DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3*>(result.data()), DirectX::XMVector3Rotate(DirectX::XMVectorSet(v[0], v[1], v[2], 0.0f), rotation));
				return result;
			};

			auto placed = source;
			placed.bounds = {};
			for (auto& point : placed.points)
			{
				const auto turned = rotate(point);
				point = {origin[0] + turned[0] * scale, origin[1] + turned[1] * scale, origin[2] + turned[2] * scale};
				placed.bounds.include(point);
			}

			for (auto& plane : placed.planes)
			{
				plane.normal = to_dvec3(rotate({static_cast<float>(plane.normal[0]), static_cast<float>(plane.normal[1]), static_cast<float>(plane.normal[2])}));
				plane.distance = plane.distance * scale + dot(plane.normal, to_dvec3(origin));
			}

			for (auto& side : placed.sides)
			{
				side.normal = rotate(side.normal);
			}

			return placed;
		}

		mesh_brush bend_brush(const mesh_brush& source, const spline::deformer& bend)
		{
			auto placed = source;
			placed.bounds = {};
			for (auto& point : placed.points)
			{
				point = bend.apply({point, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}}).position;
				placed.bounds.include(point);
			}

			vec3 center{};
			for (auto axis = 0; axis < 3; axis++)
			{
				center[axis] = (source.bounds.min[axis] + source.bounds.max[axis]) * 0.5f;
			}

			for (auto& side : placed.sides)
			{
				side.normal = bend.apply({center, side.normal, side.normal}).normal;
			}

			placed.planes = find_brush_planes(placed);
			return placed;
		}

		void add_model_brushes(const std::vector<placed_models::placed_model>& models, std::vector<mesh_brush>& brushes, const std::string& map_name)
		{
			std::unordered_map<const XModel*, std::vector<mesh_brush>> known;
			std::vector<mesh_brush> placed;
			auto skipped = 0u;
			auto solid_models = 0u;
			for (const auto& [model, placement, bend, destructible, group] : models)
			{
				const auto [found, added] = known.try_emplace(model);
				if (added)
				{
					found->second = read_model_brushes(model, skipped);
				}

				solid_models += std::ranges::any_of(found->second, blocks_player);
				for (const auto& brush : found->second)
				{
					auto& added_brush = placed.emplace_back(bend ? bend_brush(brush, *bend) : place_brush(brush, placement));
					if (destructible) // shots and blasts are for its entity (trace mask 0x141989519)
					{
						added_brush.contents &= ~static_cast<std::uint32_t>(target::CONTENTS_MISSILE_CLIP | target::CONTENTS_BULLET_CLIP);
					}
				}
			}

			skipped += static_cast<unsigned int>(std::erase_if(placed, [](const mesh_brush& brush) { return brush.planes.size() < 4 || !brush.contents; }));
			std::ranges::stable_partition(placed, blocks_player);
			const auto room = max_world_brushes - std::min<std::size_t>(max_world_brushes, brushes.size());
			if (placed.size() > room)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %zu model brushes do not fit", map_name.data(), placed.size() - room);
				placed.erase(placed.begin() + static_cast<std::ptrdiff_t>(room), placed.end());
			}

			ZONETOOL_INFO("clipmap \"%s\": %zu brushes of %zu placed models, %u models block the player, %u brushes skipped", map_name.data(), placed.size(), models.size(), solid_models, skipped);
			std::ranges::move(placed, std::back_inserter(brushes));
		}

		struct model_meshes
		{
			std::vector<model_physics::bullet_shape> meshes;
			std::uint32_t contents;
			target::XModel* reference;
		};

		model_meshes read_bullet_meshes(const XModel* model, utils::memory::allocator& allocator)
		{
			model_meshes result{model_physics::read_bullet_shapes(model)};
			for (const auto& mesh : result.meshes)
			{
				result.contents |= mesh.contents;
			}

			if (result.contents && xmodel::dump(model))
			{
				result.reference = allocator.allocate<target::XModel>();
				result.reference->name = allocator.duplicate_string(xhash_name(model->name));
			}

			return result;
		}

		target::cStaticModel_t make_static_model(const model_meshes& source, const StaticModelPlacement& placement)
		{
			const auto rotation = get_rotation(placement);
			const auto scale = get_scale(placement);
			target::cStaticModel_t model{};
			model.xmodel = source.reference;
			model.contents = static_cast<target::contents_t>(source.contents);
			std::copy_n(placement.origin, 3, model.origin);
			std::array<vec3, 3> axis{};
			for (auto i = 0; i < 3; i++)
			{
				DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3*>(axis[i].data()),
					DirectX::XMVector3Rotate(DirectX::XMVectorSet(i == 0, i == 1, i == 2, 0.0f), rotation));
				for (auto row = 0; row < 3; row++)
				{
					model.invScaledAxis[row][i] = axis[i][row] / scale;
				}
			}

			box bounds;
			for (const auto& mesh : source.meshes)
			{
				for (const auto& point : mesh.triangles | std::views::join)
				{
					vec3 world{};
					for (auto i = 0; i < 3; i++)
					{
						world[i] = model.origin[i] + (point[0] * axis[0][i] + point[1] * axis[1][i] + point[2] * axis[2][i]) * scale;
					}

					bounds.include(world);
				}
			}

			std::ranges::copy(bounds.min, model.absmin);
			std::ranges::copy(bounds.max, model.absmax);
			return model;
		}

		void add_static_models(const std::vector<placed_models::placed_model>& models, target::clipMap_t& clip_map, std::vector<collision_triangle>& triangles,
			std::vector<clip_material>& materials, utils::memory::allocator& allocator, const std::string& map_name) // stops bullets only
		{
			const auto first_bent = triangles.size();
			std::unordered_map<const XModel*, model_meshes> known;
			std::vector<target::cStaticModel_t> placed;
			auto dropped = 0u;
			for (const auto& [model, placement, bend, destructible, group] : models)
			{
				if (destructible)
				{
					continue;
				}

				const auto [found, added] = known.try_emplace(model);
				if (added)
				{
					found->second = read_bullet_meshes(model, allocator);
				}

				if (!bend)
				{
					if (found->second.reference && placed.size() >= max_static_models)
					{
						dropped++;
					}
					else if (found->second.reference)
					{
						placed.emplace_back(make_static_model(found->second, placement)).targetname = group ? zonetool::SL_GetString(group->name.data()) : 0;
					}

					continue;
				}

				for (const auto& mesh : found->second.meshes)
				{
					const auto material = get_material(materials, {mesh.surface_flags, target::CONTENTS_MISSILE_CLIP | target::CONTENTS_BULLET_CLIP});
					for (const auto& source : mesh.triangles)
					{
						auto& triangle = triangles.emplace_back(source, material);
						for (auto& point : triangle.verts)
						{
							point = bend->apply({point, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}}).position;
						}
					}
				}
			}

			if (dropped)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %u placed models do not stop bullets, BO3 has room for %u", map_name.data(), dropped, max_static_models);
			}

			clip_map.numStaticModels = static_cast<target::uint>(placed.size());
			clip_map.staticModelList = copy_vector(placed, allocator);
			const auto groups = map_rules::find_used_groups();
			for (auto i = 0u; i < std::min(groups.size(), std::size(clip_map.miscModelTargetnameGroups)); i++)
			{
				clip_map.miscModelTargetnameGroups[i] = zonetool::SL_GetString(groups[i].name.data());
			}

			ZONETOOL_INFO("clipmap \"%s\": %zu of %zu placed models stop bullets, %zu triangles of bent models", map_name.data(), placed.size(), models.size(),
				triangles.size() - first_bent);
		}

		std::uint16_t add_brush(submodel_collision& output, const mesh_brush& source)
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
					vec3 normal{};
					normal[axis] = side ? 1.0f : -1.0f;
					brush.axial_sflags[side][axis] = static_cast<int>(source.get_surface_flags(normal));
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
				side.sflags = static_cast<int>(source.get_surface_flags({static_cast<float>(plane.normal[0]), static_cast<float>(plane.normal[1]),
					static_cast<float>(plane.normal[2])}));
			}

			brush.numsides = static_cast<target::uint>(output.sides.size() - record.first_side);
			brush.numverts = static_cast<target::uint>(source.points.size());
			output.verts.insert(output.verts.end(), source.points.begin(), source.points.end());
			return static_cast<std::uint16_t>(output.brushes.size() - 1);
		}

		void add_brush_leaf(submodel_collision& output, const std::size_t slot, const std::span<const std::uint16_t> items)
		{
			auto contents = 0u;
			for (const auto item : items)
			{
				contents |= static_cast<std::uint32_t>(output.brushes[item].brush.contents);
			}

			output.nodes[slot].leafBrushCount = static_cast<__int16>(items.size());
			output.nodes[slot].contents = static_cast<target::contents_t>(contents);
			output.node_brushes[slot].assign(items.begin(), items.end());
		}

		std::size_t add_brush_node(submodel_collision& output)
		{
			output.nodes.emplace_back();
			output.node_brushes.emplace_back();
			return output.nodes.size() - 1;
		}

		std::uint32_t build_brush_tree(submodel_collision& output, const std::size_t slot, std::span<std::uint16_t> items) // walked by sub_1420E3C30
		{
			const auto get_brush = [&](const std::uint16_t item) -> const target::cbrush_t& { return output.brushes[item].brush; };
			struct split
			{
				int axis;
				float dist;
				std::size_t straddling;
			};

			std::optional<split> best;
			for (auto axis = 0; items.size() > 8 && axis < 3; axis++)
			{
				std::vector<float> centers;
				for (const auto item : items)
				{
					centers.push_back((get_brush(item).mins[axis] + get_brush(item).maxs[axis]) * 0.5f);
				}

				std::ranges::nth_element(centers, centers.begin() + static_cast<std::ptrdiff_t>(centers.size() / 2));
				const auto dist = centers[centers.size() / 2];
				const auto front = std::ranges::count_if(items, [&](const std::uint16_t item) { return get_brush(item).mins[axis] >= dist; });
				const auto back = std::ranges::count_if(items, [&](const std::uint16_t item) { return get_brush(item).mins[axis] < dist && get_brush(item).maxs[axis] <= dist; });
				const auto straddling = items.size() - front - back;
				if (front && back && (!best || straddling < best->straddling))
				{
					best = split{axis, dist, straddling};
				}
			}

			if (!best)
			{
				add_brush_leaf(output, slot, items);
				return static_cast<std::uint32_t>(output.nodes[slot].contents);
			}

			const auto [axis, dist, straddling] = *best;
			const auto front_end = std::ranges::partition(items, [&](const std::uint16_t item) { return get_brush(item).mins[axis] >= dist; }).begin();
			const auto back_end = std::ranges::partition(front_end, items.end(), [&](const std::uint16_t item) { return get_brush(item).maxs[axis] <= dist; }).begin();
			const std::span front{items.begin(), front_end};
			const std::span back{front_end, back_end};
			const std::span both{back_end, items.end()};

			auto range = FLT_MAX;
			for (const auto item : front)
			{
				range = std::min(range, get_brush(item).mins[axis] - dist);
			}

			for (const auto item : back)
			{
				range = std::min(range, dist - get_brush(item).maxs[axis]);
			}

			auto contents = 0u;
			if (!both.empty())
			{
				const auto next = add_brush_node(output);
				add_brush_leaf(output, next, both);
				contents |= static_cast<std::uint32_t>(output.nodes[next].contents);
			}

			const auto front_slot = add_brush_node(output);
			contents |= build_brush_tree(output, front_slot, front);
			const auto back_slot = add_brush_node(output);
			contents |= build_brush_tree(output, back_slot, back);

			auto& node = output.nodes[slot];
			node.axis = static_cast<target::byte>(axis);
			node.leafBrushCount = both.empty() ? 0 : -1;
			node.contents = static_cast<target::contents_t>(contents);
			node.data.children.dist = dist;
			node.data.children.range = range;
			node.data.children.childOffset[0] = static_cast<unsigned __int16>(front_slot - slot);
			node.data.children.childOffset[1] = static_cast<unsigned __int16>(back_slot - slot);
			return contents;
		}

		void add_world_brushes(submodel_collision& output, const std::vector<mesh_brush>& brushes, target::cLeaf_t& leaf, box& bounds)
		{
			std::vector<std::uint16_t> items;
			for (const auto& brush : brushes)
			{
				items.push_back(add_brush(output, brush));
				bounds.include(brush.bounds);
			}

			if (!items.empty())
			{
				const auto root = add_brush_node(output);
				leaf.brushContents = static_cast<target::contents_t>(build_brush_tree(output, root, items));
				leaf.leafBrushNode = static_cast<target::intptr_t_0>(root);
			}
		}

		void add_submodel(submodel_collision& output, const std::vector<mesh_brush>& source_brushes)
		{
			auto& model = output.models.emplace_back();
			box bounds;
			std::uint32_t contents = 0;
			auto& node_brushes = output.node_brushes.emplace_back();
			for (const auto& source : source_brushes)
			{
				node_brushes.push_back(add_brush(output, source));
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

		void add_submodel(submodel_collision& output, const ClipMapMesh& mesh, const ClipMapTable* table, unsigned int& skipped, unsigned int& empty,
			unsigned int& hulls, unsigned int& shells)
		{
			auto source_brushes = read_mesh_brushes(mesh, table, skipped, empty);
			const auto is_glass = std::ranges::any_of(source_brushes, [](const mesh_brush& brush) { return (brush.contents & target::CONTENTS_GLASS) != 0; });
			auto shape = is_glass ? std::vector<mesh_brush>{} : read_mesh_shape(mesh, table, output.brushes.size() + source_brushes.size());
			hulls += shape.size() == 1;
			shells += shape.size() > 1;
			std::ranges::move(shape, std::back_inserter(source_brushes));

			add_submodel(output, source_brushes);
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
				if (info.leafbrushNodes[i].leafBrushCount <= 0)
				{
					continue;
				}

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

	std::uint32_t mesh_brush::get_surface_flags(const vec3& normal) const
	{
		const auto side = std::ranges::max_element(this->sides, {}, [&](const brush_side& candidate) { return dot(candidate.normal, normal); });
		return side != this->sides.end() ? side->surface_flags : 0;
	}

	void add_ladders(std::vector<ladder>& ladders, const std::vector<vec3>& points, const std::vector<brush_side>& sides)
	{
		for (const auto& side : sides)
		{
			if (!(side.surface_flags & target::SURF_LADDER) || std::abs(side.normal[2]) > 0.5f)
			{
				continue;
			}

			const vec3 across{-side.normal[1], side.normal[0], 0.0f};
			box bounds;
			for (const auto& point : points)
			{
				bounds.include(vec3{dot(point, side.normal), dot(point, across), point[2]});
			}

			const auto& [low, high] = bounds;
			if (std::ranges::count_if(points, [&](const vec3& point) { return dot(point, side.normal) > high[0] - 0.1f; }) < 3) // bevel plane of a turned brush, no face
			{
				continue;
			}

			const auto middle = (low[1] + high[1]) * 0.5f;
			ladders.push_back({{side.normal[0] * high[0] + across[0] * middle, side.normal[1] * high[0] + across[1] * middle, low[2]}, side.normal,
				high[2] - low[2], (high[1] - low[1]) * 0.5f});
		}
	}

	std::vector<ladder> find_ladders(const ClipMap* asset)
	{
		std::vector<ladder> ladders;
		if (!asset || !asset->meshes || !asset->meshCount)
		{
			return ladders;
		}

		const auto& mesh = asset->meshes[0];
		for (auto i = 0u; mesh.brushVertexRanges && mesh.brushVertices && i < mesh.brushCount; i++)
		{
			const auto& range = mesh.brushVertexRanges[i];
			std::vector<vec3> points;
			for (auto k = 0u; k < range.vertexCount; k++)
			{
				points.push_back(to_vec3(mesh.brushVertices[static_cast<std::uint32_t>(range.firstVertex) + k]));
			}

			add_ladders(ladders, points, read_brush_sides(mesh, asset->table, i));
		}

		return ladders;
	}

	std::vector<hull_plane> find_brush_planes(const mesh_brush& brush)
	{
		const auto& bounds = brush.bounds;
		const auto extent = std::max({bounds.max[0] - bounds.min[0], bounds.max[1] - bounds.min[1], bounds.max[2] - bounds.min[2]});
		return find_hull_planes(brush.points, 0.02 + extent * 1e-5);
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

	std::vector<mesh_brush> read_model_brushes(const XModel* model, unsigned int& skipped)
	{
		const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name)));
		const auto* asset = loaded ? loaded->collision : model->collision;
		if (!asset)
		{
			return {};
		}

		const auto* collision_asset = static_cast<const XCollision*>(db_find_asset(ASSET_TYPE_XCOLLISION, xhash_name(asset->name)));
		const auto collision = read_model_collision(collision_asset ? collision_asset : asset);
		if (!collision)
		{
			return {};
		}

		std::vector<mesh_brush> brushes;
		for (const auto& shape : collision->shapes)
		{
			auto empty = 0u;
			auto shape_brushes = read_mesh_brushes(shape.mesh, &shape.table, skipped, empty);
			if (shape_brushes.empty() && shape.mesh.meshLeafCount)
			{
				if (auto hull = read_mesh_hull(shape.mesh, &shape.table))
				{
					shape_brushes.emplace_back(std::move(*hull));
				}
			}

			std::ranges::move(shape_brushes, std::back_inserter(brushes));
		}

		return brushes;
	}

	std::vector<mesh_brush> read_mesh_brushes(const ClipMapMesh& mesh, const ClipMapTable* table, unsigned int& skipped, unsigned int& empty)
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
				box bounds;
				for (auto vertex = first_vertex; vertex < std::min(first_vertex + range.vertexCount, mesh.brushVertexCount); vertex++)
				{
					bounds.include(to_vec3(mesh.brushVertices[vertex]));
				}

				ZONETOOL_WARNING("clipmap: brush %u has %u corners and %u planes, contents %08X, (%g %g %g) to (%g %g %g)", i, static_cast<std::uint32_t>(range.vertexCount),
					mesh.brushes ? mesh.brushes[i].flags >> 26 : 0, contents, bounds.min[0], bounds.min[1], bounds.min[2], bounds.max[0], bounds.max[1], bounds.max[2]);
				skipped++;
				continue;
			}

			mesh_brush brush{contents};
			for (auto vertex = first_vertex; vertex < first_vertex + range.vertexCount; vertex++)
			{
				brush.points.push_back(to_vec3(mesh.brushVertices[vertex]));
				brush.bounds.include(brush.points.back());
			}

			brush.planes = find_brush_planes(brush);
			if (brush.planes.size() < 4)
			{
				const auto text = std::format("clipmap: brush {} with {} corners has no volume, contents {:08X}, ({} {} {}) to ({} {} {})", i, brush.points.size(), contents,
					brush.bounds.min[0], brush.bounds.min[1], brush.bounds.min[2], brush.bounds.max[0], brush.bounds.max[1], brush.bounds.max[2]);
				if (contents & target::CONTENTS_PLAYER_MASK)
				{
					ZONETOOL_WARNING("%s", text.data());
					skipped++;
				}
				else
				{
					ZONETOOL_INFO("%s, holds no player", text.data());
				}

				continue;
			}

			brush.sides = read_brush_sides(mesh, table, i);
			brushes.emplace_back(std::move(brush));
		}

		return brushes;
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

	ground_query::ground_query(std::vector<collision_triangle> triangles, std::vector<mesh_brush> brushes) : triangles_(std::move(triangles)), brushes_(std::move(brushes))
	{
		const auto add_cells = [](auto& cells, const box& bounds, const std::uint32_t index)
		{
			for (auto x = static_cast<int>(std::floor(bounds.min[0] / 256.0f)); x <= static_cast<int>(std::floor(bounds.max[0] / 256.0f)); x++)
			{
				for (auto y = static_cast<int>(std::floor(bounds.min[1] / 256.0f)); y <= static_cast<int>(std::floor(bounds.max[1] / 256.0f)); y++)
				{
					cells[ground_cell_key(x, y)].push_back(index);
				}
			}
		};

		for (auto i = 0u; i < this->triangles_.size(); i++)
		{
			add_cells(this->cells_, triangle_bounds(this->triangles_[i]), i);
		}

		for (auto i = 0u; i < this->brushes_.size(); i++)
		{
			add_cells(this->brush_cells_, this->brushes_[i].bounds, i);
		}
	}

	bool ground_query::is_in_brush(const box& bounds) const
	{
		const auto touches = [&](const std::uint32_t index)
		{
			return std::ranges::all_of(this->brushes_[index].planes, [&](const hull_plane& plane)
			{
				auto nearest = 0.0;
				for (auto axis = 0; axis < 3; axis++)
				{
					nearest += plane.normal[axis] * (plane.normal[axis] > 0.0 ? bounds.min[axis] : bounds.max[axis]);
				}

				return nearest < plane.distance;
			});
		};

		for (auto x = static_cast<int>(std::floor(bounds.min[0] / 256.0f)); x <= static_cast<int>(std::floor(bounds.max[0] / 256.0f)); x++)
		{
			for (auto y = static_cast<int>(std::floor(bounds.min[1] / 256.0f)); y <= static_cast<int>(std::floor(bounds.max[1] / 256.0f)); y++)
			{
				const auto cell = this->brush_cells_.find(ground_cell_key(x, y));
				if (cell != this->brush_cells_.end() && std::ranges::any_of(cell->second, touches))
				{
					return true;
				}
			}
		}

		return false;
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

	bool ground_query::is_blocked(const vec3& start, const vec3& end) const
	{
		const auto subtract = [](const vec3& a, const vec3& b)
		{
			return vec3{a[0] - b[0], a[1] - b[1], a[2] - b[2]};
		};

		const auto cross = [](const vec3& a, const vec3& b)
		{
			return vec3{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		};

		const auto dot = [](const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		};

		const auto direction = subtract(end, start);
		const auto hits = [&](const collision_triangle& triangle)
		{
			const auto edge1 = subtract(triangle.verts[1], triangle.verts[0]);
			const auto edge2 = subtract(triangle.verts[2], triangle.verts[0]);
			const auto p = cross(direction, edge2);
			const auto determinant = dot(edge1, p);
			if (std::abs(determinant) < 1e-6f)
			{
				return false;
			}

			const auto offset = subtract(start, triangle.verts[0]);
			const auto u = dot(offset, p) / determinant;
			const auto q = cross(offset, edge1);
			const auto v = dot(direction, q) / determinant;
			const auto fraction = dot(edge2, q) / determinant;
			return u >= 0.0f && v >= 0.0f && u + v <= 1.0f && fraction >= 0.0f && fraction <= 1.0f;
		};

		for (auto x = static_cast<int>(std::floor(std::min(start[0], end[0]) / 256.0f)); x <= static_cast<int>(std::floor(std::max(start[0], end[0]) / 256.0f)); x++)
		{
			for (auto y = static_cast<int>(std::floor(std::min(start[1], end[1]) / 256.0f)); y <= static_cast<int>(std::floor(std::max(start[1], end[1]) / 256.0f)); y++)
			{
				const auto cell = this->cells_.find(ground_cell_key(x, y));
				if (cell != this->cells_.end() && std::ranges::any_of(cell->second, [&](const auto index) { return hits(this->triangles_[index]); }))
				{
					return true;
				}
			}
		}

		return false;
	}

	bool ground_query::is_box_free(const box& bounds) const
	{
		if (this->is_in_brush(bounds))
		{
			return false;
		}

		vec3 center;
		vec3 half;
		for (auto i = 0; i < 3; i++)
		{
			center[i] = (bounds.min[i] + bounds.max[i]) * 0.5f;
			half[i] = (bounds.max[i] - bounds.min[i]) * 0.5f;
		}

		const auto touches = [&](const collision_triangle& triangle)
		{
			std::array<vec3, 3> points;
			for (auto i = 0; i < 3; i++)
			{
				points[i] = subtract(vec3{triangle.verts[i][0], triangle.verts[i][1], triangle.verts[i][2]}, center);
			}

			const auto is_apart = [&](const vec3& axis)
			{
				const auto reach = half[0] * std::abs(axis[0]) + half[1] * std::abs(axis[1]) + half[2] * std::abs(axis[2]);
				const auto [low, high] = std::minmax({dot(points[0], axis), dot(points[1], axis), dot(points[2], axis)});
				return low > reach || high < -reach;
			};

			const std::array<vec3, 3> edges = {subtract(points[1], points[0]), subtract(points[2], points[1]), subtract(points[0], points[2])};
			for (auto i = 0; i < 3; i++)
			{
				vec3 axis{};
				axis[i] = 1.0f;
				if (is_apart(axis) || std::ranges::any_of(edges, [&](const vec3& edge) { return is_apart(cross(axis, edge)); }))
				{
					return false;
				}
			}

			return !is_apart(cross(edges[0], edges[1]));
		};

		for (auto x = static_cast<int>(std::floor(bounds.min[0] / 256.0f)); x <= static_cast<int>(std::floor(bounds.max[0] / 256.0f)); x++)
		{
			for (auto y = static_cast<int>(std::floor(bounds.min[1] / 256.0f)); y <= static_cast<int>(std::floor(bounds.max[1] / 256.0f)); y++)
			{
				const auto cell = this->cells_.find(ground_cell_key(x, y));
				if (cell != this->cells_.end() && std::ranges::any_of(cell->second, [&](const auto index) { return touches(this->triangles_[index]); }))
				{
					return false;
				}
			}
		}

		return true;
	}

	namespace
	{
		submodel_collision make_submodel_output() // the first plane, node and leaf are of the empty world node
		{
			submodel_collision output;
			auto& node_plane = output.planes.emplace_back();
			node_plane.normal[2] = 1.0f;
			node_plane.type = 2;
			output.nodes.emplace_back();
			output.node_brushes.emplace_back();
			return output;
		}

		std::optional<ground_query> write_clip_map(target::clipMap_t* converted, submodel_collision& submodel_output, std::vector<collision_triangle>& triangles,
			const std::vector<collision_patch>& patches, std::vector<clip_material>& materials, const std::vector<mesh_brush>& world_brushes, const std::string& map_name,
			utils::memory::allocator& allocator)
		{
			auto& info = converted->info;
			fill_materials(info, materials, allocator);

			converted->numLeafs = 2;
			converted->leafs = allocator.allocate_array<target::cLeaf_t>(2);
			collision_output output;
			auto world_bounds = add_collision(output, triangles, patches, materials, converted->leafs[1]);
			add_world_brushes(submodel_output, world_brushes, converted->leafs[1], world_bounds);
			if (!world_bounds.empty())
			{
				std::ranges::copy(world_bounds.min, converted->leafs[1].mins);
				std::ranges::copy(world_bounds.max, converted->leafs[1].maxs);
			}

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
			converted->mapEnts = allocator.allocate<target::MapEnts>();
			converted->mapEnts->name = converted->name;
			converted->box_brush = allocator.allocate<target::cbrush_t>();
			const auto all_contents = static_cast<target::contents_t>(-1);
			converted->box_brush->contents = all_contents;
			std::fill_n(&converted->box_brush->axial_cflags[0][0], 6, all_contents);
			std::fill_n(&converted->box_brush->axial_sflags[0][0], 6, -1);
			converted->box_model.leaf.brushContents = all_contents;
			std::fill_n(converted->box_model.leaf.mins, 3, FLT_MAX);
			std::fill_n(converted->box_model.leaf.maxs, 3, -FLT_MAX);

			ZONETOOL_INFO("clipmap \"%s\": %u brushes, %u sides, %zu brush nodes, %zu aabb nodes, %zu partitions, %zu verts", map_name.data(),
				static_cast<unsigned int>(info.numBrushes), info.numBrushSides, submodel_output.nodes.size(), output.aabb_trees.size(), output.partitions.size(), output.verts.size());
			if (output.partitions.size() + info.numBrushes > 500000) // hunk of 15 MB, 2 bytes for each thread context (0x1420D83A0)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %zu partitions and %u brushes can be too many for the BO3 hunk", map_name.data(), output.partitions.size(), static_cast<unsigned int>(info.numBrushes));
			}

			write_asset(target::ASSET_TYPE_CLIPMAP, converted, converted->name);
			for (const auto& brush : world_brushes)
			{
				const auto faces = make_brush_faces(brush, get_material(materials, {0, brush.contents}));
				triangles.insert(triangles.end(), faces.begin(), faces.end());
			}

			std::erase_if(triangles, [&](const collision_triangle& triangle)
			{
				return !(materials[triangle.material].contents & target::CONTENTS_PLAYER_MASK);
			});

			std::vector<mesh_brush> solid_brushes;
			std::ranges::copy_if(world_brushes, std::back_inserter(solid_brushes), blocks_player);
			return ground_query(std::move(triangles), std::move(solid_brushes));
		}
	}

	std::optional<ground_query> build(const collision_source& source, const std::string& map_name)
	{
		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::clipMap_t>();
		converted->name = allocator.duplicate_string(std::format("maps/mp/{}.d3dbsp", map_name));
		converted->isInUse = 1;
		converted->numStaticModels = static_cast<target::uint>(source.static_models.size());
		converted->staticModelList = copy_vector(source.static_models, allocator);

		auto submodel_output = make_submodel_output();
		for (const auto& submodel : source.submodels)
		{
			add_submodel(submodel_output, submodel);
		}

		auto triangles = source.triangles;
		auto materials = source.materials;
		dynents::convert(*converted, source.props, allocator);
		return write_clip_map(converted, submodel_output, triangles, make_mesh_patches(triangles), materials, source.world_brushes, map_name, allocator);
	}

	std::optional<ground_query> dump(const ClipMap* asset, const TerrainGfx* terrain, const std::vector<const ClipMapMesh*>& submodels,
		const std::vector<placed_models::placed_model>& models, const std::optional<mapents::minimap_frame>& play_area, const std::string& map_name)
	{
		if (!asset || !asset->meshes || !asset->meshCount)
		{
			ZONETOOL_WARNING("clipmap \"%s\": the T9 clip map has no mesh, the map has no collision", map_name.data());
			return {};
		}

		utils::memory::allocator allocator;
		const auto& mesh = asset->meshes[0];

		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);
		auto* converted = allocator.allocate<target::clipMap_t>();
		converted->name = allocator.duplicate_string(world_name);
		converted->isInUse = 1;

		std::vector<collision_triangle> triangles;
		std::vector<clip_material> materials;
		add_mesh_triangles(mesh, asset->table, triangles, materials);
		add_static_models(models, *converted, triangles, materials, allocator, map_name);
		const auto mesh_triangles = triangles.size();
		auto patches = make_mesh_patches(triangles);
		const auto mesh_patches = patches.size();
		add_terrain_patches(asset->regionList, terrain, materials, triangles, patches, play_area, map_name);
		auto world_brushes = read_world_brushes(mesh, asset->table, map_name);
		add_model_brushes(models, world_brushes, map_name);
		if (asset->meshCount > 1 + submodels.size())
		{
			ZONETOOL_WARNING("clipmap \"%s\": %zu T9 clip meshes belong to no entity of a BO3 mode and are not converted", map_name.data(),
				asset->meshCount - 1 - submodels.size());
		}

		auto submodel_output = make_submodel_output();
		auto skipped_brushes = 0u;
		auto empty_brushes = 0u;
		auto hull_brushes = 0u;
		auto shell_models = 0u;
		for (const auto* submodel : submodels)
		{
			add_submodel(submodel_output, *submodel, asset->table, skipped_brushes, empty_brushes, hull_brushes, shell_models);
		}

		if (!submodels.empty())
		{
			ZONETOOL_INFO("clipmap \"%s\": %zu brush models, %u skipped, %u empty, %u mesh hulls, %u mesh shells", map_name.data(), submodels.size(), skipped_brushes, empty_brushes, hull_brushes,
				shell_models);
		}

		ZONETOOL_INFO("clipmap \"%s\": %zu mesh triangles in %zu patches", map_name.data(), mesh_triangles, mesh_patches);
		dynents::convert(*converted, asset, allocator);
		return write_clip_map(converted, submodel_output, triangles, patches, materials, world_brushes, map_name, allocator);
	}
}
