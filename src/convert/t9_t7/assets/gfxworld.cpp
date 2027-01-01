#include <std_include.hpp>

#include "../converter.hpp"
#include "../look.hpp"
#include "clipmap.hpp"
#include "clutter.hpp"
#include "comworld.hpp"
#include "gfxworld.hpp"
#include "image.hpp"
#include "map_rules.hpp"
#include "mapents.hpp"
#include "dynents.hpp"
#include "placed_models.hpp"
#include "material.hpp"
#include "navmesh.hpp"
#include "scene_props.hpp"
#include "siege.hpp"
#include "spline.hpp"
#include "sun.hpp"
#include "terrain.hpp"
#include "xmodel.hpp"

#include <t9/assets/gfxworld.hpp>

#include <io/output_cache.hpp>
#include <utils/umbra/tome.hpp>

#include <DirectXMath.h>
#include <DirectXPackedVector.h>

namespace zonetool::t9::converter::t7::gfxworld
{
	namespace
	{
		namespace target = zonetool::t7;

		const std::uint8_t water_surface_flags = 0x3; // stock biodome, havoc, ruins
		const std::uint32_t umbra_surface = 0; // user id types (stock tomes)
		const std::uint32_t umbra_static_model = 1;
		const std::uint32_t umbra_volume_decal = 2; // sub_141C98810

		struct source_surface
		{
			unsigned int index;
			material::world_list list;
			unsigned int vertex_count;
		};

		struct world_geometry
		{
			std::vector<target::GfxStaticModelDrawInst> smodels;
			std::vector<siege::playing_model> siege_models;
			std::vector<target::GfxSurface> surfaces;
			std::vector<target::GfxSurface> brush_surfaces;
			std::vector<target::GfxBrushModel> brush_models;
			std::vector<target::GfxVolumeDecal> volume_decals;
			std::vector<std::array<float, 3>> extra_positions;
			std::vector<GfxWorldVertex> extra_vertices;
			std::vector<std::uint16_t> extra_indices;
			unsigned int list_end[4]{};
			float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
			float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			float map_mins[3]{}; // without the terrain
			float map_maxs[3]{};
			std::unordered_set<std::uint32_t> baked_models; // T9 instances drawn as world surfaces
			std::array<std::uint8_t, target::MAX_DECAL_SORT + 1> decal_sorts{}; // after the surfaces of one T9 sort are split
		};

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return result;
		}

		unsigned int get_used_vertex_count(const GfxWorldVertexData& data, const GfxWorldSurface& surface)
		{
			const auto index_count = surface.triCount * 3u;
			if (!index_count || surface.baseIndex + index_count > data.indexCount)
			{
				return 0;
			}

			auto used = 0u;
			for (auto i = 0u; i < index_count; i++)
			{
				used = std::max(used, data.indices[surface.baseIndex + i] + 1u);
			}

			return surface.baseVertex + used <= data.vertexCount ? used : 0;
		}

		std::uint8_t get_surface_flags(const material::world_list list)
		{
			switch (list)
			{
			case material::world_list::decal:
				return 0x11;
			case material::world_list::forward:
				return 0x89;
			case material::world_list::trans:
				return 0x41;
			case material::world_list::water:
				return water_surface_flags;
			default:
				return 0x99;
			}
		}

		int get_list_order(const material::world_list list)
		{
			switch (list)
			{
			case material::world_list::decal:
				return 1;
			case material::world_list::forward:
			case material::world_list::water: // stock water is the end of the forward list
				return 2;
			case material::world_list::trans:
				return 3;
			default:
				return 0;
			}
		}

		void expand_bounds(float* mins, float* maxs, const float* point)
		{
			for (auto i = 0; i < 3; i++)
			{
				mins[i] = std::min(mins[i], point[i]);
				maxs[i] = std::max(maxs[i], point[i]);
			}
		}

		float triangle_area(const float* a, const float* b, const float* c, const int dimensions)
		{
			float u[3]{}, v[3]{};
			for (auto i = 0; i < dimensions; i++)
			{
				u[i] = b[i] - a[i];
				v[i] = c[i] - a[i];
			}

			const float n[3]{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
			return 0.5f * std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		}

		float get_uv_density(const GfxWorldVertexData& data, const GfxWorldSurface& surface) // himipRadiusInvSq (sub_141D11A00)
		{
			auto world_area = 0.0;
			auto uv_area = 0.0;
			for (auto t = 0u; t < surface.triCount; t++)
			{
				const float* positions[3]{};
				const float* uvs[3]{};
				for (auto k = 0; k < 3; k++)
				{
					const auto vertex = surface.baseVertex + data.indices[surface.baseIndex + t * 3 + k];
					positions[k] = data.positions[vertex];
					uvs[k] = data.vertices[vertex].texCoord;
				}

				world_area += triangle_area(positions[0], positions[1], positions[2], 3);
				uv_area += triangle_area(uvs[0], uvs[1], uvs[2], 2);
			}

			return world_area > 0.0 ? static_cast<float>(uv_area / world_area) : 0.0f;
		}

		std::uint8_t get_decal_sort(const GfxWorldSurface& surface)
		{
			return surface.decalSort ? static_cast<std::uint8_t>(surface.decalSort) : material::get_decal_sort(surface.material);
		}

		struct ranked_decal
		{
			target::GfxSurface* surface;
			std::vector<std::uint64_t> rank;
			int level = 0;
		};

		void split_decal_sorts(world_geometry& geometry, const std::vector<std::pair<std::size_t, const Material*>>& sources) // T9 ranks the materials of one sort, BO3 ranks the converted ones in another order
		{
			std::map<const Material*, std::vector<std::uint64_t>> ranks;
			std::map<std::uint8_t, std::vector<ranked_decal>> sorts;
			for (const auto& [index, material] : sources)
			{
				const auto [rank, is_new] = ranks.try_emplace(material);
				if (is_new)
				{
					rank->second = material::get_draw_rank(material);
				}

				sorts[geometry.surfaces[index].decalSort].push_back({&geometry.surfaces[index], rank->second});
			}

			const auto touches = [](const target::GfxSurface& a, const target::GfxSurface& b)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					if (a.bounds[0][axis] > b.bounds[1][axis] + 1.0f || b.bounds[0][axis] > a.bounds[1][axis] + 1.0f)
					{
						return false;
					}
				}

				return true;
			};

			auto level_count = 0;
			std::map<std::uint8_t, int> levels;
			for (auto& [sort, decals] : sorts)
			{
				std::ranges::stable_sort(decals, {}, &ranked_decal::rank);
				auto& count = levels[sort];
				for (auto i = 0ull; i < decals.size(); i++)
				{
					for (auto k = 0ull; k < i; k++)
					{
						if (decals[k].level >= decals[i].level && decals[k].rank != decals[i].rank && touches(*decals[k].surface, *decals[i].surface))
						{
							decals[i].level = decals[k].level + 1;
						}
					}

					count = std::max(count, decals[i].level + 1);
				}

				level_count += count;
			}

			const auto highest = static_cast<int>(target::MAX_DECAL_SORT) - 1;
			const auto added_levels = level_count - static_cast<int>(sorts.size());
			const auto free_levels = std::min(added_levels, highest + 1 - static_cast<int>(sorts.size()));
			const auto get_kept_levels = [&](const int count)
			{
				return added_levels ? 1 + (count - 1) * free_levels / added_levels : count;
			};
			auto remaining = 0;
			for (const auto& [_, count] : levels)
			{
				remaining += get_kept_levels(count);
			}

			auto next = 0;
			auto source_sort = 0;
			for (auto& [sort, decals] : sorts)
			{
				const auto count = levels[sort];
				const auto kept = get_kept_levels(count);
				const auto first = std::max(next, std::min<int>(sort, highest + 1 - remaining));
				for (const auto& decal : decals)
				{
					decal.surface->decalSort = static_cast<std::uint8_t>(first + kept - 1 - decal.level * kept / count);
				}

				for (; source_sort <= sort; source_sort++)
				{
					geometry.decal_sorts[source_sort] = static_cast<std::uint8_t>(first);
				}

				next = first + kept;
				remaining -= kept;
			}

			for (; source_sort <= static_cast<int>(target::MAX_DECAL_SORT); source_sort++)
			{
				geometry.decal_sorts[source_sort] = static_cast<std::uint8_t>(std::min<int>(std::max(source_sort, next), target::MAX_DECAL_SORT));
			}

			ZONETOOL_INFO("gfxworld: %zu decals with %zu sorts need %d levels", sources.size(), sorts.size(), level_count);
		}

		world_geometry build_surfaces(const GfxWorld* asset, utils::memory::allocator& allocator)
		{
			world_geometry geometry{};
			const auto& data = asset->vertexData;
			if (!asset->draw.surfaces || !data.positions || !data.vertices || !data.indices)
			{
				ZONETOOL_WARNING("gfxworld \"%s\" has no world surfaces", xhash_name(asset->name).data());
				return geometry;
			}

			std::vector<source_surface> selected;
			auto hidden = 0u;
			auto invalid = 0u;
			for (auto i = 0u; i < get_surface_count(asset); i++)
			{
				const auto& surface = asset->draw.surfaces[i];
				if (!surface.material)
				{
					invalid++;
					continue;
				}

				const auto list = material::get_world_list(surface.material);
				if (list == material::world_list::hidden)
				{
					hidden++;
					continue;
				}

				const auto vertex_count = get_used_vertex_count(data, surface);
				if (!vertex_count || vertex_count > 0xFFFF)
				{
					invalid++;
					continue;
				}

				selected.emplace_back(i, list, vertex_count);
			}

			std::ranges::stable_sort(selected, {}, [](const source_surface& surface)
			{
				return std::pair(get_list_order(surface.list), surface.list == material::world_list::water);
			});

			std::vector<std::pair<std::size_t, const Material*>> decals;
			std::unordered_map<const Material*, target::Material*> materials;
			for (const auto& entry : selected)
			{
				const auto& surface = asset->draw.surfaces[entry.index];
				const auto* source_material = material::apply_overrides(surface.material, material::get_overrides(asset, surface.materialOverride));
				auto& converted_material = materials[source_material];
				if (!converted_material)
				{
					converted_material = allocator.allocate<target::Material>();
					converted_material->info.name = allocator.duplicate_string(material::dump_world(source_material));
				}

				auto& converted = geometry.surfaces.emplace_back();
				auto& tris = converted.tris;
				tris.vertexDataOffset0 = static_cast<int>(surface.baseVertex * 12);
				tris.vertexDataOffset1 = static_cast<int>(surface.baseVertex * 20);
				tris.firstVertex = static_cast<int>(surface.baseVertex); // TODO: stock firstVertex is not the base vertex, meaning unproven
				tris.vertexCount = static_cast<std::uint16_t>(entry.vertex_count);
				tris.triCount = surface.triCount;
				tris.baseIndex = static_cast<int>(surface.baseIndex);
				std::ranges::fill(tris.mins, FLT_MAX);
				std::ranges::fill(tris.maxs, -FLT_MAX);
				for (auto i = 0u; i < surface.triCount * 3u; i++)
				{
					const auto vertex = surface.baseVertex + data.indices[surface.baseIndex + i];
					expand_bounds(tris.mins, tris.maxs, data.positions[vertex]);
				}

				tris.himipRadiusInvSq = get_uv_density(data, surface);
				std::ranges::copy(tris.mins, converted.bounds[0]);
				std::ranges::copy(tris.maxs, converted.bounds[1]);
				converted.material = converted_material;
				converted.flags = get_surface_flags(entry.list);
				converted.decalSort = get_decal_sort(surface);
				if (entry.list == material::world_list::decal)
				{
					decals.emplace_back(geometry.surfaces.size() - 1, source_material);
				}

				expand_bounds(geometry.mins, geometry.maxs, tris.mins);
				expand_bounds(geometry.mins, geometry.maxs, tris.maxs);

				for (auto order = get_list_order(entry.list); order < 4; order++)
				{
					geometry.list_end[order] = static_cast<unsigned int>(geometry.surfaces.size());
				}
			}

			split_decal_sorts(geometry, decals);
			ZONETOOL_INFO("gfxworld \"%s\": %zu surfaces (opaque %u, decal %u, forward %u, trans %u), %zu materials, %u hidden, %u invalid",
				xhash_name(asset->name).data(), geometry.surfaces.size(), geometry.list_end[0], geometry.list_end[1] - geometry.list_end[0],
				geometry.list_end[2] - geometry.list_end[1], geometry.list_end[3] - geometry.list_end[2], materials.size(), hidden, invalid);
			return geometry;
		}

		void set_vis_array(target::GfxVisArray& array, const unsigned int count, utils::memory::allocator& allocator)
		{
			array.visDataCount = std::max((count + 127u) & ~127u, 128u);
			array.visData = allocator.allocate_array<target::visdata_t>(array.visDataCount);
		}

		void build_draw(const GfxWorld* asset, const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto& data = asset->vertexData;
			static_assert(sizeof(GfxWorldVertex) == 20);

			const auto vertex_count = data.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
			auto* positions = allocator.allocate_array<std::array<float, 3>>(vertex_count);
			std::memcpy(positions, data.positions, data.vertexCount * 12ull);
			std::ranges::copy(geometry.extra_positions, positions + data.vertexCount);
			auto* vertices = allocator.allocate_array<GfxWorldVertex>(vertex_count);
			std::memcpy(vertices, data.vertices, data.vertexCount * sizeof(GfxWorldVertex));
			std::ranges::copy(geometry.extra_vertices, vertices + data.vertexCount);
			const auto index_count = data.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
			auto* indices = allocator.allocate_array<std::uint16_t>(index_count);
			std::memcpy(indices, data.indices, data.indexCount * 2ull);
			std::ranges::copy(geometry.extra_indices, indices + data.indexCount);

			auto& draw = world.draw;
			draw.vertexCount = vertex_count;
			draw.vertexDataSize0 = vertex_count * 12;
			draw.vd0.data = reinterpret_cast<target::byte*>(positions);
			draw.vertexDataSize1 = vertex_count * 20;
			draw.vd1.data = reinterpret_cast<target::byte*>(vertices);
			draw.indexCount = static_cast<int>(index_count);
			draw.indices = indices;
		}

		std::array<float, 3> normalize(const std::array<float, 3>& v)
		{
			const auto length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
			return length > 0.0f ? std::array<float, 3>{v[0] / length, v[1] / length, v[2] / length} : std::array<float, 3>{0.0f, 0.0f, 1.0f};
		}

		target::GfxSurface make_surface(const unsigned int base_vertex, const std::size_t vertex_count, const unsigned int base_index, const std::size_t index_count,
			const float* mins, const float* maxs, const float uv_density, target::Material* material, const material::world_list list)
		{
			target::GfxSurface converted{};
			auto& tris = converted.tris;
			tris.vertexDataOffset0 = static_cast<int>(base_vertex * 12);
			tris.vertexDataOffset1 = static_cast<int>(base_vertex * 20);
			tris.firstVertex = static_cast<int>(base_vertex);
			tris.vertexCount = static_cast<std::uint16_t>(vertex_count);
			tris.triCount = static_cast<std::uint16_t>(index_count / 3);
			tris.baseIndex = static_cast<int>(base_index);
			std::copy_n(mins, 3, tris.mins);
			std::copy_n(maxs, 3, tris.maxs);
			tris.himipRadiusInvSq = uv_density;
			std::copy_n(mins, 3, converted.bounds[0]);
			std::copy_n(maxs, 3, converted.bounds[1]);
			converted.material = material;
			converted.flags = get_surface_flags(list);
			return converted;
		}

		void insert_surfaces(world_geometry& geometry, const int order, const std::vector<target::GfxSurface>& surfaces)
		{
			const auto first = geometry.surfaces.begin() + (order ? geometry.list_end[order - 1] : 0u);
			auto place = geometry.surfaces.begin() + geometry.list_end[order];
			if (!surfaces.empty() && surfaces.front().flags != water_surface_flags)
			{
				while (place != first && (place - 1)->flags == water_surface_flags)
				{
					--place;
				}
			}

			geometry.surfaces.insert(place, surfaces.begin(), surfaces.end());
			for (auto i = order; i < 4; i++)
			{
				geometry.list_end[i] += static_cast<unsigned int>(surfaces.size());
			}

			for (const auto& surface : surfaces)
			{
				expand_bounds(geometry.mins, geometry.maxs, surface.tris.mins);
				expand_bounds(geometry.mins, geometry.maxs, surface.tris.maxs);
			}
		}

		std::vector<target::Material*> convert_terrain_layers(const TerrainGfx* terrain, const bool overlay, utils::memory::allocator& allocator)
		{
			std::vector<target::Material*> materials;
			const auto layers = terrain::get_layers(terrain);
			const auto colors = terrain::read_layer_colors(terrain);
			for (auto i = 0u; i < layers.size(); i++)
			{
				auto*& material = materials.emplace_back();
				if (layers[i]->material)
				{
					material = allocator.allocate<target::Material>();
					material->info.name = allocator.duplicate_string(material::dump_terrain(*layers[i], colors[i], overlay));
				}
			}

			return materials;
		}

		std::array<float, 3> get_terrain_normal(const terrain::tile& tile, const unsigned int index)
		{
			const auto x = index % tile.width;
			const auto y = index / tile.width;
			const auto& left = tile.positions[x ? index - 1 : index];
			const auto& right = tile.positions[x + 1 < tile.width ? index + 1 : index];
			const auto& down = tile.positions[y ? index - tile.width : index];
			const auto& up = tile.positions[y + 1 < tile.height ? index + tile.width : index];
			return normalize({(left[2] - right[2]) / std::max(right[0] - left[0], 1.0f), (down[2] - up[2]) / std::max(up[1] - down[1], 1.0f), 1.0f});
		}

		int get_far_side(const world_geometry& geometry, const auto& mins, const auto& maxs) // 0 is near the map
		{
			const auto margin = 4096.0f;
			return maxs[0] < geometry.map_mins[0] - margin ? 1 : mins[0] > geometry.map_maxs[0] + margin ? 2 : maxs[1] < geometry.map_mins[1] - margin ? 3
				: mins[1] > geometry.map_maxs[1] + margin ? 4 : 0;
		}

		void join_far_tiles(std::vector<terrain::tile>& tiles, const std::vector<bool>& is_far, const unsigned int far_step) // the border samples of a tile that meets a far one move to its longer edges
		{
			std::map<std::pair<float, float>, float> heights;
			const auto visit_border = [&](const bool far_tiles, const auto& visit)
			{
				for (auto t = 0u; t < tiles.size(); t++)
				{
					auto& tile = tiles[t];
					for (auto i = 0u; is_far[t] == far_tiles && i < tile.positions.size(); i++)
					{
						const auto x = i % tile.width;
						const auto y = i / tile.width;
						if (x == 0 || y == 0 || x + 1 == tile.width || y + 1 == tile.height)
						{
							visit(tile, x, y, tile.positions[i]);
						}
					}
				}
			};

			visit_border(true, [&](const terrain::tile& tile, const unsigned int x, const unsigned int y, const std::array<float, 3>& position)
			{
				const auto along_x = y == 0 || y + 1 == tile.height;
				const auto sample = along_x ? x : y;
				const auto last = (along_x ? tile.width : tile.height) - 1;
				const auto start = sample / far_step * far_step;
				const auto end = std::min(start + far_step, last);
				const auto get_height = [&](const unsigned int at) { return tile.positions[along_x ? y * tile.width + at : at * tile.width + x][2]; };
				const auto fraction = end > start ? static_cast<float>(sample - start) / static_cast<float>(end - start) : 0.0f;
				heights[{position[0], position[1]}] = std::lerp(get_height(start), get_height(end), fraction);
			});

			visit_border(false, [&](const terrain::tile&, const unsigned int, const unsigned int, std::array<float, 3>& position)
			{
				if (const auto height = heights.find({position[0], position[1]}); height != heights.end())
				{
					position[2] = height->second;
				}
			});
		}

		void add_terrain(const GfxWorld* source, const TerrainRegionList* regions, const TerrainGfx* terrain, world_geometry& geometry,
			const std::string& map_name, utils::memory::allocator& allocator)
		{
			std::ranges::copy(geometry.mins, geometry.map_mins);
			std::ranges::copy(geometry.maxs, geometry.map_maxs);
			const auto materials = convert_terrain_layers(terrain, false, allocator);
			const auto overlay_materials = convert_terrain_layers(terrain, true, allocator);
			const auto terrain_layers = terrain::get_layers(terrain);
			const auto fallback = std::ranges::find_if(materials, [](const target::Material* material) { return material != nullptr; });
			if (fallback == materials.end())
			{
				return;
			}

			const auto far_step = 2u;

			auto tiles = terrain::build_tiles(regions, terrain, 1, map_name);
			const auto far_tiles = terrain::build_tiles(regions, terrain, far_step, map_name);
			std::map<std::uint8_t, std::size_t> uses;
			for (const auto& tile : tiles)
			{
				for (const auto layer : tile.layers)
				{
					uses[layer]++;
				}
			}

			std::vector<target::GfxSurface> surfaces;
			std::vector<target::GfxSurface> overlays;
			std::vector<bool> is_far;
			for (const auto& tile : tiles)
			{
				is_far.push_back(get_far_side(geometry, tile.mins, tile.maxs) != 0);
			}

			struct terrain_mesh
			{
				std::vector<std::array<float, 3>> positions;
				std::vector<GfxWorldVertex> vertices;
				std::vector<std::uint16_t> indices;
				float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
				float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			};

			const auto place = [&](const terrain_mesh& mesh, const std::uint8_t layer, const bool overlay)
			{
				const auto base_vertex = source->vertexData.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
				const auto base_index = source->vertexData.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
				const auto& axes = terrain_layers[layer]->texCoordAxes;
				geometry.extra_positions.insert(geometry.extra_positions.end(), mesh.positions.begin(), mesh.positions.end());
				geometry.extra_vertices.insert(geometry.extra_vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
				geometry.extra_indices.insert(geometry.extra_indices.end(), mesh.indices.begin(), mesh.indices.end());
				auto surface = make_surface(base_vertex, mesh.positions.size(), base_index, mesh.indices.size(), mesh.mins, mesh.maxs,
					axes[0][0] * axes[0][0] + axes[0][1] * axes[0][1], (overlay ? overlay_materials : materials)[layer],
					overlay ? material::world_list::decal : material::world_list::opaque);
				surface.decalSort = overlay ? target::MAX_DECAL_SORT : 0;
				return surface;
			};

			const auto far_cell_size = 16384.0f;
			std::map<std::tuple<std::uint8_t, int, int, int>, std::vector<terrain_mesh>> far_meshes;
			join_far_tiles(tiles, is_far, far_step);
			for (auto t = 0u; t < tiles.size(); t++)
			{
				const auto& tile = is_far[t] ? far_tiles[t] : tiles[t];
				const auto get_layer = [&](const std::uint16_t index)
				{
					const auto layer = tile.layers[index];
					return layer < materials.size() && materials[layer] ? layer : static_cast<std::uint8_t>(fallback - materials.begin());
				};

				std::map<std::uint8_t, std::vector<std::uint16_t>> by_layer, overlays_by_layer;
				for (auto i = 0u; i + 2 < tile.indices.size(); i += 3)
				{
					const std::array<std::uint16_t, 3> triangle{tile.indices[i], tile.indices[i + 2], tile.indices[i + 1]};
					std::set<std::uint8_t> layers{get_layer(triangle[0]), get_layer(triangle[1]), get_layer(triangle[2])};
					const auto base = *std::ranges::max_element(layers, {}, [&](const std::uint8_t layer) { return uses[layer]; });
					layers.erase(base);
					by_layer[base].insert(by_layer[base].end(), triangle.begin(), triangle.end());
					for (const auto layer : layers)
					{
						overlays_by_layer[layer].insert(overlays_by_layer[layer].end(), triangle.begin(), triangle.end());
					}
				}

				const auto append = [&](terrain_mesh& mesh, const std::uint8_t layer, const std::vector<std::uint16_t>& indices, const bool overlay)
				{
					const auto& axes = terrain_layers[layer]->texCoordAxes;
					const auto base_vertex = mesh.positions.size();
					std::unordered_map<std::uint16_t, std::uint16_t> used;
					for (const auto index : indices)
					{
						const auto [entry, inserted] = used.try_emplace(index, static_cast<std::uint16_t>(used.size()));
						mesh.indices.push_back(static_cast<std::uint16_t>(base_vertex + entry->second));
						if (!inserted)
						{
							continue;
						}

						const auto& position = tile.positions[index];
						const auto normal = get_terrain_normal(tile, index);
						GfxWorldVertex vertex{};
						vertex.color = !overlay || get_layer(index) == layer ? 0xFFFFFFFF : 0x00FFFFFF;
						for (auto axis = 0; axis < 2; axis++)
						{
							vertex.texCoord[axis] = position[0] * axes[axis][0] + position[1] * axes[axis][1] + position[2] * axes[axis][2] + axes[axis][3];
						}

						vertex.normal = xmodel::pack_unit(normal);
						vertex.tangent = xmodel::pack_unit(normalize({1.0f - normal[0] * normal[0], -normal[0] * normal[1], -normal[0] * normal[2]}));
						mesh.positions.push_back(position);
						mesh.vertices.push_back(vertex);
					}

					expand_bounds(mesh.mins, mesh.maxs, tile.mins);
					expand_bounds(mesh.mins, mesh.maxs, tile.maxs);
				};

				if (is_far[t])
				{
					for (const auto& [layer, indices] : by_layer)
					{
						auto& meshes = far_meshes[{layer, get_far_side(geometry, tile.mins, tile.maxs), static_cast<int>(std::floor((tile.mins[0] + tile.maxs[0]) * 0.5f / far_cell_size)),
							static_cast<int>(std::floor((tile.mins[1] + tile.maxs[1]) * 0.5f / far_cell_size))}];
						if (meshes.empty() || meshes.back().positions.size() + tile.positions.size() > 0xFFFF || meshes.back().indices.size() + indices.size() > 0xFFFF * 3)
						{
							meshes.emplace_back();
						}

						append(meshes.back(), layer, indices, false);
					}

					continue;
				}

				const auto add_surface = [&](const std::uint8_t layer, const std::vector<std::uint16_t>& indices, const bool overlay)
				{
					terrain_mesh mesh;
					append(mesh, layer, indices, overlay);
					(overlay ? overlays : surfaces).emplace_back(place(mesh, layer, overlay));
				};

				for (const auto& [layer, indices] : by_layer)
				{
					add_surface(layer, indices, false);
				}

				for (const auto& [layer, indices] : overlays_by_layer)
				{
					add_surface(layer, indices, true);
				}
			}

			for (const auto& [key, meshes] : far_meshes)
			{
				for (const auto& mesh : meshes)
				{
					surfaces.emplace_back(place(mesh, std::get<0>(key), false));
				}
			}

			insert_surfaces(geometry, 0, surfaces);
			geometry.surfaces.insert(geometry.surfaces.begin() + geometry.list_end[0], overlays.begin(), overlays.end());
			for (auto i = 1; i < 4; i++)
			{
				geometry.list_end[i] += static_cast<unsigned int>(overlays.size());
			}

			ZONETOOL_INFO("gfxworld \"%s\": %zu terrain surfaces (%zu overlays), %u of %zu tiles are far, %zu vertices, %zu layer materials", map_name.data(), surfaces.size() + overlays.size(), overlays.size(), static_cast<unsigned int>(std::ranges::count(is_far, true)), tiles.size(), geometry.extra_positions.size(),
				materials.size());
		}

		struct decal_picture
		{
			float degrees;
			std::array<float, 4> base_and_scale;
		};

		decal_picture get_decal_picture(const GfxWorldVolumeDecal& decal) // T9 mixes the coordinates of 4 corners, BO3 has a base and a scale
		{
			const std::array across{decal.cornerU[2] - decal.cornerU[0], decal.cornerV[2] - decal.cornerV[0]};
			const std::array along{decal.cornerU[1] - decal.cornerU[0], decal.cornerV[1] - decal.cornerV[0]};
			auto degrees = std::atan2(across[1], across[0]) * 180.0f / std::numbers::pi_v<float>;
			degrees += degrees > 90.05f ? -180.0f : degrees < -89.95f ? 180.0f : 0.0f;
			degrees = std::round(degrees * 10.0f) / 10.0f + 0.0f;
			const auto cosine = std::cos(degrees * std::numbers::pi_v<float> / 180.0f);
			const auto sine = std::sin(degrees * std::numbers::pi_v<float> / 180.0f);
			return {degrees, {cosine * decal.cornerU[0] + sine * decal.cornerV[0], cosine * decal.cornerV[0] - sine * decal.cornerU[0],
				cosine * across[0] + sine * across[1], cosine * along[1] - sine * along[0]}};
		}

		void add_volume_decals(const GfxWorld* source, world_geometry& geometry, const std::string& map_name, utils::memory::allocator& allocator)
		{
			std::map<std::pair<const Material*, float>, target::Material*> materials;
			auto turned = 0u;
			auto unusable = 0u;
			for (auto i = 0u; source->volumeDecals.values && i < source->volumeDecals.count; i++)
			{
				const auto& decal = source->volumeDecals.values[i];
				const auto* group = map_rules::find_group(decal.name);
				if (!decal.material1 || (group && group->modes.empty()))
				{
					continue;
				}

				const auto picture = get_decal_picture(decal);
				const auto [entry, is_new] = materials.try_emplace({decal.material1, picture.degrees});
				auto& material = entry->second;
				if (const auto name = is_new ? material::dump_volume_decal(decal.material1, picture.degrees) : std::string(); !name.empty())
				{
					material = allocator.allocate<target::Material>();
					material->info.name = allocator.duplicate_string(name);
				}

				if (!material)
				{
					if (is_new)
					{
						ZONETOOL_WARNING("gfxworld \"%s\": BO3 has no volume decal like material \"%s\"", map_name.data(), xhash_name(decal.material1->name).data());
					}

					unusable++;
					continue;
				}

				auto& converted = geometry.volume_decals.emplace_back();
				converted = {};
				for (auto row = 0; row < 4; row++)
				{
					std::copy_n(decal.localToWorld[row], 3, converted.localToWld[row]);
					std::copy_n(decal.worldToLocal[row], 3, converted.wldToLocal[row]);
				}

				std::copy_n(decal.halfExtents, 3, converted.halfExtents);
				std::copy_n(decal.edgeFeather, 3, converted.edgeFeather);
				std::copy_n(decal.revealTextureUV, 4, converted.revealTextureUV);

				turned += picture.degrees != 0.0f;
				std::ranges::copy(picture.base_and_scale, converted.uvBaseAndScale);
				converted.material = material;
				converted.decalSort = decal.decalSort;
				converted.boundSphereRadius = decal.boundSphereRadius;
				converted.himipInvSqRadius = decal.himipInvSqRadius;
				converted.targetName = group ? zonetool::SL_GetString(group->name.data()) : 0;
			}

			ZONETOOL_INFO("gfxworld \"%s\": %zu volume decals with %zu materials, %u of them have a turned picture", map_name.data(), geometry.volume_decals.size(),
				materials.size(), turned);
			if (unusable)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u volume decals have a material that BO3 cannot draw", map_name.data(), unusable);
			}
		}

		void add_ground_decals(const GfxWorld* source, world_geometry& geometry, utils::memory::allocator& allocator) // drawn as volume decals
		{
			const auto depth = 8.0f; // TODO: T9 spline decal depth
			std::unordered_map<const Material*, target::Material*> materials;
			const auto add_box = [&](const Material* source_material, const std::array<float, 3>& origin, const std::array<std::array<float, 3>, 3>& axes, const std::array<float, 3>& half,
				const float first_v, const float last_v)
			{
				const auto [entry, is_new] = materials.try_emplace(source_material);
				if (const auto name = is_new ? material::dump_volume_decal(source_material) : std::string(); !name.empty())
				{
					entry->second = allocator.allocate<target::Material>();
					entry->second->info.name = allocator.duplicate_string(name);
				}

				if (!entry->second)
				{
					return;
				}

				auto& decal = geometry.volume_decals.emplace_back();
				decal = {};
				for (auto row = 0; row < 3; row++)
				{
					std::ranges::copy(axes[row], decal.localToWld[row]);
					for (auto axis = 0; axis < 3; axis++)
					{
						decal.wldToLocal[axis][row] = axes[row][axis];
						decal.wldToLocal[3][row] -= axes[row][axis] * origin[axis];
					}
				}

				std::ranges::copy(origin, decal.localToWld[3]);
				std::ranges::copy(half, decal.halfExtents);
				std::ranges::fill(decal.edgeFeather, 0.0f);
				decal.revealTextureUV[2] = 1.0f;
				decal.revealTextureUV[3] = 1.0f;
				decal.uvBaseAndScale[1] = first_v;
				decal.uvBaseAndScale[2] = 1.0f;
				decal.uvBaseAndScale[3] = last_v - first_v;
				decal.material = entry->second;
				decal.boundSphereRadius = std::hypot(half[0], half[1], half[2]);
			};

			const auto before = geometry.volume_decals.size();
			for (auto i = 0u; source->decals.values && i < source->decals.count; i++)
			{
				const auto& decal = source->decals.values[i];
				if (!decal.material)
				{
					continue;
				}

				const auto across = normalize({decal.axes[0][0], decal.axes[0][1], 0.0f});
				const auto along = normalize({decal.axes[1][0], decal.axes[1][1], 0.0f});
				const std::array up{0.0f, 0.0f, across[0] * along[1] - across[1] * along[0]};
				add_box(decal.material, {decal.origin[0], decal.origin[1], decal.origin[2]}, {up, across, along},
					{decal.halfExtents[2], std::hypot(decal.axes[0][0], decal.axes[0][1]), std::hypot(decal.axes[1][0], decal.axes[1][1])}, 0.0f, 1.0f);
			}

			for (auto i = 0u; source->splineDecals.values && i < source->splineDecals.count; i++)
			{
				const auto& decal = source->splineDecals.values[i];
				const auto* model = spline::find_decal_model(source, decal.splineModel);
				const spline::deformer deformer(source, model);
				if (!decal.material || !deformer)
				{
					continue;
				}

				const auto steps = 6;
				const auto get_point = [&](const int step)
				{
					return deformer.apply({{model->halfLength * (2.0f * step / steps - 1.0f), 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}});
				};
				for (auto step = 0; step < steps; step++)
				{
					const auto first = get_point(step);
					const auto last = get_point(step + 1);
					std::array<float, 3> delta{}, origin{};
					for (auto axis = 0; axis < 3; axis++)
					{
						delta[axis] = last.position[axis] - first.position[axis];
						origin[axis] = (last.position[axis] + first.position[axis]) * 0.5f;
					}

					const auto along = normalize(delta);
					const auto across = normalize({along[1] * first.normal[2] - along[2] * first.normal[1], along[2] * first.normal[0] - along[0] * first.normal[2],
						along[0] * first.normal[1] - along[1] * first.normal[0]});
					const std::array up{across[1] * along[2] - across[2] * along[1], across[2] * along[0] - across[0] * along[2], across[0] * along[1] - across[1] * along[0]};
					add_box(decal.material, origin, {up, across, along}, {depth * model->scale, model->halfWidth * model->scale, std::hypot(delta[0], delta[1], delta[2]) * 0.5f},
						static_cast<float>(step) / steps, static_cast<float>(step + 1) / steps);
				}
			}

			ZONETOOL_INFO("gfxworld: %zu boxes for %u ground decals and %u spline decals", geometry.volume_decals.size() - before, source->decals.count, source->splineDecals.count);
		}

		bool add_glass_surface(const GfxWorld* source, const GfxWorldSurface& surface, world_geometry& geometry, target::GfxBrushModel& model,
			std::unordered_map<const Material*, target::Material*>& materials, utils::memory::allocator& allocator)
		{
			const auto& data = source->vertexData;
			const auto vertex_count = get_used_vertex_count(data, surface);
			if (!surface.material || !vertex_count || vertex_count > 0xFFFF)
			{
				return false;
			}

			const auto base_vertex = data.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
			const auto base_index = data.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
			float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
			float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (auto v = surface.baseVertex; v < surface.baseVertex + vertex_count; v++)
			{
				expand_bounds(mins, maxs, data.positions[v]);
				geometry.extra_positions.push_back({data.positions[v][0], data.positions[v][1], data.positions[v][2]});
				geometry.extra_vertices.push_back(data.vertices[v]);
			}

			const auto* indices = data.indices + surface.baseIndex;
			geometry.extra_indices.insert(geometry.extra_indices.end(), indices, indices + surface.triCount * 3u);

			auto& material = materials[surface.material];
			if (!material)
			{
				material = allocator.allocate<target::Material>();
				material->info.name = allocator.duplicate_string(material::dump_world(surface.material));
			}

			auto converted = make_surface(base_vertex, vertex_count, base_index, surface.triCount * 3u, mins, maxs, get_uv_density(data, surface), material,
				material::world_list::trans);
			for (auto axis = 0; axis < 3; axis++)
			{
				converted.tris.mins[axis] = mins[axis] - 1.0f; // stock glass surfaces: tris bounds are the surface bounds +1
				converted.tris.maxs[axis] = maxs[axis] + 1.0f;
				model.bounds[0][axis] = model.surfaceCount ? std::min(model.bounds[0][axis], mins[axis]) : mins[axis];
				model.bounds[1][axis] = model.surfaceCount ? std::max(model.bounds[1][axis], maxs[axis]) : maxs[axis];
			}

			geometry.brush_surfaces.push_back(converted);
			if (!model.surfaceCount++)
			{
				model.startSurfIndex = static_cast<unsigned int>(geometry.brush_surfaces.size() - 1); // made absolute in build_cells
			}

			return true;
		}

		void add_glass_models(const GfxWorld* source, const std::vector<glasses::pane>& panes, world_geometry& geometry, utils::memory::allocator& allocator)
		{
			std::unordered_map<const Material*, target::Material*> materials;
			for (const auto& pane : panes)
			{
				while (geometry.brush_models.size() < pane.brush_model)
				{
					geometry.brush_models.emplace_back().startSurfIndex = 0xFFFFFFFF;
				}

				auto& model = geometry.brush_models[pane.brush_model - 1];
				const auto index = pane.source->clipMesh[0];
				if (index >= source->brushModels.count || !source->brushModels.values[index].surfaceCount)
				{
					ZONETOOL_WARNING("gfxworld: glass pane %u has no T9 brush model", pane.source->index);
					continue;
				}

				const auto& source_model = source->brushModels.values[index];
				for (auto i = 0u; i < source_model.surfaceCount; i++)
				{
					if (!add_glass_surface(source, source->draw.surfaces[source_model.startSurfIndex + i], geometry, model, materials, allocator))
					{
						ZONETOOL_WARNING("gfxworld: surface %u of glass pane %u is not converted", i, pane.source->index);
					}
				}
			}

			ZONETOOL_INFO("gfxworld: %zu glass panes, %zu brush models, %zu surfaces", panes.size(), geometry.brush_models.size(), geometry.brush_surfaces.size());
		}

		void add_brush_entity_models(const std::vector<const ClipMapMesh*>& meshes, world_geometry& geometry)
		{
			for (const auto* mesh : meshes)
			{
				auto& model = geometry.brush_models.emplace_back();
				model.startSurfIndex = 0xFFFFFFFF;
				for (auto axis = 0; axis < 3; axis++)
				{
					model.bounds[0][axis] = mesh->mins[axis];
					model.bounds[1][axis] = mesh->maxs[axis];
				}
			}
		}

		void set_placement(target::GfxPackedPlacement& placement, const StaticModelPlacement& source)
		{
			auto x = source.quat[0];
			auto y = source.quat[1];
			auto z = source.quat[2];
			auto w = source.quat[3];
			const auto length = std::sqrt(x * x + y * y + z * z + w * w);
			if (length > 0.0f)
			{
				x /= length;
				y /= length;
				z /= length;
				w /= length;
			}
			else
			{
				w = 1.0f;
			}

			const float rotation[3][3] =
			{
				{1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y - z * w), 2.0f * (x * z + y * w)},
				{2.0f * (x * y + z * w), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z - x * w)},
				{2.0f * (x * z - y * w), 2.0f * (y * z + x * w), 1.0f - 2.0f * (x * x + y * y)},
			};

			for (auto axis = 0; axis < 3; axis++)
			{
				for (auto i = 0; i < 3; i++)
				{
					placement.axis[axis][i] = rotation[i][axis];
				}

				placement.origin[axis] = source.origin[axis];
			}

			placement.scale = source.scale > 0.0f ? source.scale : 1.0f;
		}

		const XModel* find_instance_model(const GfxWorld* world, const zonetool::t9::static_model_instance& instance)
		{
			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model)));
			return xmodel::apply_place_tint(xmodel::apply_overrides(model, material::get_overrides(world, instance.material_override)), instance.placement.origin);
		}

		bool is_grouped(const GfxWorld* world, const zonetool::t9::static_model_instance& instance)
		{
			return instance.group && !siege::find_animation(world, instance);
		}

		std::uint16_t get_flags(const zonetool::t9::static_model_instance& instance)
		{
			return static_cast<std::uint16_t>(instance.flags & STATIC_MODEL_INSTANCE_NO_SHADOW ? 4 | target::STATIC_MODEL_NO_SHADOW : 4); // stock majority (mp_nuketown_x 2421 of 4201)
		}

		std::unordered_set<std::uint32_t> find_baked_models(const Districts* asset, const GfxWorld* source, const clutter::play_area& area) // BO3 has 16 bit model indices, far models become world surfaces
		{
			constexpr auto max_models = 0xFFFFull - 4096; // room for attachments and plants
			constexpr auto near_distance = 1024.0f;
			constexpr auto max_vertices = 3000000ull; // WMD draws with 5.6 million of terrain
			const auto instances = map_rules::read_static_models(asset);
			const auto count = static_cast<std::size_t>(std::ranges::count(instances, 0xFFFFFFFFu, &zonetool::t9::static_model_instance::deformation_index));
			std::unordered_set<std::uint32_t> baked;
			if (count <= max_models)
			{
				return baked;
			}

			std::unordered_map<const XModel*, std::size_t> costs;
			std::vector<std::pair<std::size_t, std::uint32_t>> candidates; // vertices, instance
			for (const auto& instance : instances)
			{
				const auto* model = instance.deformation_index == 0xFFFFFFFF && !instance.group && !map_rules::find_model_group(instance) ? find_instance_model(source, instance) : nullptr;
				if (!model || xmodel::is_water(model) || xmodel::has_sea(model) || siege::find_animation(source, instance))
				{
					continue;
				}

				const auto [cost, added] = costs.try_emplace(model, 0);
				if (added)
				{
					for (const auto& surface : xmodel::read_surfaces(model, true))
					{
						cost->second = material::is_impostor(surface.material) ? max_vertices : cost->second + surface.vertices.size();
					}
				}

				const float center[3]{(instance.placement.mins[0] + instance.placement.maxs[0]) * 0.5f, (instance.placement.mins[1] + instance.placement.maxs[1]) * 0.5f,
					(instance.placement.mins[2] + instance.placement.maxs[2]) * 0.5f};
				if (cost->second && cost->second < max_vertices && clutter::get_distance(area, center) > near_distance)
				{
					candidates.emplace_back(cost->second, instance.index);
				}
			}

			std::ranges::sort(candidates);
			auto vertices = 0ull;
			for (const auto& [cost, index] : candidates)
			{
				vertices += cost;
				if (baked.size() >= count - max_models || vertices > max_vertices)
				{
					break;
				}

				baked.emplace(index);
			}

			ZONETOOL_INFO("gfxworld: %zu of %zu static models are far from the players and drawn as world surfaces, BO3 has room for 65535 models", baked.size(), count);
			return baked;
		}

		void build_static_models(const Districts* asset, const GfxWorld* source, world_geometry& geometry, utils::memory::allocator& allocator)
		{
			std::unordered_map<const XModel*, target::XModel*> models;
			auto missing = 0u;
			for (const auto& instance : map_rules::read_static_models(asset))
			{
				if (instance.deformation_index != 0xFFFFFFFF || is_grouped(source, instance) || geometry.baked_models.contains(instance.index))
				{
					continue;
				}

				const auto* model = find_instance_model(source, instance);
				if (xmodel::is_water(model))
				{
					continue;
				}

				const auto [found, added] = models.try_emplace(model, nullptr);
				if (added && model && xmodel::dump(model))
				{
					found->second = allocator.allocate<target::XModel>();
					found->second->name = allocator.duplicate_string(xhash_name(model->name));
				}

				if (!found->second)
				{
					missing++;
					continue;
				}

				auto& converted = geometry.smodels.emplace_back();
				set_placement(converted.placement, instance.placement);
				for (auto i = 0; i < 3; i++)
				{
					converted.mins[i] = instance.placement.mins[i];
					converted.maxs[i] = instance.placement.maxs[i];
					converted.center[i] = (converted.mins[i] + converted.maxs[i]) * 0.5f;
				}

				const auto is_sea = xmodel::has_sea(model);
				if (is_sea)
				{
					sea::limit_bounds(converted.placement.origin, converted.mins, converted.maxs);
				}
				else
				{
					expand_bounds(geometry.mins, geometry.maxs, converted.mins);
					expand_bounds(geometry.mins, geometry.maxs, converted.maxs);
				}

				converted.model = found->second;
				if (const auto* animation = siege::find_animation(source, instance))
				{
					if (const auto name = siege::dump_model(model, animation->anim); !name.empty())
					{
						converted.model = allocator.allocate<target::XModel>();
						converted.model->name = allocator.duplicate_string(name);
						geometry.siege_models.push_back({static_cast<std::uint32_t>(geometry.smodels.size() - 1), animation});
					}
				}

				if (const auto* group = map_rules::find_model_group(instance))
				{
					converted.targetname = zonetool::SL_GetString(group->name.data());
				}

				converted.flags = is_sea ? target::STATIC_MODEL_NO_SHADOW : get_flags(instance);
				converted.umbraGateId = -1;
				converted.smid = static_cast<target::uint>(geometry.smodels.size() - 1);
				converted.scaledRadius = instance.placement.radius;
			}

			ZONETOOL_INFO("gfxworld \"%s\": %zu static models from %zu xmodels, %u without an xmodel", xhash_name(asset->name).data(),
				geometry.smodels.size(), models.size(), missing);
		}

		spline::vertex place_vertex(const target::GfxPackedPlacement& placement, const spline::vertex& source)
		{
			spline::vertex result{};
			for (auto i = 0; i < 3; i++)
			{
				result.position[i] = placement.origin[i];
				for (auto axis = 0; axis < 3; axis++)
				{
					result.position[i] += source.position[axis] * placement.axis[axis][i] * placement.scale;
					result.normal[i] += source.normal[axis] * placement.axis[axis][i];
					result.tangent[i] += source.tangent[axis] * placement.axis[axis][i];
				}
			}

			return result;
		}

		void add_world_models(const Districts* asset, const GfxWorld* source, world_geometry& geometry, const std::string& map_name, utils::memory::allocator& allocator)
		{
			struct surface_group
			{
				std::vector<std::array<float, 3>> positions;
				std::vector<GfxWorldVertex> vertices;
				std::vector<std::uint16_t> indices;
			};

			const auto cell_size = 1024.0f;
			const auto detail_distance = 4096.0f;
			std::map<std::tuple<const Material*, int, int>, std::vector<surface_group>> groups;
			std::map<std::pair<const XModel*, bool>, std::vector<xmodel::model_surface>> models;
			auto placed = 0u, water = 0u, baked = 0u, skipped = 0u;
			for (const auto& instance : map_rules::read_static_models(asset))
			{
				const auto is_spline = instance.deformation_index != 0xFFFFFFFF;
				if (!is_spline && is_grouped(source, instance))
				{
					continue;
				}

				const float center[2]{(instance.placement.mins[0] + instance.placement.maxs[0]) * 0.5f, (instance.placement.mins[1] + instance.placement.maxs[1]) * 0.5f};
				const auto is_baked = geometry.baked_models.contains(instance.index);
				const auto far_away = is_baked || std::max(std::abs(center[0]), std::abs(center[1])) > detail_distance;
				const auto* model = find_instance_model(source, instance);
				if (!is_spline && !is_baked && !xmodel::is_water(model)) // only a world surface draws behind the resolved scene
				{
					continue;
				}

				const auto [found, added] = models.try_emplace({model, far_away});
				if (added && model)
				{
					found->second = xmodel::read_surfaces(model, far_away);
				}

				const spline::deformer deformer(source, is_spline ? spline::find_model(source, instance.deformation_index) : nullptr);
				if ((is_spline && !deformer) || found->second.empty())
				{
					skipped++;
					continue;
				}

				target::GfxPackedPlacement placement{};
				set_placement(placement, instance.placement);
				(is_spline ? placed : is_baked ? baked : water)++;
				for (const auto& surface : found->second)
				{
					auto& parts = groups[{surface.material, static_cast<int>(std::floor(center[0] / cell_size)), static_cast<int>(std::floor(center[1] / cell_size))}];
					if (parts.empty() || parts.back().vertices.size() + surface.vertices.size() > 0xFFFF || parts.back().indices.size() + surface.indices.size() > 0xFFFF * 3)
					{
						parts.emplace_back();
					}

					auto& group = parts.back();
					const auto first = static_cast<std::uint16_t>(group.vertices.size());
					const auto color_mask = material::has_unused_colors(surface.material, "wc/") ? 0xFFFFFFu : 0u;
					const auto layers = material::read_wave_layers(surface.material);
					for (auto v = 0u; v < surface.vertices.size(); v++)
					{
						const auto& vertex = surface.vertices[v];
						const spline::vertex rest{surface.positions[v], xmodel::unpack_unit(vertex.normal), xmodel::unpack_unit(vertex.tangent)};
						const auto deformed = is_spline ? deformer.apply(rest) : place_vertex(placement, rest);
						auto& converted = group.vertices.emplace_back();
						converted.color = vertex.color | color_mask;
						converted.texCoord[0] = DirectX::PackedVector::XMConvertHalfToFloat(vertex.texCoord[0]);
						converted.texCoord[1] = DirectX::PackedVector::XMConvertHalfToFloat(vertex.texCoord[1]);
						converted.normal = xmodel::pack_unit(deformed.normal) | (vertex.normal & 0xC0000000);
						converted.tangent = xmodel::pack_unit(deformed.tangent) | (vertex.tangent & 0xC0000000);
						if (layers)
						{
							converted.texCoord[0] = deformed.position[0] * layers->coarse[0];
							converted.texCoord[1] = deformed.position[1] * layers->coarse[1];
							converted.tangent = xmodel::pack_unit({std::copysign(1.0f, layers->coarse[0]), 0.0f, 0.0f}) | (layers->coarse[0] * layers->coarse[1] > 0.0f ? 0xC0000000 : 0u);
						}

						group.positions.push_back(deformed.position);
					}

					for (const auto index : surface.indices)
					{
						group.indices.push_back(static_cast<std::uint16_t>(first + index));
					}
				}
			}

			std::unordered_map<const Material*, target::Material*> materials;
			std::array<std::vector<target::GfxSurface>, 4> surfaces;
			std::vector<target::GfxSurface> water_surfaces;
			for (const auto& [key, parts] : groups)
			{
				const auto* source_material = std::get<0>(key);
				auto& converted_material = materials[source_material];
				if (!converted_material)
				{
					converted_material = allocator.allocate<target::Material>();
					converted_material->info.name = allocator.duplicate_string(material::dump_world(source_material));
				}

				const auto list = material::get_world_list(source_material);
				for (const auto& group : parts)
				{
					float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX}, maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (const auto& position : group.positions)
					{
						expand_bounds(mins, maxs, position.data());
					}

					auto world_area = 0.0, uv_area = 0.0;
					for (auto i = 0u; i + 2 < group.indices.size(); i += 3)
					{
						const auto a = group.indices[i], b = group.indices[i + 1], c = group.indices[i + 2];
						world_area += triangle_area(group.positions[a].data(), group.positions[b].data(), group.positions[c].data(), 3);
						uv_area += triangle_area(group.vertices[a].texCoord, group.vertices[b].texCoord, group.vertices[c].texCoord, 2);
					}

					const auto base_vertex = source->vertexData.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
					const auto base_index = source->vertexData.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
					geometry.extra_positions.insert(geometry.extra_positions.end(), group.positions.begin(), group.positions.end());
					geometry.extra_vertices.insert(geometry.extra_vertices.end(), group.vertices.begin(), group.vertices.end());
					geometry.extra_indices.insert(geometry.extra_indices.end(), group.indices.begin(), group.indices.end());
					(list == material::world_list::water ? water_surfaces : surfaces[get_list_order(list)]).emplace_back(make_surface(base_vertex, group.vertices.size(), base_index, group.indices.size(), mins, maxs,
						world_area > 0.0 ? static_cast<float>(uv_area / world_area) : 0.0f, converted_material, list)).decalSort = material::get_decal_sort(source_material);
				}
			}

			for (auto order = 0; order < 4; order++)
			{
				insert_surfaces(geometry, order, surfaces[order]);
			}

			insert_surfaces(geometry, get_list_order(material::world_list::water), water_surfaces);
			ZONETOOL_INFO("gfxworld \"%s\": %u spline models, %u water models and %u far models in %zu surfaces, %zu materials, %u without a mesh or a spline", map_name.data(), placed, water, baked,
				surfaces[0].size() + surfaces[1].size() + surfaces[2].size() + surfaces[3].size() + water_surfaces.size(), materials.size(), skipped);
		}

		class model_placer
		{
		public:
			model_placer(world_geometry& geometry, utils::memory::allocator& allocator) : geometry(geometry), allocator(allocator)
			{
			}

			bool place(const XModel* model, const StaticModelPlacement& placement, material::override_list overrides = {});
			bool place_groups(const clutter::plant_groups& plants, std::uint32_t group_size);
			void place_attachments(const XModel* model, const StaticModelPlacement& placement, material::override_list overrides = {});
			void place_group(const GfxWorld* source, const EntityList* entities, std::span<const zonetool::t9::static_model_instance* const> members);

			std::uint32_t attachment_count = 0;
			std::uint32_t listed_count = 0;
			std::map<std::string, std::vector<std::array<float, 3>>> listed_models; // the origins of the models that T9 lists itself and of their placed parts
			bool lists_parts = true;

		private:
			bool is_listed(const XModel* model, const StaticModelPlacement& placement) const;
			world_geometry& geometry;
			utils::memory::allocator& allocator;
			std::map<std::pair<const XModel*, std::uint32_t>, std::pair<target::XModel*, std::array<float, 6>>> models; // by model and posed group

			bool place_one(const XModel* model, const StaticModelPlacement& placement, const xmodel::model_pose& pose = {}, std::uint32_t group = 0);
			void add(target::XModel* model, const StaticModelPlacement& placement, std::span<const StaticModelPlacement> boxes, const std::array<float, 6>& bounds);
		};

		std::array<float, 6> get_model_bounds(const XModel* model, const xmodel::model_pose& pose)
		{
			std::array<float, 6> bounds{FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX};
			xmodel::for_each_triangle(model, [&](const float* a, const float* b, const float* c, const xmodel::triangle_uvs&, const Material*)
			{
				for (const auto* point : {a, b, c})
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						bounds[axis] = std::min(bounds[axis], point[axis]);
						bounds[axis + 3] = std::max(bounds[axis + 3], point[axis]);
					}
				}
			}, pose);

			return bounds;
		}

		bool model_placer::is_listed(const XModel* model, const StaticModelPlacement& placement) const
		{
			const auto found = this->listed_models.find(xhash_name(model->name));
			return found != this->listed_models.end() && std::ranges::any_of(found->second, [&](const std::array<float, 3>& origin)
			{
				return std::hypot(origin[0] - placement.origin[0], origin[1] - placement.origin[1], origin[2] - placement.origin[2]) < 0.1f;
			});
		}

		void model_placer::place_attachments(const XModel* model, const StaticModelPlacement& placement, const material::override_list overrides)
		{
			for (const auto& attachment : xmodel::find_attachments(model))
			{
				const auto child = placed_models::place_child(placement, DirectX::XMLoadFloat4(&attachment.rotation), attachment.origin.data());
				if (this->is_listed(attachment.model, child))
				{
					this->listed_count++;
					this->place_attachments(attachment.model, child, overrides);
					continue;
				}

				if (this->lists_parts)
				{
					this->listed_models[xhash_name(attachment.model->name)].push_back({child.origin[0], child.origin[1], child.origin[2]});
				}

				this->attachment_count += this->place(attachment.model, child, overrides);
			}
		}

		bool model_placer::place(const XModel* model, const StaticModelPlacement& placement, const material::override_list overrides)
		{
			model = xmodel::apply_overrides(xmodel::find_loaded_model(model), overrides);
			this->place_attachments(model, placement, overrides);
			return this->place_one(model, placement);
		}

		void model_placer::place_group(const GfxWorld* source, const EntityList* entities, const std::span<const zonetool::t9::static_model_instance* const> members)
		{
			struct group_part
			{
				xmodel::attached_model attachment;
				bool is_placed = false;
			};

			std::vector<group_part> parts;
			std::vector<const XModel*> member_models;
			const zonetool::t9::static_model_instance* root = members.front();
			for (const auto* member : members)
			{
				const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(member->model)));
				if (model)
				{
					member_models.push_back(model);
				}

				const auto attachments = model ? xmodel::find_attachments(model) : std::vector<xmodel::attached_model>{};
				if (attachments.size() > parts.size())
				{
					root = member;
					parts.clear();
					std::ranges::transform(attachments, std::back_inserter(parts), [](const xmodel::attached_model& attachment) { return group_part{attachment}; });
				}
			}

			const auto turns = xmodel::find_turned_bones(member_models, mapents::find_bone_turns(entities, root->placement.origin));
			const auto* root_model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(root->model)));
			const auto pose = turns.empty() || !root_model ? xmodel::model_pose{} : xmodel::make_pose(root_model, turns);
			const auto get_distance = [](const zonetool::t9::static_model_instance& member, const StaticModelPlacement& placement, const std::array<float, 6>& bounds)
			{
				const float middle[3]{(bounds[0] + bounds[3]) * 0.5f, (bounds[1] + bounds[4]) * 0.5f, (bounds[2] + bounds[5]) * 0.5f};
				const auto center = placed_models::place_child(placement, DirectX::XMQuaternionIdentity(), middle);
				const auto& expected = member.placement;
				return std::hypot(center.origin[0] - (expected.mins[0] + expected.maxs[0]) * 0.5f, center.origin[1] - (expected.mins[1] + expected.maxs[1]) * 0.5f,
					center.origin[2] - (expected.mins[2] + expected.maxs[2]) * 0.5f);
			};

			for (const auto* member : members)
			{
				const auto* model = find_instance_model(source, *member);
				if (!model)
				{
					continue;
				}

				const auto bounds = get_model_bounds(model, {});
				auto placement = member->placement;
				auto distance = get_distance(*member, placement, bounds);
				group_part* found = nullptr;
				for (auto& part : parts) // T9 lists a part at the origin of the vehicle, only its bounds show the tag
				{
					if (part.is_placed || xhash_name(part.attachment.model->name) != xhash_name(member->model))
					{
						continue;
					}

					const auto child = placed_models::place_child(root->placement, DirectX::XMLoadFloat4(&part.attachment.rotation), part.attachment.origin.data());
					if (const auto child_distance = get_distance(*member, child, bounds); child_distance < distance)
					{
						distance = child_distance;
						placement = child;
						found = &part;
					}
				}

				auto part_pose = pose;
				if (found)
				{
					found->is_placed = true;
					const auto turn = pose.find(found->attachment.tag);
					if (turn != pose.end())
					{
						const auto rotation = DirectX::XMLoadFloat4(&turn->second.rotation);
						const auto& origin = found->attachment.origin;
						DirectX::XMFLOAT3 moved{};
						DirectX::XMStoreFloat3(&moved, DirectX::XMVectorAdd(DirectX::XMVector3Rotate(DirectX::XMVectorSet(origin[0], origin[1], origin[2], 0.0f), rotation),
							DirectX::XMLoadFloat3(&turn->second.origin)));
						placement = placed_models::place_child(root->placement, DirectX::XMQuaternionMultiply(DirectX::XMLoadFloat4(&found->attachment.rotation), rotation), &moved.x);
						part_pose.clear();
					}
				}

				if (!xmodel::follows_pose(model, part_pose))
				{
					part_pose.clear();
				}

				if (this->place_one(model, placement, part_pose, part_pose.empty() ? 0 : member->group))
				{
					this->geometry.smodels.back().flags = get_flags(*member);
					if (const auto* group = map_rules::find_model_group(*member))
					{
						this->geometry.smodels.back().targetname = zonetool::SL_GetString(group->name.data());
					}
				}
			}
		}

		bool model_placer::place_one(const XModel* model, const StaticModelPlacement& placement, const xmodel::model_pose& pose, const std::uint32_t group)
		{
			auto [found, inserted] = this->models.try_emplace({model, group});
			const auto name = group ? std::format("{}_pose{}", xhash_name(model->name), group) : xhash_name(model->name);
			if (inserted && (group ? xmodel::dump_posed(model, name, pose) : xmodel::dump(model)))
			{
				if (const auto bounds = get_model_bounds(model, pose); bounds[0] <= bounds[3])
				{
					found->second.first = this->allocator.allocate<target::XModel>();
					found->second.first->name = this->allocator.duplicate_string(name);
					found->second.second = bounds;
				}
			}

			if (!found->second.first)
			{
				return false;
			}

			this->add(found->second.first, placement, {&placement, 1}, found->second.second);
			return true;
		}

		bool model_placer::place_groups(const clutter::plant_groups& plants, const std::uint32_t group_size)
		{
			const auto least_cull_radii = 10.0f; // BO3 hides a model at more radii than this (sub_142358DB0)
			const auto bounds = get_model_bounds(plants.model, {});
			const auto plant_radius = std::hypot(bounds[3] - bounds[0], bounds[4] - bounds[1], bounds[5] - bounds[2]) * 0.5f;
			struct placed_group
			{
				StaticModelPlacement placement;
				float radius;
				float extent;
			};

			std::vector<placed_group> groups;
			std::vector<float> cull_scales;
			for (const auto& members : plants.groups)
			{
				auto& group = groups.emplace_back();
				group.placement.quat[3] = 1.0f;
				group.placement.scale = std::ranges::max(members, {}, &StaticModelPlacement::scale).scale;
				for (const auto& plant : members)
				{
					std::ranges::transform(group.placement.origin, plant.origin, group.placement.origin, [&](const float sum, const float value) { return sum + value / static_cast<float>(members.size()); });
				}

				const auto* origin = group.placement.origin;
				for (const auto& plant : members)
				{
					group.extent = std::max(group.extent, std::hypot(plant.origin[0] - origin[0], plant.origin[1] - origin[1], plant.origin[2] - origin[2]));
				}

				group.radius = plant_radius * group.placement.scale;
				cull_scales.push_back((group.radius + group.extent) / (group.radius + group.extent / least_cull_radii));
			}

			std::ranges::nth_element(cull_scales, cull_scales.begin() + static_cast<std::ptrdiff_t>(cull_scales.size() / 2));
			const auto cull_scale = cull_scales[cull_scales.size() / 2];
			const auto name = std::format("{}_x{}", xhash_name(plants.model->name), group_size);
			if (!xmodel::dump_repeated(plants.model, name, group_size, cull_scale))
			{
				return false;
			}

			auto* model = this->allocator.allocate<target::XModel>();
			model->name = this->allocator.duplicate_string(name);
			for (auto i = 0u; i < groups.size(); i++)
			{
				const auto& [placement, radius, extent] = groups[i];
				this->add(model, placement, plants.groups[i], bounds);
				auto& converted = this->geometry.smodels.back();
				converted.scaledRadius = std::max(radius + extent, cull_scale * (radius + extent / least_cull_radii));
				converted.numPosedBones = group_size;
				converted.posedBones = this->allocator.allocate_array<target::GfxStaticModelBone>(group_size);
				for (auto bone = 0u; bone < group_size; bone++)
				{
					auto& matrix = converted.posedBones[bone];
					if (bone >= plants.groups[i].size())
					{
						continue;
					}

					const auto& plant = plants.groups[i][bone];
					target::GfxPackedPlacement placed{};
					set_placement(placed, plant);
					for (auto row = 0; row < 3; row++)
					{
						for (auto column = 0; column < 3; column++)
						{
							matrix.m[row][column] = placed.axis[column][row] * plant.scale / placement.scale;
						}

						matrix.m[row][3] = (plant.origin[row] - placement.origin[row]) / placement.scale;
					}
				}
			}

			return true;
		}

		void model_placer::add(target::XModel* model, const StaticModelPlacement& placement, const std::span<const StaticModelPlacement> boxes, const std::array<float, 6>& bounds)
		{
			auto& converted = this->geometry.smodels.emplace_back();
			set_placement(converted.placement, placement);
			std::ranges::fill(converted.mins, FLT_MAX);
			std::ranges::fill(converted.maxs, -FLT_MAX);
			for (const auto& box : boxes)
			{
				target::GfxPackedPlacement placed{};
				set_placement(placed, box);
				for (auto corner = 0; corner < 8; corner++)
				{
					const float local[3] = {bounds[corner & 1 ? 3 : 0], bounds[corner & 2 ? 4 : 1], bounds[corner & 4 ? 5 : 2]};
					float world[3]{};
					for (auto axis = 0; axis < 3; axis++)
					{
						world[axis] = placed.origin[axis];
						for (auto k = 0; k < 3; k++)
						{
							world[axis] += placed.scale * placed.axis[k][axis] * local[k];
						}
					}

					expand_bounds(converted.mins, converted.maxs, world);
				}
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				converted.center[axis] = (converted.mins[axis] + converted.maxs[axis]) * 0.5f;
			}

			expand_bounds(this->geometry.mins, this->geometry.maxs, converted.mins);
			expand_bounds(this->geometry.mins, this->geometry.maxs, converted.maxs);
			converted.model = model;
			converted.flags = 4;
			converted.umbraGateId = -1;
			converted.smid = static_cast<target::uint>(this->geometry.smodels.size() - 1);
			const float half[3] = {(converted.maxs[0] - converted.mins[0]) * 0.5f, (converted.maxs[1] - converted.mins[1]) * 0.5f,
				(converted.maxs[2] - converted.mins[2]) * 0.5f};
			converted.scaledRadius = std::sqrt(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
		}

		void add_static_brushes(const GfxWorld* source, const EntityList* entities, world_geometry& geometry, utils::memory::allocator& allocator) // TODO: BO3 brush entities, drawn as world surfaces
		{
			const auto& data = source->vertexData;
			auto added = 0u;
			for (const auto& brush : mapents::find_static_brushes(entities))
			{
				if (brush.model >= source->brushModels.count)
				{
					continue;
				}

				const auto& model = source->brushModels.values[brush.model];
				const auto rotation = placed_models::make_rotation(brush.angles.data());
				const auto rotate = [&rotation](const float* v)
				{
					std::array<float, 3> result{};
					DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3*>(result.data()), DirectX::XMVector3Rotate(DirectX::XMVectorSet(v[0], v[1], v[2], 0.0f), rotation));
					return result;
				};
				for (auto i = 0u; i < model.surfaceCount && model.startSurfIndex + i < static_cast<std::uint32_t>(source->surfaceCount); i++)
				{
					const auto& surface = source->draw.surfaces[model.startSurfIndex + i];
					const auto vertex_count = get_used_vertex_count(data, surface);
					const auto list = surface.material ? material::get_world_list(surface.material) : material::world_list::hidden;
					if (list == material::world_list::hidden || !vertex_count || vertex_count > 0xFFFF)
					{
						continue;
					}

					const auto base_vertex = data.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
					const auto base_index = data.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
					float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX}, maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (auto v = surface.baseVertex; v < surface.baseVertex + vertex_count; v++)
					{
						auto position = rotate(data.positions[v]);
						for (auto axis = 0; axis < 3; axis++)
						{
							position[axis] += brush.origin[axis];
						}

						auto vertex = data.vertices[v];
						vertex.normal = xmodel::pack_unit(rotate(xmodel::unpack_unit(vertex.normal).data())) | (vertex.normal & 0xC0000000);
						vertex.tangent = xmodel::pack_unit(rotate(xmodel::unpack_unit(vertex.tangent).data())) | (vertex.tangent & 0xC0000000);
						expand_bounds(mins, maxs, position.data());
						geometry.extra_positions.push_back(position);
						geometry.extra_vertices.push_back(vertex);
					}

					const auto* indices = data.indices + surface.baseIndex;
					geometry.extra_indices.insert(geometry.extra_indices.end(), indices, indices + surface.triCount * 3u);

					auto* converted_material = allocator.allocate<target::Material>();
					converted_material->info.name = allocator.duplicate_string(material::dump_world(surface.material));
					auto converted = make_surface(base_vertex, vertex_count, base_index, surface.triCount * 3u, mins, maxs, get_uv_density(data, surface), converted_material, list);
					converted.decalSort = geometry.decal_sorts[std::min<std::size_t>(get_decal_sort(surface), target::MAX_DECAL_SORT)];
					insert_surfaces(geometry, get_list_order(list), {converted});
					added++;
				}
			}

			auto zone_edges = 0u;
			std::map<std::string, unsigned int> not_drawn;
			for (const auto& brush : mapents::find_static_brushes(entities, true))
			{
				if (brush.model < source->brushModels.count && source->brushModels.values[brush.model].surfaceCount)
				{
					brush.is_zone_edge ? zone_edges++ : not_drawn[brush.targetname]++;
				}
			}

			ZONETOOL_INFO("gfxworld: %u surfaces of brush entities placed as world surfaces, %u T9 brush models", added, source->brushModels.count);
			ZONETOOL_INFO("gfxworld: %u T9 zone edge brushes of Domination and Hardpoint, the zone markers of the converter stand in", zone_edges);
			for (const auto& [targetname, count] : not_drawn)
			{
				ZONETOOL_WARNING("gfxworld: %u brush entities \"%s\" of single game modes are not drawn, a world surface cannot be hidden by the mode", count, targetname.data());
			}
		}

		void add_cables(const GfxWorld* source, const EntityList* entities, world_geometry& geometry, utils::memory::allocator& allocator) // TODO: BO3 ropes, drawn as world surfaces
		{
			const auto segments = 16u;
			const auto sides = 4u;
			std::vector<target::GfxSurface> surfaces;
			target::Material* material = nullptr;
			for (const auto& cable : mapents::find_cables(entities))
			{
				if (!material)
				{
					material = allocator.allocate<target::Material>();
					material->info.name = allocator.duplicate_string(material::dump_cable());
				}

				const auto base_vertex = source->vertexData.vertexCount + static_cast<unsigned int>(geometry.extra_positions.size());
				const auto base_index = source->vertexData.indexCount + static_cast<unsigned int>(geometry.extra_indices.size());
				const std::array span{cable.end[0] - cable.start[0], cable.end[1] - cable.start[1], cable.end[2] - cable.start[2]};
				const auto length = std::hypot(span[0], span[1], span[2]);
				const auto sag = length * std::min(std::sqrt(0.375f * std::max(cable.length_scale - 1.0f, 0.0f)), 0.05f); // TODO: T9 rope stiffness
				const auto along = normalize(span);
				const auto side = normalize({-span[1], span[0], 0.0f});
				float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX}, maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (auto i = 0u; i <= segments; i++)
				{
					const auto t = static_cast<float>(i) / segments;
					for (auto s = 0u; s < sides; s++)
					{
						const auto angle = DirectX::XM_2PI * static_cast<float>(s) / sides;
						const std::array normal{side[0] * std::cos(angle), side[1] * std::cos(angle), std::sin(angle)};
						std::array<float, 3> position;
						for (auto axis = 0; axis < 3; axis++)
						{
							position[axis] = cable.start[axis] + span[axis] * t + normal[axis] * cable.width * 0.5f;
						}

						position[2] -= sag * 4.0f * t * (1.0f - t);
						GfxWorldVertex vertex{};
						vertex.color = 0xFFFFFFFF;
						vertex.texCoord[0] = static_cast<float>(s) / sides;
						vertex.texCoord[1] = t;
						vertex.normal = xmodel::pack_unit(normal);
						vertex.tangent = xmodel::pack_unit(along);
						expand_bounds(mins, maxs, position.data());
						geometry.extra_positions.push_back(position);
						geometry.extra_vertices.push_back(vertex);
					}
				}

				for (auto i = 0u; i < segments; i++)
				{
					for (auto s = 0u; s < sides; s++)
					{
						const auto a = i * sides + s, b = i * sides + (s + 1) % sides;
						for (const auto index : {a, a + sides, b, b, a + sides, b + sides})
						{
							geometry.extra_indices.push_back(static_cast<std::uint16_t>(index));
						}
					}
				}

				surfaces.emplace_back(make_surface(base_vertex, (segments + 1) * sides, base_index, segments * sides * 6, mins, maxs, 1.0f, material, material::world_list::opaque));
			}

			insert_surfaces(geometry, get_list_order(material::world_list::opaque), surfaces);
			ZONETOOL_INFO("gfxworld: %zu cables placed as world surfaces", surfaces.size());
		}

		bool is_nearer_than_shadow(const target::GfxStaticModelDrawInst& model, const ComPrimaryLight& light)
		{
			const auto largest_shade = 72.0f; // TODO: a match, window frames near a lamp keep their sun shadow
			for (auto axis = 0; axis < 3; axis++)
			{
				if (model.maxs[axis] - model.mins[axis] > largest_shade || model.mins[axis] > light.origin[axis] + light.shadowNear
					|| model.maxs[axis] < light.origin[axis] - light.shadowNear)
				{
					return false;
				}
			}

			auto depth = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto low = light.origin[axis] - model.mins[axis];
				const auto high = light.origin[axis] - model.maxs[axis];
				depth += std::max(low * light.dir[axis], high * light.dir[axis]); // dir points away from the lit side
			}

			return depth <= light.shadowNear;
		}

		void remove_lamp_shade_shadows(const Districts* asset, world_geometry& geometry) // T9 cuts them off with the near plane of the shadow map, BO3 does not
		{
			const auto* lighting = comworld::find_lighting(asset);
			auto removed = 0u;
			for (auto i = 0u; lighting && lighting->primaryLights && i < lighting->primaryLightCount; i++)
			{
				const auto& light = lighting->primaryLights[i];
				for (auto& model : geometry.smodels)
				{
					if (light.coneEnabled && light.shadowMode && !(model.flags & target::STATIC_MODEL_NO_SHADOW) && is_nearer_than_shadow(model, light))
					{
						model.flags |= target::STATIC_MODEL_NO_SHADOW;
						removed++;
					}
				}
			}

			ZONETOOL_INFO("gfxworld: %u lamp shades cast no shadow", removed);
		}

		std::optional<clutter::play_area> find_play_area(const EntityList* entities, const NavMesh* navmesh)
		{
			const auto frame = mapents::find_minimap_frame(entities);
			return frame ? std::optional(clutter::play_area{{frame->mins[0], frame->mins[1]}, {frame->maxs[0], frame->maxs[1]}, navmesh::read_ground(navmesh)}) : std::nullopt;
		}

		std::vector<bool> find_unseen_models(const std::vector<target::GfxStaticModelDrawInst>& models, const clutter::play_area& area) // T9 never draws them from the ground
		{
			std::unordered_map<const target::XModel*, const XModel*> sources;
			std::vector<bool> unseen;
			for (const auto& model : models)
			{
				const auto [source, added] = sources.try_emplace(model.model, nullptr);
				if (added)
				{
					source->second = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, model.model->name));
				}

				unseen.push_back(source->second && source->second->lodThresholds[0] > 0.0f
					&& !clutter::is_in_range(source->second, model.placement.scale, clutter::get_distance(area, model.center)));
			}

			return unseen;
		}

		void limit_static_models(world_geometry& geometry, const clutter::play_area& area) // 16 bit model indices, the smallest on the screen go
		{
			const auto max_models = 0xFFFFull;
			if (geometry.smodels.size() <= max_models)
			{
				return;
			}

			const auto unseen = find_unseen_models(geometry.smodels, area);
			std::vector<float> sizes(geometry.smodels.size());
			for (auto i = 0u; i < sizes.size(); i++)
			{
				const auto& model = geometry.smodels[i];
				sizes[i] = unseen[i] ? 0.0f : model.scaledRadius / std::max(clutter::get_distance(area, model.center), 60.0f); // eye height
			}

			std::vector<std::uint32_t> order(sizes.size());
			std::iota(order.begin(), order.end(), 0u);
			std::ranges::stable_sort(order, std::ranges::greater{}, [&sizes](const std::uint32_t index) { return sizes[index]; });
			const auto largest_dropped = sizes[order[max_models]];
			const auto dropped = order.size() - max_models;
			order.resize(max_models);
			std::ranges::sort(order);

			std::vector<target::GfxStaticModelDrawInst> kept;
			std::unordered_map<std::uint32_t, std::uint32_t> new_indices;
			for (const auto index : order)
			{
				new_indices[index] = static_cast<std::uint32_t>(kept.size());
				kept.emplace_back(geometry.smodels[index]).smid = new_indices[index];
			}

			geometry.smodels = std::move(kept);
			std::erase_if(geometry.siege_models, [&new_indices](const siege::playing_model& model) { return !new_indices.contains(model.smid); });
			for (auto& model : geometry.siege_models)
			{
				model.smid = new_indices[model.smid];
			}

			ZONETOOL_WARNING("gfxworld: BO3 holds %llu static models, %zu are left out, %td of them T9 never draws from the ground of the map, the largest covers %g of its distance",
				max_models, dropped, std::min(std::ranges::count(unseen, true), static_cast<std::ptrdiff_t>(dropped)), largest_dropped);
		}

		void add_clutter(const GfxWorld* source, const TerrainRegionList* regions, const TerrainGfx* terrain, const std::optional<clutter::play_area>& area,
			const std::string& map_name, world_geometry& geometry, model_placer& placer)
		{
			const auto max_models = 0xFFFFull - 1024; // room for glass and moving brushes
			const auto plants = clutter::build(source, regions, terrain, area, map_name);
			const auto first = geometry.smodels.size();
			const auto joined = clutter::join(plants, max_models - std::min<std::size_t>(max_models, first));
			auto skipped = 0ull;
			for (const auto& plant : joined.single)
			{
				skipped += !placer.place(plant.model, plant.placement);
			}

			for (const auto& model : joined.models)
			{
				skipped += placer.place_groups(model, joined.group_size) ? 0 : model.groups.size();
			}

			if (!joined.models.empty())
			{
				ZONETOOL_INFO("gfxworld: T9 never draws %td of the %zu placed static models from the ground of the map, they are kept",
					std::ranges::count(find_unseen_models(geometry.smodels, area.value_or(clutter::play_area{})), true), geometry.smodels.size());
			}

			for (auto& model : std::span(geometry.smodels).subspan(first))
			{
				model.flags |= target::STATIC_MODEL_NO_SHADOW;
			}

			ZONETOOL_INFO("gfxworld: %zu static models with the clutter, %llu of it skipped", geometry.smodels.size(), skipped);
		}

		void build_dpvs(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(geometry.surfaces.size());
			const auto total = count + static_cast<unsigned int>(geometry.brush_surfaces.size());
			world.surfaceCount = static_cast<int>(total);

			auto& dpvs = world.dpvs;
			dpvs.smodelCount = static_cast<target::uint>(geometry.smodels.size());
			dpvs.smodelDrawInsts = copy_array(geometry.smodels.data(), geometry.smodels.size(), allocator);
			dpvs.fullyStaticModelCount = dpvs.smodelCount;
			dpvs.fullyStaticModelList = allocator.allocate_array<target::ushort>(geometry.smodels.size());
			std::iota(dpvs.fullyStaticModelList, dpvs.fullyStaticModelList + geometry.smodels.size(), static_cast<target::ushort>(0));
			dpvs.staticSurfaceCount = count;
			dpvs.gbufferSurfsBegin = 0;
			dpvs.gbufferSurfsEnd = geometry.list_end[0];
			dpvs.gbufferDecalSurfsBegin = geometry.list_end[0];
			dpvs.gbufferDecalSurfsEnd = geometry.list_end[1];
			dpvs.litForwardSurfsBegin = geometry.list_end[1];
			dpvs.litForwardSurfsEnd = geometry.list_end[2];
			dpvs.litTransSurfsBegin = geometry.list_end[2];
			dpvs.litTransSurfsEnd = geometry.list_end[3];

			dpvs.surfaces = allocator.allocate_array<target::GfxSurface>(total);
			std::ranges::copy(geometry.surfaces, dpvs.surfaces);
			std::ranges::copy(geometry.brush_surfaces, dpvs.surfaces + count);
			dpvs.sortedSurfIndex = allocator.allocate_array<target::ushort>(count);
			for (auto i = 0u; i < count; i++)
			{
				dpvs.sortedSurfIndex[i] = static_cast<target::ushort>(i);
			}

			dpvs.surfaceMaterials = allocator.allocate_array<target::GfxSortKey>(count);

			for (auto& array : dpvs.surfaceVisData)
			{
				set_vis_array(array, total, allocator);
			}

			for (auto& array : dpvs.smodelVisData)
			{
				set_vis_array(array, dpvs.smodelCount, allocator);
			}

			for (auto& array : dpvs.volDecalVisData)
			{
				set_vis_array(array, world.volumeDecalCount, allocator);
			}

			set_vis_array(dpvs.smodelVisDataCameraSaved, dpvs.smodelCount, allocator);
			set_vis_array(dpvs.surfaceVisDataCameraSaved, total, allocator);
			set_vis_array(dpvs.surfaceCastsSunShadow, total, allocator);
			set_vis_array(dpvs.surfaceCastsShadow, total, allocator);
			set_vis_array(dpvs.smodelCastsShadow, dpvs.smodelCount, allocator);
		}

		void build_stream_info(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(geometry.surfaces.size());
			auto& info = world.streamInfo;
			info.aabbTreeCount = 2;
			info.aabbTrees = allocator.allocate_array<target::GfxStreamingAabbTree>(2);
			for (auto i = 0; i < 2; i++)
			{
				auto& tree = info.aabbTrees[i];
				std::copy_n(geometry.mins, 3, tree.mins);
				std::copy_n(geometry.maxs, 3, tree.maxs);
				tree.maxStreamingDistance = 1.0e9f; // TODO: per-leaf distances, stock leaves 2.4e3..6.6e7
			}

			info.aabbTrees[0].firstChild = 1;
			info.aabbTrees[0].childCount = 1;
			const auto smodel_count = static_cast<unsigned int>(geometry.smodels.size());
			info.aabbTrees[1].smodelCount = static_cast<std::uint16_t>(smodel_count);
			info.aabbTrees[1].surfaceCount = static_cast<std::uint16_t>(count); // leaf items: smodel indices, then surface indices

			info.leafRefCount = static_cast<int>(smodel_count + count);
			info.leafRefs = allocator.allocate_array<int>(smodel_count + count);
			std::iota(info.leafRefs, info.leafRefs + smodel_count, 0);
			std::iota(info.leafRefs + smodel_count, info.leafRefs + smodel_count + count, 0);
		}

		void build_cells(const world_geometry& geometry, target::GfxWorld& world, const std::uint32_t dynent_count, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<target::ushort>(geometry.surfaces.size());
			world.cellBitsCount = 16;

			auto& planes = world.dpvsPlanes;
			planes.cellCount = 1;
			world.nodeCount = 1;
			planes.nodes = allocator.allocate<target::uint>();
			planes.nodes[0] = 1; // leaf of cell 0 (sub_141C90850)
			planes.sceneEntCellBits = allocator.allocate_array<target::uint>(0xA00 / sizeof(target::uint));
			world.cellCasterBits = allocator.allocate_array<target::uint>(1);

			world.dpvsDyn.dynEntClientCount[0] = dynent_count;
			world.sceneDynModel = allocator.allocate_array<target::GfxSceneDynModel>(dynent_count);
			const auto set_visibility = [&](target::GfxVisDynamic& visibility)
			{
				visibility.visArray[0].visDataCount = (dynent_count + 127) & ~127u;
				visibility.visArray[0].visData = allocator.allocate_array<target::visdata_t>(visibility.visArray[0].visDataCount);
			};
			std::ranges::for_each(world.dpvsDyn.dynEntVisData, set_visibility);
			set_visibility(world.dpvsDyn.umbraDynEntVisData);

			world.cells = allocator.allocate_array<target::GfxCell>(1);
			auto& cell = world.cells[0];
			std::ranges::copy(geometry.mins, cell.mins);
			std::ranges::copy(geometry.maxs, cell.maxs);
			cell.aabbTreeCount = 1;
			cell.aabbTree = allocator.allocate_array<target::GfxAabbTree>(1);
			auto& tree = cell.aabbTree[0];
			std::ranges::copy(geometry.mins, tree.mins);
			std::ranges::copy(geometry.maxs, tree.maxs);
			tree.surfaceCount = count;
			tree.smodelIndexCount = static_cast<target::ushort>(geometry.smodels.size());
			tree.smodelIndexes = allocator.allocate_array<target::StaticModelIndex>(geometry.smodels.size());
			std::iota(tree.smodelIndexes, tree.smodelIndexes + geometry.smodels.size(), static_cast<target::StaticModelIndex>(0));

			world.modelCount = static_cast<int>(geometry.brush_models.size() + 1);
			world.models = allocator.allocate_array<target::GfxBrushModel>(geometry.brush_models.size() + 1);
			auto& model = world.models[0];
			std::ranges::copy(geometry.mins, model.bounds[0]);
			std::ranges::copy(geometry.maxs, model.bounds[1]);
			model.surfaceCount = count;
			for (auto i = 0u; i < geometry.brush_models.size(); i++)
			{
				auto& brush_model = world.models[i + 1];
				brush_model = geometry.brush_models[i];
				if (brush_model.surfaceCount)
				{
					brush_model.startSurfIndex += count;
				}
			}
		}
	}

	namespace
	{
		std::uint32_t make_umbra_id(const std::uint32_t type, const std::uint32_t index)
		{
			return type << 16 | (index & 0xFFFF);
		}

		std::uint64_t get_tome_key(const utils::umbra::tome_input& input)
		{
			fingerprint key;
			key.add_value(1u); // revision
			const auto add = [&key](const auto& values)
			{
				key.add({reinterpret_cast<const char*>(values.data()), values.size() * sizeof(values[0])});
			};
			for (const auto& model : input.models)
			{
				add(model.vertices);
				add(model.indices);
			}

			add(input.objects);
			add(input.view_volumes);
			return key.value();
		}

		void build_umbra_tome(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			namespace umbra = utils::umbra;

			umbra::tome_input input{};
			input.name = world.baseName;

			umbra::scene_view_volume volume{};
			for (auto i = 0; i < 3; i++)
			{
				volume.mins[i] = geometry.mins[i] - 1024.0f;
				volume.maxs[i] = geometry.maxs[i] + 1024.0f;
			}
			input.view_volumes.push_back(volume);

			auto occluders = 0u;
			const auto* positions = reinterpret_cast<const float*>(world.draw.vd0.data);
			for (auto i = 0u; i < geometry.surfaces.size(); i++)
			{
				const auto& tris = geometry.surfaces[i].tris;
				const auto base = static_cast<unsigned int>(tris.vertexDataOffset0) / 12;

				umbra::tome_model model{};
				std::unordered_map<unsigned int, std::uint32_t> remap;
				for (auto k = 0u; k < tris.triCount * 3u; k++)
				{
					const auto index = world.draw.indices[tris.baseIndex + k];
					const auto [entry, added] = remap.try_emplace(index, static_cast<std::uint32_t>(model.vertices.size() / 3));
					if (added)
					{
						const auto* xyz = positions + (base + index) * 3;
						model.vertices.insert(model.vertices.end(), xyz, xyz + 3);
					}

					model.indices.push_back(entry->second);
				}

				input.models.emplace_back(std::move(model));

				auto flags = static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET);
				if (i < geometry.list_end[0] && !get_far_side(geometry, geometry.surfaces[i].bounds[0], geometry.surfaces[i].bounds[1]))
				{
					flags |= umbra::SCENE_OBJECT_OCCLUDER;
					occluders++;
				}

				input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), make_umbra_id(umbra_surface, i), flags});
			}

			const auto add_box = [&input](const float* mins, const float* maxs, const std::uint32_t id)
			{
				umbra::tome_model model{};
				for (auto corner = 0; corner < 8; corner++)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						model.vertices.push_back(corner & (1 << axis) ? maxs[axis] : mins[axis]);
					}
				}

				const std::uint32_t faces[12][3] = {{0, 2, 1}, {1, 2, 3}, {4, 5, 6}, {5, 7, 6}, {0, 1, 4}, {1, 5, 4}, {2, 6, 3}, {3, 6, 7}, {0, 4, 2}, {2, 4, 6}, {1, 3, 5},
					{3, 7, 5}};
				for (const auto& face : faces)
				{
					model.indices.insert(model.indices.end(), face, face + 3);
				}

				input.models.emplace_back(std::move(model));
				input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), id, static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET)});
			};

			for (auto i = 0u; i < geometry.smodels.size(); i++)
			{
				add_box(geometry.smodels[i].mins, geometry.smodels[i].maxs, make_umbra_id(umbra_static_model, i));
			}

			for (auto i = 0u; i < geometry.volume_decals.size(); i++)
			{
				const auto& decal = geometry.volume_decals[i];
				float mins[3]{};
				float maxs[3]{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto extent = std::abs(decal.localToWld[0][axis]) * decal.halfExtents[0] + std::abs(decal.localToWld[1][axis]) * decal.halfExtents[1]
						+ std::abs(decal.localToWld[2][axis]) * decal.halfExtents[2];
					mins[axis] = decal.localToWld[3][axis] - extent;
					maxs[axis] = decal.localToWld[3][axis] + extent;
				}

				add_box(mins, maxs, make_umbra_id(umbra_volume_decal, i));
			}

			umbra::tome_result result{};
			const auto log = [](const std::string& line)
			{
				ZONETOOL_INFO("umbra: %s", line.data());
			};

			const auto path = std::filesystem::path(filesystem::get_dump_path()) / "cache" / (std::string(world.baseName) + ".tome");
			const auto key = get_tome_key(input);
			if (is_dump_current(path, key))
			{
				std::ifstream file(path, std::ios::binary);
				result.data.assign(std::istreambuf_iterator<char>(file), {});
			}
			else if (umbra::generate_tome(input, result, log))
			{
				std::filesystem::create_directories(path.parent_path());
				std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(result.data.data()), static_cast<std::streamsize>(result.data.size()));
				update_dump_cache(path, key);
			}
			else
			{
				ZONETOOL_ERROR("umbra: %s", result.error.data());
				return;
			}

			const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
			ZONETOOL_INFO("umbra: tome of %zu bytes, %zu of %zu objects kept, %u occluders", result.data.size(),
				ids.size(), input.objects.size(), occluders);

			world.umbraNumTomes = 1;
			world.umbraTomes = allocator.allocate_array<target::GfxUmbraTome>(1);
			world.umbraTomes[0].tomeSize = static_cast<target::uint>(result.data.size());
			world.umbraTomes[0].tome = reinterpret_cast<target::byte16*>(allocator.allocate_array<std::uint8_t>(result.data.size()));
			std::memcpy(world.umbraTomes[0].tome, result.data.data(), result.data.size());
		}

		void add_grime_layer(target::GfxWeatherGrimeVolume& volume, const char* map_name, utils::memory::allocator& allocator) // snow or sand on the models with a break up map
		{
			const auto layer = terrain::find_grime_layer();
			if (!layer)
			{
				return;
			}

			const auto make_image = [&](const std::string& name)
			{
				auto* image = allocator.allocate<target::GfxImage>();
				image->name = allocator.duplicate_string(name);
				return image;
			};
			const auto convert_image = [&](const GfxImage* image, const target::GfxImageSemantic semantic)
			{
				return image && image::dump(image, semantic) ? make_image(xhash_name(image->name)) : nullptr;
			};

			const auto& consts = *layer->consts;
			const auto degrees = 180.0f / std::numbers::pi_v<float>;
			const auto get_pitch = [&](const float* direction) { return std::asin(std::clamp(direction[2], -1.0f, 1.0f)) * degrees; }; // sub_141CF0060
			const auto get_yaw = [&](const float* direction) { return std::atan2(direction[1], direction[0]) * degrees; };
			const auto gloss = layer->images->roughnessMap ? image::dump_gloss(layer->images->roughnessMap, {consts.weatherRoughnessRange[0], consts.weatherRoughnessRange[1]}) : std::nullopt;
			volume.weatherPitch = get_pitch(consts.weatherVector);
			volume.weatherYaw = get_yaw(consts.weatherVector);
			volume.weatherPitch2 = get_pitch(consts.weatherVector2);
			volume.weatherYaw2 = get_yaw(consts.weatherVector2);
			std::ranges::copy(consts.weatherTint, volume.weatherTint);
			std::ranges::copy(consts.weatherTint2, volume.weatherTint2);
			volume.weatherGlossMap = gloss ? make_image(*gloss) : nullptr;
			volume.weatherColorMap = convert_image(layer->images->colorMap, target::IMG_SEMANTIC_DIFFUSE_MAP);
			volume.weatherNormalMap = convert_image(layer->images->normalMap, target::IMG_SEMANTIC_NORMAL_MAP);
			ZONETOOL_INFO("gfxworld \"%s\": grime layer with the picture \"%s\"", map_name, volume.weatherColorMap ? volume.weatherColorMap->name : "");
		}

		void build_wind(const Districts* asset, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto* lighting = comworld::find_lighting(asset);
			const auto* reference = lighting && lighting->windRefCount ? lighting->windRefs[0].windDef : nullptr;
			const auto* loaded = reference ? static_cast<const WindDef*>(db_find_asset(ASSET_TYPE_WINDDEF, xhash_name(reference->name))) : nullptr;
			const auto* wind = loaded ? loaded : reference;
			if (!wind)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no T9 wind, plants do not move", world.baseName);
				return;
			}

			const auto units_per_mph = 17.6f;
			const auto sway_per_mph = 0.7f; // vegetation vertex shaders of both games
			world.weatherGrimeVolumeCount = 1;
			world.weatherGrimeVolumes = allocator.allocate<target::GfxWeatherGrimeVolume>(); // no planes: the whole map
			auto& volume = world.weatherGrimeVolumes[0];
			volume.enabled = true;
			volume.windDirection = wind->direction * 180.0f / std::numbers::pi_v<float>;
			volume.windSpeed = wind->speed / units_per_mph * sway_per_mph;
			volume.weatherTiling = 16.0f; // stock
			std::ranges::fill(volume.weatherTint, 1.0f);
			std::ranges::fill(volume.weatherTint2, 1.0f);
			add_grime_layer(volume, world.baseName, allocator);
			ZONETOOL_INFO("gfxworld \"%s\": wind %g degrees, T9 speed %g, BO3 speed %g", world.baseName, volume.windDirection, wind->speed, volume.windSpeed);
		}

		void build_settings(target::GfxWorld& world, const Districts* asset, const GfxWorld* source, const EntityList* entities, utils::memory::allocator& allocator)
		{
			world.lightingFlags = 4; // stock
			world.skyDynIntensity.factor0 = 1.0f;
			world.skyDynIntensity.factor1 = 1.0f;

			auto& fog = world.worldSpawnConfig.defaultFog; // stock, the fog volume covers the map
			fog._fogcolor[0] = fog._fogcolor[1] = fog._fogcolor[2] = 0.5f;
			fog.fogintensity = 1.0f;
			fog.halfdist = 1024.0f;
			fog.baseheight = 1.0f;
			fog.halfheight = 1.0f;
			fog.probebakeworldfogdensityscaler = 1.0f;
			fog._sunfogcolor[0] = fog._sunfogcolor[1] = fog._sunfogcolor[2] = 1.0f;
			fog.sunfogintensity = 1.0f;
			fog.sunfogouter = 45.0f;
			fog.worldfogskysize = 65000.0f;
			auto& colors = world.skyColorSets[0];
			for (auto i = 0; i < 3; i++)
			{
				colors.skyMatrix[i][i] = colors.sunMatrix[i][i] = 1.0f;
				colors.skyViewGain[i] = colors.sunViewGain[i] = 1.0f;
			}

			world.worldSpawnConfig.expEvAuto = 0x180040; // stock
			world.worldSpawnConfig.numSpotShadowSlices = 2;

			const float normals[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
			world.genericVolumeCount = 1;
			world.genericVolumes = allocator.allocate<target::GfxGenericVolume>();
			world.genericVolumes[0].planeCount = 6;
			world.genericVolumePlaneCount = 6;
			world.genericVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
			for (auto i = 0; i < 6; i++)
			{
				const auto axis = i / 2;
				const auto distance = normals[i][axis] > 0.0f ? world.maxs[axis] : -world.mins[axis];
				std::copy_n(normals[i], 3, world.genericVolumePlanes[i]);
				world.genericVolumePlanes[i][3] = -distance;
			}

			const auto get_record = [source](const unsigned int category) // light state 0 outside every volume
			{
				return source ? source->cellData.categories[category].defaultRecords[0] : std::uint16_t{0xFFFF};
			};
			const auto trim = get_record(12);
			const auto color = get_record(14);
			image::display_settings display{};
			display.bloom = &world.vbloom[0];
			display.white_balance = sun::get_white_balance(asset);
			display.trim = source && source->toneTrims.values && trim < source->toneTrims.count ? &source->toneTrims.values[trim] : nullptr;
			display.color = source && source->colorRecords.values && color < source->colorRecords.count ? &source->colorRecords.values[color] : nullptr;
			display.grade_table = get_record(13); // TODO: hint (CodLegacyClient tone.rs): categories 12 trim, 13 LUT table, 14 color record
			ZONETOOL_INFO("gfxworld \"%s\": T9 display trim %u of %u, color record %u of %u, grade table %u", world.baseName, trim, source ? source->toneTrims.count : 0, color,
				source ? source->colorRecords.count : 0, display.grade_table);
			if (const auto lut = material::dump_lut(world.baseName, mapents::find_lut_name(entities), display); !lut.empty())
			{
				auto* material = allocator.allocate<target::Material>();
				material->info.name = allocator.duplicate_string(lut);
				world.lutMaterial = material;
			}

			std::fill_n(&world.vbloom[1], 3, world.vbloom[0]);

			world.draw.cookieArray = image::dump_cookie_array(allocator);
			world.draw.cookieCount = world.draw.cookieArray->depth;
			if (source && source->volumeDecalRevealTexture && image::dump(source->volumeDecalRevealTexture))
			{
				auto* reveal = allocator.allocate<target::GfxImage>();
				reveal->name = allocator.duplicate_string(xhash_name(source->volumeDecalRevealTexture->name));
				world.volumeDecalRevealTexture = reveal;
			}
			else
			{
				world.volumeDecalRevealTexture = image::dump_blank("vdReveal", DXGI_FORMAT_R8_UNORM, 128, 8, allocator); // read without a null check, stock name
			}

			const auto* stock = material::find_stock_world();
			if (!stock || !stock->lensPackData)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no stock BO3 map to read the camera lens table from", world.baseName);
				return;
			}

			world.lensPackCount = stock->lensPackCount; // engine lens table, the same in every stock map
			world.lensPackData = copy_array(stock->lensPackData, stock->lensPackCount, allocator);
		}
	}

	const GfxWorld* find_world(const Districts* asset)
	{
		if (!asset || !asset->world)
		{
			return nullptr;
		}

		const auto* loaded = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(asset->world->name)));
		return loaded ? loaded : asset->world;
	}

	std::uint32_t get_surface_count(const GfxWorld* world)
	{
		return world->brushModels.count ? world->brushModels.values[0].surfaceCount : static_cast<std::uint32_t>(world->surfaceCount);
	}

	void dump(const Districts* asset, const std::string& map_name, const unsigned int light_count, const TerrainRegionList* terrain, const TerrainGfx* terrain_gfx, const ClipMap* clip_map,
		const EntityList* entities, const NavMesh* navmesh, const std::vector<glasses::pane>& panes, const std::vector<const ClipMapMesh*>& brush_meshes)
	{
		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);
		const auto* source = find_world(asset);
		if (!source)
		{
			ZONETOOL_ERROR("gfxworld \"%s\": no T9 world", map_name.data());
			return;
		}

		utils::memory::allocator allocator;
		auto* world = allocator.allocate<target::GfxWorld>();
		world->name = allocator.duplicate_string(world_name);
		world->baseName = allocator.duplicate_string(map_name);

		auto geometry = build_surfaces(source, allocator);
		add_terrain(source, terrain, terrain_gfx, geometry, map_name, allocator);
		const auto area = find_play_area(entities, navmesh);
		geometry.baked_models = find_baked_models(asset, source, area.value_or(clutter::play_area{}));
		build_static_models(asset, source, geometry, allocator);
		add_world_models(asset, source, geometry, map_name, allocator);
		add_static_brushes(source, entities, geometry, allocator);
		add_cables(source, entities, geometry, allocator);
		model_placer placer(geometry, allocator);
		const auto instances = map_rules::read_static_models(asset);
		for (const auto& instance : instances)
		{
			if (instance.deformation_index == 0xFFFFFFFF)
			{
				placer.listed_models[xhash_name(instance.model)].push_back({instance.placement.origin[0], instance.placement.origin[1], instance.placement.origin[2]});
			}
		}

		std::map<std::uint32_t, std::vector<const zonetool::t9::static_model_instance*>> groups;
		for (const auto& instance : instances)
		{
			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model)));
			if (instance.deformation_index == 0xFFFFFFFF && is_grouped(source, instance))
			{
				groups[instance.group].emplace_back(&instance);
			}
			else if (model && instance.deformation_index == 0xFFFFFFFF)
			{
				placer.place_attachments(model, instance.placement, material::get_overrides(source, instance.material_override));
			}
		}

		placer.lists_parts = false; // a scene can hold the same model twice
		for (const auto& [_, members] : groups)
		{
			placer.place_group(source, entities, members);
		}

		for (const auto& models : {placed_models::find_vehicles(entities, false), placed_models::find_scene_props(entities)})
		{
			for (const auto& placed : models)
			{
				placer.place(placed.model, placed.placement);
			}
		}

		add_clutter(source, terrain, terrain_gfx, area, map_name, geometry, placer);
		limit_static_models(geometry, area.value_or(clutter::play_area{}));
		remove_lamp_shade_shadows(asset, geometry);
		ZONETOOL_INFO("gfxworld: %u model attachments placed as static models, %u are listed by the map itself", placer.attachment_count, placer.listed_count);
		if (get_native_collision().build)
		{
			add_brush_entity_models(brush_meshes, geometry);
			add_glass_models(source, panes, geometry, allocator);
		}
		else
		{
			add_glass_models(source, panes, geometry, allocator);
			add_brush_entity_models(brush_meshes, geometry);
		}

		add_volume_decals(source, geometry, map_name, allocator);
		add_ground_decals(source, geometry, allocator);
		world->volumeDecalCount = static_cast<unsigned int>(geometry.volume_decals.size());
		world->volumeDecals = copy_array(geometry.volume_decals.data(), geometry.volume_decals.size(), allocator);
		build_draw(source, geometry, *world, allocator);
		build_dpvs(geometry, *world, allocator);
		siege::build(geometry.siege_models, *world, allocator);
		build_cells(geometry, *world, dynents::count(clip_map), allocator);
		build_stream_info(geometry, *world, allocator);
		build_umbra_tome(geometry, *world, allocator);
		std::ranges::copy(geometry.mins, world->mins);
		std::ranges::copy(geometry.maxs, world->maxs);
		sun::build(asset, source, terrain, map_name, light_count, entities, *world, allocator);
		build_settings(*world, asset, source, entities, allocator);
		build_wind(asset, *world, allocator);

		write_asset(target::ASSET_TYPE_GFXWORLD, world, world_name);
	}
}
