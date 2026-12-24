#include <std_include.hpp>
#include "../include.hpp"
#include "gfxworld.hpp"

#include "../map_common.hpp"
#include "comworld.hpp"
#include "probe_lighting.hpp"
#include "world_material.hpp"
#include "material_texture.hpp"
#include "volume_decals.hpp"
#include "water_layers.hpp"
#include "world_lightmap.hpp"
#include "reflection_probes.hpp"
#include "world_lights.hpp"
#include "world_lightgrid.hpp"
#include "world_sky.hpp"
#include "gfximage.hpp"
#include "xmodel.hpp"
#include "xmodel_mesh.hpp"
#include "static_model_clusters.hpp"
#include "../map_entities.hpp"

#include <iw7/assets/gfximage.hpp>
#include <iw7/assets/gfxworld.hpp>

#include <iw7/assets/gfxworld_tr.hpp>
#include <utils/umbra/tome.hpp>

#include <array>
#include <numeric>
#include <unordered_map>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace gfxworld
		{
			namespace
			{
				utils::memory::allocator persistent_allocator;

				constexpr auto t7_position_stride = 12u;
				constexpr auto t7_attribute_stride = 20u;
				constexpr auto t7_aabb_node_size = 48u;

				constexpr unsigned int sort_key_lit_decal = 7;
				constexpr unsigned int sort_key_effect_decal = 14;
				constexpr unsigned int sort_key_top_decal = 17;
				constexpr unsigned int sort_key_effect_auto = 35;
				constexpr unsigned int sort_key_distortion = 24;
				constexpr unsigned int sort_key_effect_distortion = 36;
				constexpr unsigned int sort_key_2d = 41;
				constexpr unsigned int sort_key_opaque_begin = 1;
				constexpr unsigned int sort_key_opaque_end = 6;
				constexpr unsigned int sort_key_decal_begin = 7;
				constexpr unsigned int sort_key_decal_end = 17;
				constexpr unsigned int sort_key_trans_begin = 18;
				constexpr unsigned int sort_key_trans_end = 34;
				constexpr unsigned int sort_key_emissive_begin = 35;
				constexpr unsigned int sort_key_emissive_end = 40;

				constexpr unsigned char no_lightmap = 31;

				constexpr unsigned short t7_smodel_no_shadow = 0x1;

				float umbra_smallest_hole = 0.0f;

				std::vector<play_area> umbra_play_areas;

				float t7_unit_component(const std::uint32_t k)
				{
					return (static_cast<float>(k) - 512.0f) / 511.0f;
				}

				void t7_unpack_unit(const std::uint32_t packed, float* out)
				{
					out[0] = t7_unit_component(packed & 0x3FF);
					out[1] = t7_unit_component((packed >> 10) & 0x3FF);
					out[2] = t7_unit_component((packed >> 20) & 0x3FF);
				}

				std::uint32_t iw7_unit_component(const float v)
				{
					const auto clamped = std::clamp(v, -1.0f, 1.0f);
					return static_cast<std::uint32_t>(std::floor((clamped + 1.0f) * 0.5f * 1023.0f + 0.5f));
				}

				std::uint32_t iw7_pack_unit(const float* v, const std::uint32_t alpha_bits)
				{
					return iw7_unit_component(v[0]) | (iw7_unit_component(v[1]) << 10)
						| (iw7_unit_component(v[2]) << 20) | ((alpha_bits & 3) << 30);
				}

				void normalize(float* v)
				{
					const auto len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
					if (len > 0.0f)
					{
						v[0] /= len;
						v[1] /= len;
						v[2] /= len;
					}
				}

				std::uint8_t convert_vertex_color(const std::uint8_t c)
				{
					static const auto table = []()
					{
						std::array<std::uint8_t, 256> t{};
						for (auto i = 0; i < 256; i++)
						{
							const auto v = std::pow(static_cast<double>(i) / 255.0, 1.1);
							t[i] = static_cast<std::uint8_t>(std::clamp(std::lround(v * 255.0), 0l, 255l));
						}
						return t;
					}();
					return table[c];
				}

				void convert_vertex(const std::uint8_t* position, const std::uint8_t* attributes,
					zonetool::iw7::GfxWorldVertex& dst)
				{
					std::memcpy(dst.xyz, position, sizeof(float) * 3);

					dst.color.array[0] = convert_vertex_color(attributes[0]);
					dst.color.array[1] = convert_vertex_color(attributes[1]);
					dst.color.array[2] = convert_vertex_color(attributes[2]);
					dst.color.array[3] = attributes[3];

					std::memcpy(dst.texCoord, attributes + 4, sizeof(float) * 2);
					dst.lmapCoord[0] = 0.0f;
					dst.lmapCoord[1] = 0.0f;

					std::uint32_t normal_packed, tangent_packed;
					std::memcpy(&normal_packed, attributes + 12, sizeof(normal_packed));
					std::memcpy(&tangent_packed, attributes + 16, sizeof(tangent_packed));

					float normal[3], tangent[3];
					t7_unpack_unit(normal_packed, normal);
					t7_unpack_unit(tangent_packed, tangent);
					normalize(normal);
					normalize(tangent);

					const auto t7_sign_bits = tangent_packed >> 30;
					const auto sign = t7_sign_bits * 2.0f / 3.0f - 1.0f;

					dst.normal.packed = iw7_pack_unit(normal, 3);
					dst.tangent.packed = iw7_pack_unit(tangent, sign > 0.0f ? 0 : 3);
					dst.binormalSign = sign > 0.0f ? 1.0f : -1.0f;
				}

				const float* t7_position(const GfxWorld* asset, const unsigned int vertex)
				{
					return reinterpret_cast<const float*>(asset->draw.vd0.data + vertex * t7_position_stride);
				}

				void set_bounds(zonetool::iw7::Bounds& bounds, const float* mins, const float* maxs)
				{
					for (auto c = 0; c < 3; c++)
					{
						bounds.midPoint[c] = (mins[c] + maxs[c]) * 0.5f;
						bounds.halfSize[c] = (maxs[c] - mins[c]) * 0.5f;
					}
				}

				void convert_planes_and_nodes(const GfxWorld* asset, zonetool::iw7::GfxWorld* world,
					utils::memory::allocator& allocator)
				{
					const auto cell_count = static_cast<unsigned int>(asset->dpvsPlanes.cellCount);
					const auto node_count = static_cast<unsigned int>(asset->nodeCount);
					const auto* nodes = asset->dpvsPlanes.nodes;

					std::vector<char> visited(node_count, 0);
					std::vector<unsigned int> internal;
					std::set<unsigned int> used_planes;

					std::vector<unsigned int> pending{ 0 };
					while (!pending.empty())
					{
						const auto i = pending.back();
						pending.pop_back();
						if (i >= node_count || visited[i])
						{
							ZONETOOL_FATAL("gfxworld: BSP node %u is out of range or reached twice (%u entries)", i, node_count);
						}
						visited[i] = 1;

						if (nodes[i] >= cell_count + 1)
						{
							if (i + 1 >= node_count)
							{
								ZONETOOL_FATAL("gfxworld: BSP node %u has no child offset", i);
							}
							visited[i + 1] = 1;
							internal.push_back(i);
							used_planes.insert(nodes[i] - (cell_count + 1));
							pending.push_back(i + 2);
							pending.push_back(i + nodes[i + 1]);
						}
					}

					for (auto i = 0u; i < node_count; i++)
					{
						if (!visited[i])
						{
							ZONETOOL_FATAL("gfxworld: BSP node entry %u is never reached", i);
						}
					}

					std::unordered_map<unsigned int, unsigned int> plane_remap;
					world->planeCount = static_cast<int>(used_planes.size());
					world->dpvsPlanes.planes = allocator.allocate_array<zonetool::iw7::cplane_s>(used_planes.size());
					for (const auto plane : used_planes)
					{
						if (plane >= static_cast<unsigned int>(asset->planeCount))
						{
							ZONETOOL_FATAL("gfxworld: BSP references plane %u of %d", plane, asset->planeCount);
						}

						const auto index = static_cast<unsigned int>(plane_remap.size());
						plane_remap[plane] = index;

						const auto& src = asset->dpvsPlanes.planes[plane];
						auto& dst = world->dpvsPlanes.planes[index];
						std::memcpy(dst.normal, src.normal, sizeof(dst.normal));
						dst.dist = src.dist;
						dst.type = src.type;
						std::memset(dst.pad, 0, sizeof(dst.pad));
					}

					world->nodeCount = static_cast<int>(node_count);
					world->dpvsPlanes.nodes = allocator.allocate_array<unsigned short>(node_count);
					for (auto i = 0u; i < node_count; i++)
					{
						world->dpvsPlanes.nodes[i] = nodes[i] == 0 ? 0 : 1;
					}
					for (const auto i : internal)
					{
						const auto value = plane_remap[nodes[i] - (cell_count + 1)] + 2;
						const auto offset = nodes[i + 1];
						if (value > 0xFFFF || offset > 0xFFFF)
						{
							ZONETOOL_FATAL("gfxworld: BSP node %u does not fit IW7's 16-bit nodes (%u, %u)", i, value, offset);
						}
						world->dpvsPlanes.nodes[i] = static_cast<unsigned short>(value);
						world->dpvsPlanes.nodes[i + 1] = static_cast<unsigned short>(offset);
					}

					world->dpvsPlanes.cellCount = 1;
					world->dpvsPlanes.sceneEntCellBits = nullptr;

					ZONETOOL_INFO("gfxworld: visibility BSP %u entries (%zu planes used of %d), %u BO3 cells merged into one",
						node_count, used_planes.size(), asset->planeCount, cell_count);
				}

				void convert_aabb_node(const GfxAabbTree& src, zonetool::iw7::GfxAabbTree& dst, const int child_delta,
					utils::memory::allocator& allocator)
				{
					set_bounds(dst.bounds, src.mins, src.maxs);
					dst.childCount = src.childCount;
					dst.surfaceCount = src.surfaceCount;
					dst.startSurfIndex = src.startSurfIndex;
					const auto smodels = static_model_clusters::remap_indices(src.smodelIndexes, src.smodelIndexCount);
					dst.smodelIndexCount = static_cast<unsigned short>(smodels.size());
					dst.smodelIndexes = nullptr;
					if (!smodels.empty())
					{
						dst.smodelIndexes = allocator.allocate_array<unsigned short>(smodels.size());
						std::memcpy(dst.smodelIndexes, smodels.data(), sizeof(unsigned short) * smodels.size());
					}

					dst.childrenOffset = 0;
					if (src.childCount)
					{
						const auto offset = static_cast<std::int64_t>(src.childrenOffset);
						if (offset <= 0 || offset % t7_aabb_node_size)
						{
							ZONETOOL_FATAL("gfxworld: AABB node children offset %lld is not a forward node offset", offset);
						}
						dst.childrenOffset = static_cast<int>((offset / t7_aabb_node_size + child_delta)
							* sizeof(zonetool::iw7::GfxAabbTree));
					}
				}

				struct extra_leaf
				{
					unsigned int begin = 0;
					unsigned int count = 0;
					float mins[3]{};
					float maxs[3]{};
				};

				int convert_cells(const GfxWorld* asset, zonetool::iw7::GfxWorld* world,
					zonetool::iw7::GfxWorldTransientZone* zone, const bool with_sky, const std::vector<extra_leaf>& leaves,
					utils::memory::allocator& allocator)
				{
					const auto cell_count = asset->dpvsPlanes.cellCount;

					float mins[3]{ FLT_MAX, FLT_MAX, FLT_MAX };
					float maxs[3]{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
					std::vector<const GfxCell*> tree_cells;
					auto node_total = 1;
					for (auto c = 0; c < cell_count; c++)
					{
						const auto& cell = asset->cells[c];
						for (auto k = 0; k < 3; k++)
						{
							mins[k] = std::min(mins[k], cell.mins[k]);
							maxs[k] = std::max(maxs[k], cell.maxs[k]);
						}
						if (cell.portalCount)
						{
							ZONETOOL_WARNING("gfxworld: BO3 cell %d has %d portals; the merged IW7 cell has none", c, cell.portalCount);
						}
						if (cell.aabbTreeCount > 0)
						{
							tree_cells.push_back(&cell);
							node_total += cell.aabbTreeCount;
						}
					}

					world->cells = allocator.allocate<zonetool::iw7::GfxCell>();
					set_bounds(world->cells[0].bounds, mins, maxs);
					world->cells[0].portalCount = 0;
					world->cells[0].portals = nullptr;

					world->cellTransientInfos = allocator.allocate<zonetool::iw7::GfxCellTransientInfo>();
					world->cellTransientInfos[0].aabbTreeIndex = 0;
					world->cellTransientInfos[0].transientZone = 0;

					if (with_sky)
					{
						node_total++;
					}
					node_total += static_cast<int>(leaves.size()) + 1;
					auto* tree = allocator.allocate_array<zonetool::iw7::GfxAabbTree>(node_total);
					const auto slots = static_cast<int>(tree_cells.size());
					const auto extra_first = 1 + slots + (with_sky ? 1 : 0);
					const auto unlisted_slot = extra_first + static_cast<int>(leaves.size());
					auto next = unlisted_slot + 1;

					float root_mins[3]{ FLT_MAX, FLT_MAX, FLT_MAX };
					float root_maxs[3]{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
					std::vector<std::pair<unsigned int, unsigned int>> root_ranges;
					std::set<unsigned short> root_smodels;

					for (auto slot = 0; slot < slots; slot++)
					{
						const auto* cell = tree_cells[slot];
						const auto* src = cell->aabbTree;
						const auto root_index = 1 + slot;

						convert_aabb_node(src[0], tree[root_index], next - 1 - root_index, allocator);
						for (auto j = 1; j < cell->aabbTreeCount; j++)
						{
							convert_aabb_node(src[j], tree[next + j - 1], 0, allocator);
						}
						next += cell->aabbTreeCount - 1;

						for (auto k = 0; k < 3; k++)
						{
							root_mins[k] = std::min(root_mins[k], src[0].mins[k]);
							root_maxs[k] = std::max(root_maxs[k], src[0].maxs[k]);
						}
						if (src[0].surfaceCount)
						{
							root_ranges.emplace_back(src[0].startSurfIndex, src[0].startSurfIndex + src[0].surfaceCount);
						}
						const auto smodels = static_model_clusters::remap_indices(src[0].smodelIndexes, src[0].smodelIndexCount);
						root_smodels.insert(smodels.begin(), smodels.end());
					}

					if (with_sky)
					{
						const auto slot = asset->dpvs.staticSurfaceCount;
						auto& sky = tree[1 + slots];
						set_bounds(sky.bounds, asset->mins, asset->maxs);
						sky.childCount = 0;
						sky.childrenOffset = 0;
						sky.startSurfIndex = slot;
						sky.surfaceCount = 1;
						sky.smodelIndexCount = 0;
						sky.smodelIndexes = nullptr;
						root_ranges.emplace_back(slot, slot + 1);
						for (auto k = 0; k < 3; k++)
						{
							root_mins[k] = std::min(root_mins[k], asset->mins[k]);
							root_maxs[k] = std::max(root_maxs[k], asset->maxs[k]);
						}
					}

					for (auto l = 0u; l < leaves.size(); l++)
					{
						const auto& leaf = leaves[l];
						auto& node = tree[extra_first + l];
						set_bounds(node.bounds, leaf.mins, leaf.maxs);
						node.childCount = 0;
						node.childrenOffset = 0;
						if (leaf.count > 0xFFFF)
						{
							ZONETOOL_FATAL("gfxworld: a world group of %u surfaces does not fit an AABB tree node", leaf.count);
						}
						node.startSurfIndex = leaf.begin;
						node.surfaceCount = static_cast<unsigned short>(leaf.count);
						node.smodelIndexCount = 0;
						node.smodelIndexes = nullptr;
						root_ranges.emplace_back(leaf.begin, leaf.begin + leaf.count);
						for (auto k = 0; k < 3; k++)
						{
							root_mins[k] = std::min(root_mins[k], leaf.mins[k]);
							root_maxs[k] = std::max(root_maxs[k], leaf.maxs[k]);
						}
					}

					std::sort(root_ranges.begin(), root_ranges.end());
					for (auto i = 1u; i < root_ranges.size(); i++)
					{
						if (root_ranges[i].first != root_ranges[i - 1].second)
						{
							ZONETOOL_FATAL("gfxworld: BO3 cell roots cover sorted surfaces [%u, %u) and [%u, %u), which do not touch",
								root_ranges[i - 1].first, root_ranges[i - 1].second, root_ranges[i].first, root_ranges[i].second);
						}
					}

					auto& root = tree[0];
					set_bounds(root.bounds, root_mins, root_maxs);
					auto& unlisted_leaf = tree[unlisted_slot];
					set_bounds(unlisted_leaf.bounds, root.bounds.midPoint, root.bounds.midPoint);
					unlisted_leaf.childCount = 0;
					unlisted_leaf.childrenOffset = 0;
					unlisted_leaf.startSurfIndex = 0;
					unlisted_leaf.surfaceCount = 0;
					unlisted_leaf.smodelIndexCount = 0;
					unlisted_leaf.smodelIndexes = nullptr;
					if (slots + (with_sky ? 1 : 0) + leaves.size() + 1 > 0xFFFF)
					{
						ZONETOOL_FATAL("gfxworld: %zu AABB tree root children", slots + (with_sky ? 1 : 0) + leaves.size() + 1);
					}
					root.childCount = static_cast<unsigned short>(slots + (with_sky ? 1 : 0) + leaves.size() + 1);
					root.childrenOffset = static_cast<int>(sizeof(zonetool::iw7::GfxAabbTree));
					root.startSurfIndex = root_ranges.empty() ? 0 : root_ranges.front().first;
					root.surfaceCount = static_cast<unsigned short>(root_ranges.empty() ? 0
						: root_ranges.back().second - root_ranges.front().first);
					root.smodelIndexCount = static_cast<unsigned short>(root_smodels.size());
					root.smodelIndexes = nullptr;
					if (!root_smodels.empty())
					{
						root.smodelIndexes = allocator.allocate_array<unsigned short>(root_smodels.size());
						std::copy(root_smodels.begin(), root_smodels.end(), root.smodelIndexes);
					}

					zone->cellCount = 1;
					zone->aabbTreeCounts = allocator.allocate<zonetool::iw7::GfxCellTreeCount>();
					zone->aabbTreeCounts[0].aabbTreeCount = node_total;
					zone->aabbTrees = allocator.allocate<zonetool::iw7::GfxCellTree>();
					zone->aabbTrees[0].aabbTree = tree;

					ZONETOOL_INFO("gfxworld: AABB tree of %d nodes from %d cell trees, root surfaces [%u, %u), %zu root static models",
						node_total, slots, root.startSurfIndex, root.startSurfIndex + root.surfaceCount, root_smodels.size());
					return unlisted_slot;
				}

				void enclose_static_models(zonetool::iw7::GfxAabbTree* node, const zonetool::iw7::GfxWorld* world, unsigned int& grown)
				{
					float mins[3], maxs[3];
					for (auto k = 0; k < 3; k++)
					{
						mins[k] = node->bounds.midPoint[k] - node->bounds.halfSize[k];
						maxs[k] = node->bounds.midPoint[k] + node->bounds.halfSize[k];
					}
					const auto add = [&](const zonetool::iw7::Bounds& b)
					{
						for (auto k = 0; k < 3; k++)
						{
							mins[k] = std::min(mins[k], b.midPoint[k] - b.halfSize[k]);
							maxs[k] = std::max(maxs[k], b.midPoint[k] + b.halfSize[k]);
						}
					};
					if (node->childCount)
					{
						auto* children = reinterpret_cast<zonetool::iw7::GfxAabbTree*>(reinterpret_cast<char*>(node) + node->childrenOffset);
						for (auto c = 0; c < node->childCount; c++)
						{
							enclose_static_models(&children[c], world, grown);
							add(children[c].bounds);
						}
					}
					for (auto m = 0; m < node->smodelIndexCount; m++)
					{
						add(world->dpvs.smodelInsts[node->smodelIndexes[m]].bounds);
					}
					zonetool::iw7::Bounds before = node->bounds;
					set_bounds(node->bounds, mins, maxs);
					for (auto k = 0; k < 3; k++)
					{
						if (node->bounds.halfSize[k] > before.halfSize[k] + 0.01f)
						{
							grown++;
							break;
						}
					}
				}

				int range_of_sort_key(const unsigned int sort_key)
				{
					if (sort_key >= sort_key_emissive_begin)
					{
						return 3;
					}
					if (sort_key >= sort_key_trans_begin)
					{
						return 2;
					}
					if (sort_key >= sort_key_decal_begin)
					{
						return 1;
					}
					return 0;
				}

				struct surface_geometry
				{
					unsigned int first_vertex = 0;
					unsigned int vertex_count = 0;
					unsigned int min_index = 0;
					float max_edge_length = 0.0f;
				};

				constexpr unsigned int sky_box_vertices = 24;
				constexpr unsigned int sky_box_indices = 36;
				constexpr unsigned short sky_box_triangles[sky_box_indices] = {
					0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 8, 9, 10, 8, 10, 11,
					12, 13, 14, 12, 14, 15, 16, 17, 18, 16, 18, 19, 20, 21, 22, 20, 22, 23,
				};

				struct prop_surface
				{
					const Material* material = nullptr;
					unsigned int first_vertex = 0;
					unsigned int vertex_count = 0;
					unsigned int first_index = 0;
					unsigned int tri_count = 0;
					float mins[3]{};
					float maxs[3]{};
					float max_edge_length = 0.0f;
					bool casts = false;
					std::vector<unsigned int> pieces;
				};

				struct prop_geometry
				{
					std::vector<prop_surface> surfaces;
					std::vector<unsigned int> group_begin;
					std::vector<unsigned short> indices;
				};

				struct surface_plan
				{
					std::vector<unsigned int> order;
					std::vector<unsigned int> remap;
					std::vector<const world_material::info*> materials;
					std::vector<surface_geometry> geometry;
					unsigned int range_begin[4]{};
					unsigned int range_end[4]{};
					unsigned int sky = ~0u;
					unsigned int prop_begin = ~0u;
				};

				surface_geometry measure_surface(const GfxWorld* asset, const GfxSurface& surface)
				{
					surface_geometry geometry{};
					const auto& tris = surface.tris;
					if (tris.vertexDataOffset0 % t7_position_stride || tris.vertexDataOffset1 % t7_attribute_stride
						|| tris.vertexDataOffset0 / t7_position_stride != tris.vertexDataOffset1 / t7_attribute_stride)
					{
						ZONETOOL_FATAL("gfxworld: surface vertex streams disagree (offsets %d / %d)",
							tris.vertexDataOffset0, tris.vertexDataOffset1);
					}

					const auto base = static_cast<unsigned int>(tris.vertexDataOffset0) / t7_position_stride;
					const auto* indices = asset->draw.indices + tris.baseIndex;

					auto lo = std::numeric_limits<unsigned int>::max();
					auto hi = 0u;
					for (auto i = 0u; i < tris.triCount * 3u; i++)
					{
						lo = std::min<unsigned int>(lo, indices[i]);
						hi = std::max<unsigned int>(hi, indices[i]);
					}
					if (!tris.triCount)
					{
						lo = hi = 0;
					}

					for (auto t = 0u; t < tris.triCount; t++)
					{
						for (auto e = 0; e < 3; e++)
						{
							const auto* a = t7_position(asset, base + indices[t * 3 + e]);
							const auto* b = t7_position(asset, base + indices[t * 3 + (e + 1) % 3]);
							const float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
							geometry.max_edge_length = std::max(geometry.max_edge_length,
								std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
						}
					}

					geometry.first_vertex = base + lo;
					geometry.vertex_count = tris.triCount ? hi - lo + 1 : 0;
					geometry.min_index = lo;
					if (geometry.first_vertex + geometry.vertex_count > asset->draw.vertexCount)
					{
						ZONETOOL_FATAL("gfxworld: surface vertices [%u, %u) run past the %u world vertices",
							geometry.first_vertex, geometry.first_vertex + geometry.vertex_count, asset->draw.vertexCount);
					}
					return geometry;
				}

				surface_plan plan_surfaces(const GfxWorld* asset, const world_material::info* sky, const prop_geometry& props)
				{
					surface_plan plan{};
					const auto surface_count = static_cast<unsigned int>(asset->surfaceCount);
					const auto static_count = asset->dpvs.staticSurfaceCount;

					plan.materials.resize(surface_count);
					plan.geometry.resize(surface_count);
					for (auto s = 0u; s < surface_count; s++)
					{
						const auto& surface = asset->dpvs.surfaces[s];
						plan.materials[s] = &world_material::get(surface.material);
						plan.geometry[s] = measure_surface(asset, surface);
					}

					plan.order.resize(surface_count);
					std::iota(plan.order.begin(), plan.order.end(), 0u);
					std::stable_sort(plan.order.begin(), plan.order.begin() + static_count,
						[&](const unsigned int a, const unsigned int b)
					{
						return plan.materials[a]->sort_key < plan.materials[b]->sort_key;
					});

					plan.remap.resize(surface_count);
					for (auto i = 0u; i < surface_count; i++)
					{
						plan.remap[plan.order[i]] = i;
					}

					for (auto r = 0; r < 4; r++)
					{
						auto begin = 0u;
						while (begin < static_count && range_of_sort_key(plan.materials[plan.order[begin]]->sort_key) < r)
						{
							begin++;
						}
						auto end = begin;
						while (end < static_count && range_of_sort_key(plan.materials[plan.order[end]]->sort_key) == r)
						{
							end++;
						}
						plan.range_begin[r] = begin;
						plan.range_end[r] = end;
					}

					if (sky)
					{
						plan.sky = surface_count;
						plan.materials.push_back(sky);
						surface_geometry geometry{};
						geometry.first_vertex = asset->draw.vertexCount;
						geometry.vertex_count = sky_box_vertices;
						geometry.min_index = 0;
						for (auto k = 0; k < 3; k++)
						{
							geometry.max_edge_length = std::max(geometry.max_edge_length, asset->maxs[k] - asset->mins[k]);
						}
						plan.geometry.push_back(geometry);
						plan.order.insert(plan.order.begin() + plan.range_end[0], plan.sky);
						plan.remap.resize(surface_count + 1);
						for (auto i = 0u; i <= surface_count; i++)
						{
							plan.remap[plan.order[i]] = i;
						}
						plan.range_end[0]++;
						for (auto r = 1; r < 4; r++)
						{
							plan.range_begin[r]++;
							plan.range_end[r]++;
						}
					}

					plan.prop_begin = static_cast<unsigned int>(plan.materials.size());
					std::vector<unsigned int> by_material;
					for (auto k = 0u; k < props.surfaces.size(); k++)
					{
						const auto& prop = props.surfaces[k];
						plan.materials.push_back(&world_material::get(prop.material));
						surface_geometry geometry{};
						geometry.first_vertex = prop.first_vertex;
						geometry.vertex_count = prop.vertex_count;
						geometry.min_index = 0;
						geometry.max_edge_length = prop.max_edge_length;
						plan.geometry.push_back(geometry);
						by_material.push_back(plan.prop_begin + k);
					}
					std::ranges::stable_sort(by_material, [&](const unsigned int a, const unsigned int b)
					{
						return plan.materials[a]->name < plan.materials[b]->name;
					});
					for (const auto source : by_material)
					{
						const auto r = range_of_sort_key(plan.materials[source]->sort_key);
						plan.order.insert(plan.order.begin() + plan.range_end[r], source);
						plan.range_end[r]++;
						for (auto later = r + 1; later < 4; later++)
						{
							plan.range_begin[later]++;
							plan.range_end[later]++;
						}
					}
					plan.remap.assign(plan.materials.size(), 0);
					for (auto i = 0u; i < plan.order.size(); i++)
					{
						plan.remap[plan.order[i]] = i;
					}

					return plan;
				}

				void convert_surfaces(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, const surface_plan& plan,
					const prop_geometry& props, const unsigned int sun_count, utils::memory::allocator& allocator)
				{
					const auto surface_count = static_cast<unsigned int>(plan.order.size());
					const auto sun_mask = static_cast<unsigned char>((1u << sun_count) - 1u);
					const auto with_sky = plan.sky != ~0u;

					world->dpvs.surfaces = allocator.allocate_array<zonetool::iw7::GfxSurface>(surface_count);
					world->dpvs.surfacesBounds = allocator.allocate_array<zonetool::iw7::GfxSurfaceBounds>(surface_count);

					const auto source_indices = static_cast<unsigned int>(asset->draw.indexCount);
					const auto prop_indices = source_indices + (with_sky ? sky_box_indices : 0u);
					world->draw.indexCount = prop_indices + static_cast<unsigned int>(props.indices.size());
					world->draw.indices = allocator.allocate_array<unsigned short>(world->draw.indexCount);
					std::memcpy(world->draw.indices, asset->draw.indices, sizeof(unsigned short) * source_indices);
					if (with_sky)
					{
						std::memcpy(world->draw.indices + source_indices, sky_box_triangles, sizeof(sky_box_triangles));
					}
					if (!props.indices.empty())
					{
						std::memcpy(world->draw.indices + prop_indices, props.indices.data(), sizeof(unsigned short) * props.indices.size());
					}

					for (auto i = 0u; i < surface_count; i++)
					{
						const auto t7_index = plan.order[i];
						const auto& geometry = plan.geometry[t7_index];
						const auto& material = *plan.materials[t7_index];
						auto& dst = world->dpvs.surfaces[i];

						if (t7_index == plan.sky)
						{
							dst = {};
							dst.tris.firstVertex = geometry.first_vertex;
							dst.tris.maxEdgeLength = geometry.max_edge_length;
							dst.tris.vertexCount = static_cast<unsigned short>(geometry.vertex_count);
							dst.tris.triCount = static_cast<unsigned short>(sky_box_indices / 3);
							dst.tris.baseIndex = source_indices;
							auto* stub = allocator.allocate<zonetool::iw7::Material>();
							stub->name = allocator.duplicate_string(material.name);
							dst.material = stub;
							dst.lightmapIndex = no_lightmap;
							dst.flags = 0;
							auto& bounds = world->dpvs.surfacesBounds[i];
							bounds = {};
							set_bounds(bounds.bounds, asset->mins, asset->maxs);
							continue;
						}

						if (t7_index >= plan.prop_begin)
						{
							const auto& prop = props.surfaces[t7_index - plan.prop_begin];
							dst = {};
							dst.tris.firstVertex = prop.first_vertex;
							dst.tris.maxEdgeLength = prop.max_edge_length;
							dst.tris.vertexCount = static_cast<unsigned short>(prop.vertex_count);
							dst.tris.triCount = static_cast<unsigned short>(prop.tri_count);
							dst.tris.baseIndex = prop_indices + prop.first_index;
							auto* stub = allocator.allocate<zonetool::iw7::Material>();
							stub->name = allocator.duplicate_string(material.name);
							dst.material = stub;
							dst.lightmapIndex = material.lightmapped ? 0 : no_lightmap;
							const auto casts_sun = material.casts_shadow && prop.casts;
							dst.flags = casts_sun ? static_cast<unsigned char>(1 | (sun_mask << 3)) : 0;
							auto& bounds = world->dpvs.surfacesBounds[i];
							bounds = {};
							set_bounds(bounds.bounds, prop.mins, prop.maxs);
							continue;
						}

						const auto& src = asset->dpvs.surfaces[t7_index];

						dst.tris.vertexLayerData = 0;
						dst.tris.firstVertex = geometry.first_vertex;
						dst.tris.maxEdgeLength = geometry.max_edge_length;
						dst.tris.vertexCount = static_cast<unsigned short>(geometry.vertex_count);
						dst.tris.triCount = src.tris.triCount;
						dst.tris.baseIndex = static_cast<unsigned int>(src.tris.baseIndex);

						auto* stub = allocator.allocate<zonetool::iw7::Material>();
						stub->name = allocator.duplicate_string(material.name);
						dst.material = stub;

						dst.lightmapIndex = material.lightmapped ? 0 : no_lightmap;

						const auto casts_sun = material.casts_shadow && (src.flags & 1);
						dst.flags = casts_sun ? static_cast<unsigned char>(1 | (sun_mask << 3)) : 0;

						dst.sortKey = 0;
						dst.unk1 = 0;
						dst.unk2 = 0;
						dst.unk3 = 0;
						dst.unk4 = 0;
						dst.transientZone = 0;

						for (auto k = 0u; k < src.tris.triCount * 3u; k++)
						{
							auto& index = world->draw.indices[src.tris.baseIndex + k];
							index = static_cast<unsigned short>(index - geometry.min_index);
						}

						auto& bounds = world->dpvs.surfacesBounds[i];
						bounds = {};
						set_bounds(bounds.bounds, src.bounds[0], src.bounds[1]);
					}

					const auto source_static = asset->dpvs.staticSurfaceCount;
					const auto static_count = source_static + (with_sky ? 1u : 0u) + static_cast<unsigned int>(props.surfaces.size());
					world->dpvs.staticSurfaceCount = static_count;
					world->dpvs.litOpaqueSurfsBegin = plan.range_begin[0];
					world->dpvs.litOpaqueSurfsEnd = plan.range_end[0];
					world->dpvs.litDecalSurfsBegin = plan.range_begin[1];
					world->dpvs.litDecalSurfsEnd = plan.range_end[1];
					world->dpvs.litTransSurfsBegin = plan.range_begin[2];
					world->dpvs.litTransSurfsEnd = plan.range_end[2];
					world->dpvs.emissiveSurfsBegin = plan.range_begin[3];
					world->dpvs.emissiveSurfsEnd = plan.range_end[3];

					if (plan.range_end[3] != static_count)
					{
						ZONETOOL_FATAL("gfxworld: static surface ranges end at %u, not at %u", plan.range_end[3], static_count);
					}

					world->dpvs.sortedSurfIndex = allocator.allocate_array<unsigned int>(static_count);
					for (auto k = 0u; k < source_static; k++)
					{
						world->dpvs.sortedSurfIndex[k] = plan.remap[asset->dpvs.sortedSurfIndex[k]];
					}
					if (with_sky)
					{
						world->dpvs.sortedSurfIndex[source_static] = plan.remap[plan.sky];
					}
					for (auto k = 0u; k < props.surfaces.size(); k++)
					{
						world->dpvs.sortedSurfIndex[source_static + (with_sky ? 1u : 0u) + k] = plan.remap[plan.prop_begin + k];
					}

					world->dpvs.surfaceCastsSunShadow = allocator.allocate_array<unsigned int>(world->dpvs.surfaceVisDataCount);
					for (auto i = 0u; i < static_count; i++)
					{
						if (world->dpvs.surfaces[i].flags & 1)
						{
							world->dpvs.surfaceCastsSunShadow[i >> 5] |= 1u << (i & 31);
						}
					}
				}

				void record_world_uvs(const GfxWorld* asset)
				{
					std::unordered_map<const Material*, world_material::uv_bounds> bounds;
					for (auto s = 0; s < asset->surfaceCount; s++)
					{
						const auto& surface = asset->dpvs.surfaces[s];
						auto& uv = bounds[surface.material];
						const auto first = static_cast<unsigned int>(surface.tris.vertexDataOffset0) / t7_position_stride;
						for (auto i = 0u; i < surface.tris.triCount * 3u; i++)
						{
							const auto v = first + asset->draw.indices[surface.tris.baseIndex + i];
							float at[2];
							std::memcpy(at, asset->draw.vd1.data + v * t7_attribute_stride + 4, sizeof(at));
							uv.add(at[0], at[1]);
						}
					}
					for (const auto& [material, uv] : bounds)
					{
						world_material::set_world_uv(material, uv);
					}
				}

				void apply_uv_periods(const GfxWorld* asset, zonetool::iw7::GfxWorldTransientZone* zone, const surface_plan& plan)
				{
					const auto same_area = [](const world_material::info& a, const world_material::info& b)
					{
						return a.uv_origin[0] == b.uv_origin[0] && a.uv_origin[1] == b.uv_origin[1] && a.uv_span[0] == b.uv_span[0]
							&& a.uv_span[1] == b.uv_span[1];
					};
					std::vector<const world_material::info*> owner(zone->vertexCount, nullptr);
					auto scaled = 0u;
					for (auto s = 0u; s < plan.materials.size(); s++)
					{
						const auto& material = *plan.materials[s];
						const auto& geometry = plan.geometry[s];
						for (auto v = geometry.first_vertex; v < geometry.first_vertex + geometry.vertex_count; v++)
						{
							if (owner[v] && !same_area(*owner[v], material))
							{
								ZONETOOL_FATAL("gfxworld: vertex %u is used by surfaces whose materials need the texture areas "
									"(%g, %g) + (%g, %g) and (%g, %g) + (%g, %g)", v, owner[v]->uv_origin[0], owner[v]->uv_origin[1],
									owner[v]->uv_span[0], owner[v]->uv_span[1], material.uv_origin[0], material.uv_origin[1],
									material.uv_span[0], material.uv_span[1]);
							}
							if (owner[v])
							{
								continue;
							}
							owner[v] = &material;
							if (material.uv_origin[0] != 0.0f || material.uv_origin[1] != 0.0f || material.uv_span[0] != 1.0f
								|| material.uv_span[1] != 1.0f)
							{
								for (auto axis = 0; axis < 2; axis++)
								{
									auto& uv = zone->vd.vertices[v].texCoord[axis];
									uv = (uv - material.uv_origin[axis]) / material.uv_span[axis];
								}
								scaled++;
							}
						}
					}
					if (scaled)
					{
						ZONETOOL_INFO("gfxworld: moved uv0 of %u vertices into their materials' texture areas (texture periods, "
							"BO3 water's normal map scale)", scaled);
					}
				}

				void restore_source_colors(const GfxWorld* asset, zonetool::iw7::GfxWorldTransientZone* zone, const surface_plan& plan)
				{
					for (auto s = 0u; s < static_cast<unsigned int>(asset->surfaceCount); s++)
					{
						if (!world_material::keeps_source_vertices(asset->dpvs.surfaces[s].material))
						{
							continue;
						}

						const auto& geometry = plan.geometry[s];
						for (auto v = geometry.first_vertex; v < geometry.first_vertex + geometry.vertex_count && v < asset->draw.vertexCount; v++)
						{
							std::memcpy(zone->vd.vertices[v].color.array, asset->draw.vd1.data + v * t7_attribute_stride, sizeof(zone->vd.vertices[v].color.array));
						}
					}
				}

				void apply_vertex_alpha_white(zonetool::iw7::GfxWorldTransientZone* zone, const surface_plan& plan)
				{
					std::vector<std::uint8_t> use(zone->vertexCount, 0);
					for (auto s = 0u; s < plan.materials.size(); s++)
					{
						const auto bit = plan.materials[s]->vertex_alpha ? 1u : 2u;
						const auto& geometry = plan.geometry[s];
						for (auto v = geometry.first_vertex; v < geometry.first_vertex + geometry.vertex_count; v++)
						{
							use[v] |= bit;
						}
					}
					auto whitened = 0u, shared = 0u;
					for (auto v = 0u; v < zone->vertexCount; v++)
					{
						if (use[v] & 1u)
						{
							auto& c = zone->vd.vertices[v].color.array;
							c[0] = c[1] = c[2] = 0xFF;
							whitened++;
							shared += (use[v] & 2u) ? 1u : 0u;
						}
					}
					if (whitened)
					{
						ZONETOOL_INFO("gfxworld: vertex rgb white on %u vertices of surfaces that take only BO3's vertex alpha (%u also used by "
							"other surfaces)", whitened, shared);
					}
				}

				void apply_vertex_alpha_map(zonetool::iw7::GfxWorldTransientZone* zone, const surface_plan& plan)
				{
					std::vector<const world_material::info*> owner(zone->vertexCount, nullptr);
					auto changed = 0u, shared = 0u;
					for (auto s = 0u; s < plan.materials.size(); s++)
					{
						const auto& material = *plan.materials[s];
						const auto& geometry = plan.geometry[s];
						for (auto v = geometry.first_vertex; v < geometry.first_vertex + geometry.vertex_count; v++)
						{
							if (owner[v])
							{
								shared += owner[v]->vertex_alpha_map != material.vertex_alpha_map ? 1u : 0u;
								continue;
							}
							owner[v] = &material;
							if (material.vertex_alpha_map)
							{
								auto& alpha = zone->vd.vertices[v].color.array[3];
								const auto fitted = (*material.vertex_alpha_map)[alpha];
								changed += fitted != alpha ? 1u : 0u;
								alpha = fitted;
							}
						}
					}
					if (changed)
					{
						ZONETOOL_INFO("gfxworld: vertex alpha of %u vertices written for their IW7 techset (%u also used by surfaces with another "
							"rule)", changed, shared);
					}
				}

				void sky_box(const float* mins, const float* maxs, zonetool::iw7::GfxWorldVertex* out)
				{
					static constexpr int corners[6][4][3] = {
						{ { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 0 }, { 0, 0, 0 } },
						{ { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 }, { 0, 0, 0 } },
						{ { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 }, { 1, 0, 0 } },
						{ { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } },
						{ { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } },
						{ { 1, 1, 0 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 0, 0 } },
					};
					static constexpr float normals[6][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, -1, 0 }, { -1, 0, 0 } };
					static constexpr float tangents[6][3] = { { 0, 1, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } };
					for (auto f = 0; f < 6; f++)
					{
						for (auto k = 0; k < 4; k++)
						{
							auto& v = out[f * 4 + k];
							v = {};
							for (auto c = 0; c < 3; c++)
							{
								v.xyz[c] = corners[f][k][c] ? maxs[c] : mins[c];
							}
							v.binormalSign = 1.0f;
							v.color.array[0] = v.color.array[1] = v.color.array[2] = v.color.array[3] = 0xFF;
							v.normal.packed = iw7_pack_unit(normals[f], 3);
							v.tangent.packed = iw7_pack_unit(tangents[f], 0);
						}
					}
				}

				zonetool::iw7::GfxWorldTransientZone* convert_transient_zone(const GfxWorld* asset,
					const std::string& zone_name, const bool with_sky, utils::memory::allocator& allocator)
				{
					auto* zone = allocator.allocate<zonetool::iw7::GfxWorldTransientZone>();
					zone->name = allocator.duplicate_string(zone_name);
					zone->transientZoneIndex = 0;
					const auto source_count = asset->draw.vertexCount;
					zone->vertexCount = source_count + (with_sky ? sky_box_vertices : 0u);
					zone->vd.vertices = allocator.allocate_array<zonetool::iw7::GfxWorldVertex>(zone->vertexCount);

					const auto* positions = asset->draw.vd0.data;
					const auto* attributes = asset->draw.vd1.data;
					for (auto v = 0u; v < source_count; v++)
					{
						convert_vertex(positions + v * t7_position_stride, attributes + v * t7_attribute_stride,
							zone->vd.vertices[v]);
					}
					if (with_sky)
					{
						sky_box(asset->mins, asset->maxs, zone->vd.vertices + source_count);
					}

					zone->vertexLayerDataSize = 0;
					zone->vld.data = nullptr;
					return zone;
				}

				constexpr auto max_surface_triangles = 0xFFFFu / 3; // the lightmap charts can give each corner its own vertex
				constexpr std::size_t prop_surface_vertices = 16384;
				constexpr unsigned int prop_chunk_triangles = 4096;

				zonetool::iw7::GfxWorldVertex decal_vertex(const volume_decals::projected& decal, const volume_decals::vertex& source)
				{
					zonetool::iw7::GfxWorldVertex v{};
					std::memcpy(v.xyz, source.xyz, sizeof(v.xyz));
					std::memcpy(v.texCoord, source.uv, sizeof(v.texCoord));
					v.color.array[0] = v.color.array[1] = v.color.array[2] = 255;
					v.color.array[3] = source.alpha;
					v.normal.packed = iw7_pack_unit(decal.normal, 3);
					v.tangent.packed = iw7_pack_unit(decal.tangent, decal.binormal_sign > 0.0f ? 0 : 3);
					v.binormalSign = decal.binormal_sign;
					return v;
				}

				prop_geometry place_world_groups(const GfxWorld* asset, zonetool::iw7::GfxWorldTransientZone* zone,
					utils::memory::allocator& allocator)
				{
					prop_geometry out;
					const auto& clusters = static_model_clusters::current();
					std::vector<zonetool::iw7::GfxWorldVertex> vertices;

					struct open_surface
					{
						const Material* material = nullptr;
						std::vector<zonetool::iw7::GfxWorldVertex> verts;
						std::vector<unsigned short> indices;
						std::vector<unsigned int> pieces;
					};
					const auto write_surface = [&](open_surface& o, const bool casts)
					{
						if (o.indices.empty())
						{
							return;
						}
						prop_surface surface{};
						surface.material = o.material;
						surface.first_vertex = zone->vertexCount + static_cast<unsigned int>(vertices.size());
						surface.vertex_count = static_cast<unsigned int>(o.verts.size());
						surface.first_index = static_cast<unsigned int>(out.indices.size());
						surface.tri_count = static_cast<unsigned int>(o.indices.size() / 3);
						surface.casts = casts;
						for (auto k = 0; k < 3; k++)
						{
							surface.mins[k] = FLT_MAX;
							surface.maxs[k] = -FLT_MAX;
						}
						for (auto& v : o.verts)
						{
							for (auto k = 0; k < 3; k++)
							{
								surface.mins[k] = std::min(surface.mins[k], v.xyz[k]);
								surface.maxs[k] = std::max(surface.maxs[k], v.xyz[k]);
							}
							for (auto c = 0; c < 3; c++)
							{
								v.color.array[c] = convert_vertex_color(v.color.array[c]);
							}
						}
						for (auto t = 0u; t + 2 < o.indices.size(); t += 3)
						{
							for (auto e = 0; e < 3; e++)
							{
								const auto* a = o.verts[o.indices[t + e]].xyz;
								const auto* b = o.verts[o.indices[t + (e + 1) % 3]].xyz;
								const float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
								surface.max_edge_length = std::max(surface.max_edge_length, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
							}
						}
						surface.pieces = std::move(o.pieces);
						vertices.insert(vertices.end(), o.verts.begin(), o.verts.end());
						out.indices.insert(out.indices.end(), o.indices.begin(), o.indices.end());
						out.surfaces.push_back(std::move(surface));
						o.verts.clear();
						o.indices.clear();
						o.pieces.clear();
					};
					const auto close = [&](open_surface& o, const bool casts)
					{
						const auto triangles = static_cast<unsigned int>(o.indices.size() / 3);
						if (triangles <= max_surface_triangles)
						{
							write_surface(o, casts);
							return;
						}

						for (auto first = 0u; first < triangles; first += max_surface_triangles)
						{
							const auto end = std::min(first + max_surface_triangles, triangles);
							open_surface part{o.material, {}, {}, {0}};
							std::unordered_map<unsigned short, unsigned short> part_index;
							for (auto i = first * 3; i < end * 3; i++)
							{
								const auto [index, is_new] = part_index.try_emplace(o.indices[i], static_cast<unsigned short>(part.verts.size()));
								if (is_new)
								{
									part.verts.push_back(o.verts[o.indices[i]]);
								}
								part.indices.push_back(index->second);
							}
							for (const auto piece : o.pieces)
							{
								if (piece > first && piece < end)
								{
									part.pieces.push_back(piece - first);
								}
							}
							write_surface(part, casts);
						}
						o = {};
					};

					std::vector<water_layers::surface> waters;
					for (auto s = 0u; s < asset->dpvs.staticSurfaceCount; s++)
					{
						const auto& source = asset->dpvs.surfaces[s];
						if (!water_layers::layered(source.material))
						{
							continue;
						}
						const auto geometry = measure_surface(asset, source);
						auto& water = waters.emplace_back();
						water.material = source.material;
						water.verts.assign(zone->vd.vertices + geometry.first_vertex, zone->vd.vertices + geometry.first_vertex + geometry.vertex_count);
						for (auto i = 0u; i < source.tris.triCount * 3u; i++)
						{
							water.indices.push_back(static_cast<unsigned short>(asset->draw.indices[source.tris.baseIndex + i] - geometry.min_index));
						}
					}

					for (const auto& group : clusters.world_clusters)
					{
						out.group_begin.push_back(static_cast<unsigned int>(out.surfaces.size()));
						std::map<std::string, open_surface> open;
						for (const auto i : group.members)
						{
							const auto& src = asset->dpvs.smodelDrawInsts[i];
							const auto meshes = xmodel::lod_meshes(src.model);
							if (meshes.empty())
							{
								ZONETOOL_FATAL("gfxworld: world group %s member %u (%s) has no mesh", group.name.data(), i, src.model->name);
							}
							const auto all_water = std::ranges::all_of(meshes[0].second, water_layers::layered);
							const auto lod = all_water ? 0 : std::min<std::size_t>(clusters.member_lod[i], meshes.size() - 1);
							const auto& [mesh, mats] = meshes[lod];
							for (auto s = 0u; s < mats.size(); s++)
							{
								if (!mats[s])
								{
									continue;
								}
								if (water_layers::layered(mats[s]))
								{
									auto& water = waters.emplace_back();
									water.material = mats[s];
									water.model = true;
									xmodel_mesh::append_placed_world(mesh, s, 0, mesh->surfs[s].triCount, src.placement.origin, src.placement.axis,
										src.placement.scale, water.verts, water.indices, 0xFFFF);
									continue;
								}
								auto& o = open[mats[s]->name];
								o.material = mats[s];
								const auto triangles = static_cast<unsigned int>(mesh->surfs[s].triCount);
								for (auto first = 0u; first < triangles; first += prop_chunk_triangles)
								{
									const auto n = std::min(prop_chunk_triangles, triangles - first);
									if (o.indices.size() / 3 + n > max_surface_triangles)
									{
										close(o, group.casts_shadow);
									}
									const auto piece = static_cast<unsigned int>(o.indices.size() / 3);
									if (!xmodel_mesh::append_placed_world(mesh, s, first, n, src.placement.origin, src.placement.axis,
										src.placement.scale, o.verts, o.indices, prop_surface_vertices))
									{
										close(o, group.casts_shadow);
										if (!xmodel_mesh::append_placed_world(mesh, s, first, n, src.placement.origin, src.placement.axis,
											src.placement.scale, o.verts, o.indices, prop_surface_vertices))
										{
											ZONETOOL_FATAL("gfxworld: world group %s: triangles %u-%u of surface %u of %s do not fit a world surface",
												group.name.data(), first, first + n, s, mesh->name);
										}
										o.pieces.push_back(0);
										continue;
									}
									o.pieces.push_back(piece);
								}
							}
						}
						for (auto& [name, o] : open)
						{
							close(o, group.casts_shadow);
						}
					}

					const auto decals = volume_decals::build(asset);
					std::map<std::array<int, 3>, std::vector<const volume_decals::projected*>> places;
					for (const auto& decal : decals)
					{
						std::array<int, 3> place;
						for (auto k = 0; k < 3; k++)
						{
							place[k] = static_cast<int>(std::floor(decal.origin[k] / 1024.0f));
						}
						places[place].push_back(&decal);
					}
					for (const auto& [place, members] : places)
					{
						out.group_begin.push_back(static_cast<unsigned int>(out.surfaces.size()));
						std::map<std::string, open_surface> open;
						for (const auto* decal : members)
						{
							auto& o = open[decal->material->name];
							if (o.verts.size() + decal->verts.size() > prop_surface_vertices || (o.indices.size() + decal->indices.size()) / 3 > max_surface_triangles)
							{
								close(o, false);
							}
							o.material = decal->material;
							o.pieces.push_back(static_cast<unsigned int>(o.indices.size() / 3));
							const auto first = static_cast<unsigned short>(o.verts.size());
							for (const auto& v : decal->verts)
							{
								o.verts.push_back(decal_vertex(*decal, v));
							}
							for (const auto index : decal->indices)
							{
								o.indices.push_back(static_cast<unsigned short>(first + index));
							}
						}
						for (auto& [name, o] : open)
						{
							close(o, false);
						}
					}

					for (auto& layer : water_layers::build(asset, std::move(waters)))
					{
						out.group_begin.push_back(static_cast<unsigned int>(out.surfaces.size()));
						open_surface o{ layer.material, std::move(layer.verts), std::move(layer.indices), { 0 } };
						close(o, false);
					}

					{
						std::unordered_set<const Material*> on_world;
						for (auto s = 0; s < asset->surfaceCount; s++)
						{
							on_world.insert(asset->dpvs.surfaces[s].material);
						}
						std::unordered_map<const Material*, world_material::uv_bounds> usage;
						for (const auto& surface : out.surfaces)
						{
							if (on_world.contains(surface.material))
							{
								continue;
							}
							auto& uv = usage[surface.material];
							const auto first = surface.first_vertex - zone->vertexCount;
							for (auto v = first; v < first + surface.vertex_count; v++)
							{
								uv.add(vertices[v].texCoord[0], vertices[v].texCoord[1]);
							}
						}
						std::vector<const Material*> props;
						for (const auto& [material, uv] : usage)
						{
							world_material::set_world_usage(material, uv);
							props.push_back(material);
						}
						std::ranges::sort(props, [](const Material* a, const Material* b) { return std::strcmp(a->name, b->name) < 0; });
						world_material::plan_world_atlases(props);
					}

					if (!vertices.empty())
					{
						const auto before = zone->vertexCount;
						auto* grown = allocator.allocate_array<zonetool::iw7::GfxWorldVertex>(before + vertices.size());
						std::memcpy(grown, zone->vd.vertices, sizeof(zonetool::iw7::GfxWorldVertex) * before);
						std::memcpy(grown + before, vertices.data(), sizeof(zonetool::iw7::GfxWorldVertex) * vertices.size());
						zone->vd.vertices = grown;
						zone->vertexCount = before + static_cast<unsigned int>(vertices.size());
						ZONETOOL_INFO("gfxworld: %zu world groups of static models, %zu volume decals and the water as %zu static world surfaces (%zu vertices, %zu triangles)",
							clusters.world_clusters.size(), decals.size(), out.surfaces.size(), vertices.size(), out.indices.size() / 3);
					}
					return out;
				}

				void convert_static_models(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, const unsigned int sun_count,
					utils::memory::allocator& allocator)
				{
					const auto& clusters = static_model_clusters::current();
					const auto bo3_count = asset->dpvs.smodelCount;
					const auto count = clusters.iw7_count;

					const auto sun_mask = static_cast<unsigned char>((1u << sun_count) - 1u);

					world->dpvs.smodelCount = count;
					world->dpvs.smodelDrawInsts = allocator.allocate_array<zonetool::iw7::GfxStaticModelDrawInst>(count);
					world->dpvs.smodelInsts = allocator.allocate_array<zonetool::iw7::GfxStaticModelInst>(count);

					std::unordered_map<const XModel*, zonetool::iw7::XModel*> model_stubs;
					unsigned int no_shadow = 0;

					std::unordered_map<const XModel*, bool> too_many_surfaces; // a LOD of more than 16 surfaces runs into the next record (crash 0x140DEBF06)
					const char* hidden_model = nullptr; // cullDist alone does not hide it close up (crash 0x140DEC1C6): it draws an opaque shadow proxy instead
					{
						const static_model_clusters::shadow_proxy* best = nullptr;
						for (const auto& proxy : clusters.proxies)
						{
							if (!proxy.alpha && (!best || proxy.members.size() < best->members.size()))
							{
								best = &proxy;
							}
						}
						if (best)
						{
							hidden_model = allocator.duplicate_string(best->name);
						}
					}
					const auto hide = [&](zonetool::iw7::GfxStaticModelDrawInst& inst)
					{
						if (!hidden_model)
						{
							ZONETOOL_FATAL("gfxworld: a static model of more than 16 surfaces a LOD and no opaque shadow proxy to stand in for it");
						}
						inst.model = allocator.allocate<zonetool::iw7::XModel>();
						inst.model->name = hidden_model;
					};
					std::vector<map_entities::entity> script_models;
					std::map<std::string, unsigned int> moved;
					unsigned int scaled = 0;

					for (auto i = 0u; i < bo3_count; i++)
					{
						if (clusters.cluster_of[i] >= 0 || clusters.world_of[i] >= 0)
						{
							continue;
						}
						const auto& src = asset->dpvs.smodelDrawInsts[i];
						auto& dst = world->dpvs.smodelDrawInsts[clusters.iw7_index[i]];

						std::memcpy(&dst.placement, &src.placement, sizeof(dst.placement));

						auto& stub = model_stubs[src.model];
						if (!stub)
						{
							stub = allocator.allocate<zonetool::iw7::XModel>();
							stub->name = allocator.duplicate_string(xmodel::iw7_name(src.model->name));
						}
						dst.model = stub;

						dst.modelLightmapInfo.lightmapIndex = -1;
						dst.cullDist = 0;

						dst.flags = zonetool::iw7::STATIC_MODEL_FLAG_SCALE_6 | zonetool::iw7::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
						const auto casts_shadow = !(src.flags & t7_smodel_no_shadow) && !clusters.proxied[i];
						if (!casts_shadow)
						{
							dst.flags |= zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW;
							no_shadow++;
						}
						dst.sunShadowFlags = casts_shadow ? sun_mask : 0;

						dst.primaryLightEnvIndex = 0;
						dst.reflectionProbeIndex = 0;
						dst.firstMtlSkinIndex = 0;
						dst.transientZone = 0;

						auto& inst = world->dpvs.smodelInsts[clusters.iw7_index[i]];
						set_bounds(inst.bounds, src.mins, src.maxs);
						std::memcpy(inst.lightingOrigin, src.center, sizeof(inst.lightingOrigin));

						auto [known, added] = too_many_surfaces.try_emplace(src.model, false);
						if (added)
						{
							for (const auto& [mesh, materials] : xmodel::lod_meshes(src.model))
							{
								if (mesh && mesh->numSurfs > 16 && !static_model_clusters::keep_separate())
								{
									known->second = true;
								}
							}
						}
						if (known->second)
						{
							dst.cullDist = 1;
							hide(dst);
							if (!(dst.flags & zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW))
							{
								dst.flags |= zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW;
								no_shadow++;
							}
							dst.sunShadowFlags = 0;

							const auto& p = src.placement;
							constexpr auto deg = 180.0 / 3.14159265358979323846;
							const auto yaw = std::atan2(p.axis[0][1], p.axis[0][0]) * deg;
							const auto pitch = std::atan2(-p.axis[0][2], std::hypot(p.axis[0][0], p.axis[0][1])) * deg;
							const auto roll = std::atan2(p.axis[1][2], p.axis[2][2]) * deg;
							map_entities::entity e{};
							e.set("classname", "script_model");
							e.set("model", src.model->name);
							e.set("origin", utils::string::va("%g %g %g", p.origin[0], p.origin[1], p.origin[2]));
							e.set("angles", utils::string::va("%g %g %g", pitch, yaw, roll));
							script_models.push_back(std::move(e));
							moved[src.model->name]++;
							if (std::fabs(p.scale - 1.0f) > 1e-4f)
							{
								scaled++;
							}
						}
					}

					for (const auto& group : clusters.clusters)
					{
						const auto index = clusters.iw7_index[group.members.front()];
						auto& dst = world->dpvs.smodelDrawInsts[index];
						for (auto k = 0; k < 3; k++)
						{
							dst.placement.origin[k] = group.origin[k];
							for (auto c = 0; c < 3; c++)
							{
								dst.placement.axis[k][c] = k == c ? 1.0f : 0.0f;
							}
						}
						dst.placement.scale = 1.0f;
						dst.model = allocator.allocate<zonetool::iw7::XModel>();
						dst.model->name = allocator.duplicate_string(group.name);
						dst.modelLightmapInfo.lightmapIndex = -1;
						dst.cullDist = group.too_many_surfaces ? 1 : 0;
						dst.flags = zonetool::iw7::STATIC_MODEL_FLAG_SCALE_6 | zonetool::iw7::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
						const auto by_proxies = std::ranges::all_of(group.members, [&](const unsigned int i) { return clusters.proxied[i] != 0; });
						const auto shadow = group.casts_shadow && !group.too_many_surfaces && !by_proxies;
						if (!shadow)
						{
							dst.flags |= zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW;
							no_shadow++;
						}
						dst.sunShadowFlags = shadow ? sun_mask : 0;
						dst.primaryLightEnvIndex = 0;
						dst.reflectionProbeIndex = 0;
						dst.firstMtlSkinIndex = 0;
						dst.transientZone = 0;

						auto& inst = world->dpvs.smodelInsts[index];
						set_bounds(inst.bounds, group.mins, group.maxs);
						std::memcpy(inst.lightingOrigin, group.lighting_origin, sizeof(inst.lightingOrigin));

						if (group.too_many_surfaces)
						{
							hide(dst);
							map_entities::entity e{};
							e.set("classname", "script_model");
							e.set("model", group.name);
							e.set("origin", utils::string::va("%g %g %g", group.origin[0], group.origin[1], group.origin[2]));
							e.set("angles", "0 0 0");
							script_models.push_back(std::move(e));
							moved[group.name]++;
						}
					}

					for (auto k = 0u; k < clusters.proxies.size(); k++)
					{
						const auto& proxy = clusters.proxies[k];
						const auto index = clusters.proxy_begin + k;
						auto& dst = world->dpvs.smodelDrawInsts[index];
						for (auto a = 0; a < 3; a++)
						{
							dst.placement.origin[a] = proxy.origin[a];
							for (auto c = 0; c < 3; c++)
							{
								dst.placement.axis[a][c] = a == c ? 1.0f : 0.0f;
							}
						}
						dst.placement.scale = 1.0f;
						dst.model = allocator.allocate<zonetool::iw7::XModel>();
						dst.model->name = allocator.duplicate_string(proxy.name);
						dst.modelLightmapInfo.lightmapIndex = -1;
						dst.cullDist = 0;
						dst.flags = zonetool::iw7::STATIC_MODEL_FLAG_SCALE_6 | zonetool::iw7::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
						dst.sunShadowFlags = sun_mask;
						dst.primaryLightEnvIndex = 0;
						dst.reflectionProbeIndex = 0;
						dst.firstMtlSkinIndex = 0;
						dst.transientZone = 0;

						auto& inst = world->dpvs.smodelInsts[index];
						set_bounds(inst.bounds, proxy.mins, proxy.maxs);
						std::memcpy(inst.lightingOrigin, proxy.origin, sizeof(inst.lightingOrigin));
					}

					if (!script_models.empty())
					{
						std::string text;
						for (const auto& [name, n] : moved)
						{
							text += utils::string::va(" %s %u", name.data(), n);
						}
						ZONETOOL_INFO("gfxworld: %zu static models of LODs over 16 surfaces placed as script_models:%s", script_models.size(),
							text.data());
						if (scaled)
						{
							ZONETOOL_WARNING("gfxworld: %u of those static models are scaled; IW7's script_model spawns at scale 1", scaled);
						}
					}
					map_entities::set_script_models(std::move(script_models));

					world->dpvs.lodData = allocator.allocate_array<unsigned int>(count + 1);
					for (auto i = 0u; i < count; i++)
					{
						world->dpvs.lodData[i + 1] = i;
					}

					world->dpvs.sortedSmodelIndices = allocator.allocate_array<unsigned short>(count);
					for (auto i = 0u; i < count; i++)
					{
						world->dpvs.sortedSmodelIndices[i] = static_cast<unsigned short>(i);
					}

					ZONETOOL_INFO("gfxworld: %u static models (%zu models placed single, %zu merged ones, %zu shadow proxies, %u without "
						"shadows of their own)", count, model_stubs.size(), clusters.clusters.size(), clusters.proxies.size(), no_shadow);
					{
						std::map<std::string, unsigned int> brush;
						for (auto i = 0u; i < bo3_count; i++)
						{
							const auto* n = asset->dpvs.smodelDrawInsts[i].model->name;
							if (n && n[0] == '*')
							{
								brush[n]++;
							}
						}
						for (const auto& [n, c] : brush)
						{
							ZONETOOL_INFO("gfxworld: %u static models name the brush model %s", c, n.data());
						}
					}
				}

				void convert_brush_models(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, const surface_plan& plan,
					utils::memory::allocator& allocator)
				{
					world->modelCount = asset->modelCount;
					world->models = allocator.allocate_array<zonetool::iw7::GfxBrushModel>(asset->modelCount);
					for (auto m = 0; m < asset->modelCount; m++)
					{
						const auto& src = asset->models[m];
						auto& dst = world->models[m];

						set_bounds(dst.bounds, src.bounds[0], src.bounds[1]);
						dst.radius = std::sqrt(dst.bounds.halfSize[0] * dst.bounds.halfSize[0]
							+ dst.bounds.halfSize[1] * dst.bounds.halfSize[1]
							+ dst.bounds.halfSize[2] * dst.bounds.halfSize[2]);

						if (src.surfaceCount > 0xFFFF)
						{
							ZONETOOL_FATAL("gfxworld: brush model %d has %u surfaces", m, src.surfaceCount);
						}
						dst.surfaceCount = static_cast<unsigned short>(src.surfaceCount);
						dst.startSurfIndex = src.startSurfIndex;

						if (m == 0)
						{
							if (src.startSurfIndex == 0 && src.surfaceCount == asset->dpvs.staticSurfaceCount)
							{
								const auto added = (plan.sky != ~0u ? 1u : 0u) + static_cast<unsigned int>(plan.materials.size() - plan.prop_begin);
								if (src.surfaceCount + added > 0xFFFF)
								{
									ZONETOOL_FATAL("gfxworld: brush model 0 would hold %u surfaces", src.surfaceCount + added);
								}
								dst.surfaceCount = static_cast<unsigned short>(src.surfaceCount + added);
							}
						}
						else if (src.surfaceCount && src.startSurfIndex != 0xFFFFFFFF)
						{
							dst.startSurfIndex = plan.remap[src.startSurfIndex];
							for (auto s = src.startSurfIndex; s < src.startSurfIndex + src.surfaceCount; s++)
							{
								const auto moved = plan.remap[s];
								if (moved != dst.startSurfIndex + (s - src.startSurfIndex))
								{
									ZONETOOL_FATAL("gfxworld: brush model %d surface %u moved to %u, out of its run", m, s, moved);
								}
							}
						}
					}
				}

				bool in_play_area(const float* mins, const float* maxs)
				{
					return umbra_play_areas.empty() || std::ranges::any_of(umbra_play_areas, [&](const play_area& area)
					{
						return mins[0] >= area.mins[0] && mins[1] >= area.mins[1] && maxs[0] <= area.maxs[0] && maxs[1] <= area.maxs[1];
					});
				}

				std::uint32_t drop_far_triangles(utils::umbra::tome_model& model)
				{
					if (umbra_play_areas.empty())
					{
						return 0;
					}
					const auto before = model.indices.size();
					std::vector<std::uint32_t> kept;
					for (std::size_t i = 0; i + 2 < before; i += 3)
					{
						play_area box;
						for (auto axis = 0u; axis < 2; axis++)
						{
							std::tie(box.mins[axis], box.maxs[axis]) = std::minmax({ model.vertices[model.indices[i] * 3 + axis],
								model.vertices[model.indices[i + 1] * 3 + axis], model.vertices[model.indices[i + 2] * 3 + axis] });
						}
						if (std::ranges::any_of(umbra_play_areas, [&](const play_area& area) { return area.touches(box); }))
						{
							kept.insert(kept.end(), { model.indices[i], model.indices[i + 1], model.indices[i + 2] });
						}
					}
					model.indices = std::move(kept);

					std::vector<std::uint32_t> remap(model.vertices.size() / 3, UINT32_MAX);
					std::vector<float> vertices;
					for (auto& index : model.indices)
					{
						auto& slot = remap[index];
						if (slot == UINT32_MAX)
						{
							slot = static_cast<std::uint32_t>(vertices.size() / 3);
							vertices.insert(vertices.end(), &model.vertices[index * 3], &model.vertices[index * 3] + 3);
						}
						index = slot;
					}
					model.vertices = std::move(vertices);
					return static_cast<std::uint32_t>((before - model.indices.size()) / 3);
				}

				constexpr float umbra_view_half_extent = 262144.0f;
				constexpr auto umbra_box_target = utils::umbra::SCENE_OBJECT_TARGET | utils::umbra::SCENE_OBJECT_VOLUME;

				void generate_umbra_tome(zonetool::iw7::GfxWorld* world, const zonetool::iw7::GfxWorldTransientZone* zone,
					const surface_plan& plan, utils::memory::allocator& allocator)
				{
					namespace umbra = utils::umbra;

					umbra::tome_input input{};
					input.name = world->baseName;
					if (umbra_smallest_hole > 0.0f)
					{
						input.params.smallest_hole = umbra_smallest_hole;
						ZONETOOL_INFO("umbra: smallest hole %g (BO3 worldspawn umbraSmallestHole)", umbra_smallest_hole);
					}

					umbra::scene_view_volume volume{};
					for (auto k = 0; k < 3; k++)
					{
						volume.mins[k] = -umbra_view_half_extent;
						volume.maxs[k] = umbra_view_half_extent;
					}
					input.view_volumes.push_back(volume);
					const auto view_box = input.add_box_model(volume.mins, volume.maxs);

					const auto static_count = world->dpvs.staticSurfaceCount;
					std::vector<unsigned int> sorted_slot(static_count);
					for (auto k = 0u; k < static_count; k++)
					{
						sorted_slot[world->dpvs.sortedSurfIndex[k]] = k;
					}

					auto occluders = 0u, triangles = 0u, far_surfaces = 0u, far_triangles = 0u;
					for (auto i = 0u; i < static_count; i++)
					{
						const auto& surface = world->dpvs.surfaces[i];
						const auto& material = *plan.materials[plan.order[i]];
						const auto user_id = umbra::USER_ID_SURFACE | (sorted_slot[i] & umbra::USER_ID_INDEX_MASK);

						if (plan.order[i] == plan.sky)
						{
							input.objects.push_back({ view_box, user_id, umbra_box_target });
							continue;
						}

						umbra::tome_model model{};
						std::vector<int> remap(surface.tris.vertexCount, -1);
						float surf_mins[3] = { FLT_MAX, FLT_MAX, FLT_MAX };
						float surf_maxs[3] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
						for (auto k = 0u; k < surface.tris.triCount * 3u; k++)
						{
							const auto index = world->draw.indices[surface.tris.baseIndex + k];
							if (remap[index] < 0)
							{
								const auto* xyz = zone->vd.vertices[surface.tris.firstVertex + index].xyz;
								remap[index] = static_cast<int>(model.vertices.size() / 3);
								model.vertices.insert(model.vertices.end(), xyz, xyz + 3);
								for (auto c = 0; c < 3; c++)
								{
									surf_mins[c] = std::min(surf_mins[c], xyz[c]);
									surf_maxs[c] = std::max(surf_maxs[c], xyz[c]);
								}
							}
							model.indices.push_back(static_cast<std::uint32_t>(remap[index]));
						}
						triangles += surface.tris.triCount;
						auto thin_axes = 0;
						for (auto c = 0; c < 3; c++)
						{
							if (surf_maxs[c] - surf_mins[c] < input.params.smallest_hole)
							{
								thin_axes++;
							}
						}
						if (thin_axes >= 2 && !model.vertices.empty())
						{
							const float mins[3] = { surf_mins[0] - 256.0f, surf_mins[1] - 256.0f, surf_mins[2] - 256.0f };
							const float maxs[3] = { surf_maxs[0] + 256.0f, surf_maxs[1] + 256.0f, surf_maxs[2] + 256.0f };
							input.objects.push_back({ input.add_box_model(mins, maxs), user_id, umbra_box_target });
							continue;
						}
						const auto occludes = material.cls == world_material::surface_class::opaque && !material.alpha_test;
						if (!in_play_area(surf_mins, surf_maxs))
						{
							far_surfaces++;
							input.objects.push_back({ input.add_box_model(surf_mins, surf_maxs), user_id, umbra_box_target });
							far_triangles += occludes ? drop_far_triangles(model) : 0;
							if (occludes && !model.indices.empty())
							{
								occluders++;
								input.models.emplace_back(std::move(model));
								input.objects.push_back({ static_cast<std::uint32_t>(input.models.size() - 1), user_id,
									static_cast<std::uint32_t>(umbra::SCENE_OBJECT_OCCLUDER) });
							}
							continue;
						}
						input.models.emplace_back(std::move(model));

						auto flags = static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET);
						if (occludes)
						{
							flags |= umbra::SCENE_OBJECT_OCCLUDER;
							occluders++;
						}
						input.objects.push_back({ static_cast<std::uint32_t>(input.models.size() - 1), user_id, flags });
					}

					auto smodel_occluders = 0u, smodel_occluder_triangles = 0u;
					for (auto i = 0u; i < world->dpvs.smodelCount; i++)
					{
						std::vector<std::array<float, 6>> member_bounds;
						umbra::tome_model occluder{};
						static_model_clusters::umbra_geometry(i, member_bounds, occluder.vertices, occluder.indices);
						far_triangles += drop_far_triangles(occluder);
						const auto user_id = umbra::USER_ID_SMODEL | (i + 1);
						if (member_bounds.empty())
						{
							const auto& bounds = world->dpvs.smodelInsts[i].bounds;
							float mins[3], maxs[3];
							for (auto k = 0; k < 3; k++)
							{
								mins[k] = bounds.midPoint[k] - bounds.halfSize[k];
								maxs[k] = bounds.midPoint[k] + bounds.halfSize[k];
							}
							input.objects.push_back({ input.add_box_model(mins, maxs), user_id, umbra_box_target });
						}
						else
						{
							umbra::tome_model boxes{};
							for (const auto& b : member_bounds)
							{
								const auto first = static_cast<std::uint32_t>(boxes.vertices.size() / 3);
								for (auto corner = 0; corner < 8; corner++)
								{
									boxes.vertices.push_back(b[(corner & 1) ? 3 : 0]);
									boxes.vertices.push_back(b[(corner & 2) ? 4 : 1]);
									boxes.vertices.push_back(b[(corner & 4) ? 5 : 2]);
								}
								static constexpr std::uint32_t faces[36] = { 0, 2, 1, 1, 2, 3, 4, 5, 6, 5, 7, 6, 0, 1, 4, 1, 5, 4,
									2, 6, 3, 3, 6, 7, 0, 4, 2, 2, 4, 6, 1, 3, 5, 3, 7, 5 };
								for (const auto f : faces)
								{
									boxes.indices.push_back(first + f);
								}
							}
							input.models.emplace_back(std::move(boxes));
							input.objects.push_back({ static_cast<std::uint32_t>(input.models.size() - 1), user_id, umbra_box_target });
						}
						if (!occluder.indices.empty())
						{
							smodel_occluders++;
							smodel_occluder_triangles += static_cast<unsigned int>(occluder.indices.size() / 3);
							input.models.emplace_back(std::move(occluder));
							input.objects.push_back({ static_cast<std::uint32_t>(input.models.size() - 1), user_id,
								static_cast<std::uint32_t>(umbra::SCENE_OBJECT_OCCLUDER) });
						}
					}
					ZONETOOL_INFO("umbra: %u static models occlude with %u opaque triangles", smodel_occluders, smodel_occluder_triangles);
					ZONETOOL_INFO("umbra: %u surfaces reach past the play area (targets by their box), %u far triangles do not occlude",
						far_surfaces, far_triangles);

					const auto* com_world = comworld::converted();
					auto bounded_lights = 0u;
					for (auto i = 0u; i < world->primaryLightCount; i++)
					{
						auto model = view_box;
						const auto& light = com_world->primaryLights[i];
						if ((light.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT || light.type == zonetool::iw7::GFX_LIGHT_TYPE_OMNI)
							&& light.radius > 0.0f)
						{
							float mins[3], maxs[3];
							for (auto k = 0; k < 3; k++)
							{
								mins[k] = light.origin[k] - light.radius;
								maxs[k] = light.origin[k] + light.radius;
							}
							model = input.add_box_model(mins, maxs);
							bounded_lights++;
						}
						input.objects.push_back({ model, umbra::USER_ID_PRIMARY_LIGHT | i, umbra_box_target });
					}

					const auto& probes = world->draw.reflectionProbeData;
					for (auto i = 0u; i < probes.reflectionProbeInstanceCount; i++)
					{
						const auto& obb = probes.reflectionProbeInstances[i].volumeObb;
						auto model = view_box;
						if (std::max({ obb.halfSize[0], obb.halfSize[1], obb.halfSize[2] }) < umbra_view_half_extent)
						{
							const float* axes[3] = { obb.xAxis, obb.yAxis, obb.zAxis };
							float mins[3], maxs[3];
							for (auto k = 0; k < 3; k++)
							{
								const auto extent = std::fabs(axes[0][k]) * obb.halfSize[0] + std::fabs(axes[1][k]) * obb.halfSize[1]
									+ std::fabs(axes[2][k]) * obb.halfSize[2];
								mins[k] = obb.center[k] - extent;
								maxs[k] = obb.center[k] + extent;
							}
							model = input.add_box_model(mins, maxs);
						}
						input.objects.push_back({ model, umbra::USER_ID_REFLECTION_PROBE | i, umbra_box_target });
					}

					ZONETOOL_INFO("umbra: %u surfaces (%u occluders, %u triangles), %u static models, %u of %u primary lights bounded, "
						"%u reflection probe instances", static_count, occluders, triangles, world->dpvs.smodelCount, bounded_lights,
						world->primaryLightCount, probes.reflectionProbeInstanceCount);

					const auto log = [](const std::string& line)
					{
						ZONETOOL_INFO("umbra: %s", line.data());
					};

					constexpr float grow_by[] = { 256.0f, 1024.0f, 4096.0f }; // every object must come back from the optimizer or IW7 never draws it
					std::unordered_map<std::uint32_t, std::array<float, 6>> original_bounds;
					umbra::tome_result result{};
					for (auto attempt = 0u;; attempt++)
					{
						if (!umbra::generate_tome(input, result, log))
						{
							ZONETOOL_FATAL("umbra: %s", result.error.data());
						}

						const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
						const std::unordered_set<std::uint32_t> present(ids.begin(), ids.end());
						std::vector<std::uint32_t> dropped_ids;
						const umbra::tome_object* always_visible = nullptr;
						for (const auto& object : input.objects)
						{
							if (!(object.flags & umbra::SCENE_OBJECT_TARGET))
							{
								continue;
							}
							if (!present.contains(object.user_id))
							{
								dropped_ids.push_back(object.user_id);
							}
							else if (object.model == view_box)
							{
								always_visible = &object;
							}
						}
						if (!dropped_ids.empty() && always_visible && umbra::add_user_ids(result.data, dropped_ids, always_visible->user_id))
						{
							umbra::inspect_tome(result.data.data(), result.data.size(), result.stats);
							ZONETOOL_INFO("umbra: the optimizer left out %zu of %zu objects; added them to always visible object 0x%X",
								dropped_ids.size(), input.objects.size(), always_visible->user_id);
							break;
						}

						std::uint32_t dropped[8]{};
						auto missing = 0u;
						for (auto o = 0u; o < input.objects.size(); o++)
						{
							auto& object = input.objects[o];
							if (present.contains(object.user_id) || !(object.flags & umbra::SCENE_OBJECT_TARGET))
							{
								continue;
							}
							missing++;
							dropped[(object.user_id >> 28) & 7]++;
							if (attempt > std::size(grow_by))
							{
								continue;
							}

							auto bounds = original_bounds.find(o);
							if (bounds == original_bounds.end())
							{
								std::array<float, 6> b{ FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX };
								const auto& v = input.models[object.model].vertices;
								for (auto k = 0u; k + 2 < v.size(); k += 3)
								{
									for (auto c = 0; c < 3; c++)
									{
										b[c] = std::min(b[c], v[k + c]);
										b[3 + c] = std::max(b[3 + c], v[k + c]);
									}
								}
								bounds = original_bounds.emplace(o, b).first;
							}
							if (attempt < std::size(grow_by))
							{
								const auto& b = bounds->second;
								const float mins[3] = { b[0] - grow_by[attempt], b[1] - grow_by[attempt], b[2] - grow_by[attempt] };
								const float maxs[3] = { b[3] + grow_by[attempt], b[4] + grow_by[attempt], b[5] + grow_by[attempt] };
								object.model = input.add_box_model(mins, maxs);
							}
							else
							{
								object.model = view_box;
							}
							object.flags = umbra_box_target;
						}
						if (!missing)
						{
							break;
						}
						if (attempt > std::size(grow_by))
						{
							ZONETOOL_FATAL("umbra: %u objects are still missing from the tome as boxes around the whole view volume", missing);
						}
						const auto how = attempt < std::size(grow_by) ? "their bounds grown by " + std::to_string(static_cast<int>(grow_by[attempt]))
							: std::string("boxes around the view volume");
						ZONETOOL_INFO("umbra: the optimizer left out %u of %zu objects (%u surfaces, %u static models, %u lights, %u reflection "
							"probe instances); generating again with them as %s", missing, input.objects.size(), dropped[0], dropped[1],
							dropped[4], dropped[5], how.data());
						for (auto o = 0u; o < input.objects.size(); o++)
						{
							const auto& object = input.objects[o];
							if (present.contains(object.user_id) || !(object.flags & umbra::SCENE_OBJECT_TARGET))
							{
								continue;
							}
							const auto kind = (object.user_id >> 28) & 7;
							const auto idx = object.user_id & umbra::USER_ID_INDEX_MASK;
							const auto& b = original_bounds.at(o);
							const auto dx = b[3] - b[0], dy = b[4] - b[1], dz = b[5] - b[2];
							if (kind == 0 && idx < static_count)
							{
								const auto surf_idx = world->dpvs.sortedSurfIndex[idx];
								const auto& surface = world->dpvs.surfaces[surf_idx];
								const auto* mat_name = surface.material && surface.material->name ? surface.material->name : "?";
								ZONETOOL_INFO("umbra:   dropped surface slot %u (surf %u, \"%s\", %u tris, size %.2f x %.2f x %.2f, min %.1f %.1f %.1f max %.1f %.1f %.1f)",
									idx, surf_idx, mat_name, surface.tris.triCount, dx, dy, dz, b[0], b[1], b[2], b[3], b[4], b[5]);
							}
							else
							{
								ZONETOOL_INFO("umbra:   dropped object kind %u id 0x%X (size %.2f x %.2f x %.2f, min %.1f %.1f %.1f max %.1f %.1f %.1f)",
									kind, object.user_id, dx, dy, dz, b[0], b[1], b[2], b[3], b[4], b[5]);
							}
						}
					}

					const auto& stats = result.stats;
					ZONETOOL_INFO("umbra: tome version 0x%X, %u bytes, %d objects (%u user IDs), %d tiles (%d leaf), %u cells "
						"(%u without portals), %u cell portals, generated in %.1f s", stats.version, stats.size, stats.object_count,
						stats.user_id_count, stats.tile_count, stats.leaf_tile_count, stats.cell_count, stats.cells_without_portals,
						stats.portal_count, result.generation_seconds);

					world->numUmbraGates = 0;
					world->umbraGates = nullptr;
					world->umbraTomeSize = static_cast<unsigned int>(result.data.size());
					world->umbraTomeData = allocator.allocate_array<char>(result.data.size());
					std::memcpy(world->umbraTomeData, result.data.data(), result.data.size());
				}
			}

			zonetool::iw7::GfxWorld* convert(GfxWorld* asset, utils::memory::allocator& allocator)
			{
				auto* world = allocator.allocate<zonetool::iw7::GfxWorld>();

				const auto* com_world = comworld::converted();
				if (!com_world)
				{
					ZONETOOL_FATAL("gfxworld: the ComWorld has to be converted first (primary lights)");
				}
				comworld::export_flicker(asset);

				if (const auto* points = option("probe_sample"))
				{
					probe_lighting::evaluator eval(asset, map::lighting_state());
					for (const auto& text : utils::string::split(points, ';'))
					{
						float p[3]{};
						if (std::sscanf(text.data(), "%f %f %f", &p[0], &p[1], &p[2]) != 3)
						{
							continue;
						}
						const auto v = eval.volume_at(p);
						eval.load(v);
						const float normals[5][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 } };
						float out[5][3]{};
						eval.diffuse(v, p, normals, 5, out);
						ZONETOOL_INFO("probe sample (%g %g %g) volume %u: +x %.4f %.4f %.4f | -x %.4f %.4f %.4f | +y %.4f %.4f %.4f | -y %.4f %.4f %.4f | +z %.4f %.4f %.4f",
							p[0], p[1], p[2], v, out[0][0], out[0][1], out[0][2], out[1][0], out[1][1], out[1][2], out[2][0], out[2][1], out[2][2],
							out[3][0], out[3][1], out[3][2], out[4][0], out[4][1], out[4][2]);
						eval.unload(v);
					}
					std::fflush(stdout);
					std::_Exit(0);
				}

				constexpr auto sun_count = 1u;

				const auto base_name = map::map_name(asset->name);
				world->name = allocator.duplicate_string(map::bsp_name(asset->name));
				world->baseName = allocator.duplicate_string(base_name);
				world->bspVersion = 159;
				world->surfaceCount = static_cast<unsigned int>(asset->surfaceCount);

				world->lastSunPrimaryLightIndex = sun_count;
				world->primaryLightCount = com_world->primaryLightCount;
				world->movingScriptablePrimaryLightCount = 0;

				world->sortKeyLitDecal = sort_key_lit_decal;
				world->sortKeyEffectDecal = sort_key_effect_decal;
				world->sortKeyTopDecal = sort_key_top_decal;
				world->sortKeyEffectAuto = sort_key_effect_auto;
				world->sortKeyDistortion = sort_key_distortion;
				world->sortKeyEffectDistortion = sort_key_effect_distortion;
				world->sortKey2D = sort_key_2d;
				world->sortKeyOpaqueBegin = sort_key_opaque_begin;
				world->sortKeyOpaqueEnd = sort_key_opaque_end;
				world->sortKeyDecalBegin = sort_key_decal_begin;
				world->sortKeyDecalEnd = sort_key_decal_end;
				world->sortKeyTransBegin = sort_key_trans_begin;
				world->sortKeyTransEnd = sort_key_trans_end;
				world->sortKeyEmissiveBegin = sort_key_emissive_begin;
				world->sortKeyEmissiveEnd = sort_key_emissive_end;

				convert_planes_and_nodes(asset, world, allocator);

				const auto sky = world_sky::convert(asset);
				world_material::info sky_info{};
				if (sky)
				{
					sky_info.name = sky->material;
					sky_info.cls = world_material::surface_class::opaque;
					sky_info.sort_key = sky->sort_key;
					sky_info.casts_shadow = false;
					sky_info.lightmapped = false;
				}

				auto* zone = convert_transient_zone(asset, base_name, sky.has_value(), allocator);
				world->draw.transientZoneCount = 1;
				world->draw.transientZones[0] = zone;
				static_model_clusters::make_plan(asset, map::map_name(asset->name));

				world->draw.iesLookupTexture = allocator.allocate<zonetool::iw7::GfxImage>();
				world->draw.iesLookupTexture->name = allocator.duplicate_string(map::world_asset_name("*ieslookup", asset->name));
				{
					unsigned char ies_pixels[4] = { 0xFF, 0x00, 0x00, 0x00 };
					zonetool::iw7::GfxImage ies{};
					ies.imageFormat = DXGI_FORMAT_R8_UNORM;
					ies.flags = 0x00018003u;
					ies.mapType = zonetool::iw7::MAPTYPE_1D;
					ies.semantic = zonetool::iw7::TS_FUNCTION;
					ies.category = zonetool::iw7::IMG_CATEGORY_AUTO_GENERATED;
					ies.dataLen1 = sizeof(ies_pixels);
					ies.dataLen2 = sizeof(ies_pixels);
					ies.width = 1;
					ies.height = 1;
					ies.depth = 1;
					ies.numElements = 1;
					ies.levelCount = 1;
					ies.streamed = 0;
					ies.pixelData = ies_pixels;
					ies.name = world->draw.iesLookupTexture->name;
					zonetool::iw7::gfx_image::dump(&ies);
				}

				{
					auto props = volume_decals::prepare(asset);
					std::unordered_set<const Material*> seen(props.begin(), props.end());
					for (const auto& group : static_model_clusters::current().world_clusters)
					{
						for (const auto i : group.members)
						{
							for (const auto& [mesh, mats] : xmodel::lod_meshes(asset->dpvs.smodelDrawInsts[i].model))
							{
								for (const auto* material : mats)
								{
									if (material && seen.insert(material).second)
									{
										props.push_back(material);
									}
								}
							}
						}
					}
					world_material::prepare(asset, props);
					record_world_uvs(asset);
				}
				static_model_clusters::plan_shadow_proxies(asset, map::map_name(asset->name));

				const auto props = place_world_groups(asset, zone, allocator);
				auto unlisted_slot = 0;
				{
					std::vector<extra_leaf> leaves;
					const auto first_slot = asset->dpvs.staticSurfaceCount + (sky ? 1u : 0u);
					for (auto g = 0u; g < props.group_begin.size(); g++)
					{
						const auto begin = props.group_begin[g];
						const auto end = g + 1 < props.group_begin.size() ? props.group_begin[g + 1] : static_cast<unsigned int>(props.surfaces.size());
						if (begin == end)
						{
							continue;
						}
						extra_leaf leaf{};
						leaf.begin = first_slot + begin;
						leaf.count = end - begin;
						for (auto k = 0; k < 3; k++)
						{
							leaf.mins[k] = FLT_MAX;
							leaf.maxs[k] = -FLT_MAX;
						}
						for (auto s = begin; s < end; s++)
						{
							for (auto k = 0; k < 3; k++)
							{
								leaf.mins[k] = std::min(leaf.mins[k], props.surfaces[s].mins[k]);
								leaf.maxs[k] = std::max(leaf.maxs[k], props.surfaces[s].maxs[k]);
							}
						}
						leaves.push_back(leaf);
					}
					unlisted_slot = convert_cells(asset, world, zone, sky.has_value(), leaves, allocator);
				}

				const auto static_count = asset->dpvs.staticSurfaceCount + (sky ? 1u : 0u) + static_cast<unsigned int>(props.surfaces.size());
				world->dpvs.surfaceVisDataCount = (static_count + 31) >> 5;
				world->dpvs.primaryLightVisDataCount = (world->primaryLightCount + 31) >> 5;

				const auto plan = plan_surfaces(asset, sky ? &sky_info : nullptr, props);
				world->surfaceCount = static_cast<unsigned int>(plan.order.size());
				apply_uv_periods(asset, zone, plan);
				apply_vertex_alpha_white(zone, plan);
				apply_vertex_alpha_map(zone, plan);
				restore_source_colors(asset, zone, plan);
				convert_surfaces(asset, world, plan, props, sun_count, allocator);

				std::vector<std::uint8_t> occluders(world->dpvs.staticSurfaceCount);
				std::vector<std::uint8_t> casters(world->dpvs.staticSurfaceCount);
				std::vector<std::uint8_t> sun_occluders(world->dpvs.staticSurfaceCount);
				for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
				{
					const auto& material = *plan.materials[plan.order[i]];
					occluders[i] = plan.order[i] != plan.sky && material.cls == world_material::surface_class::opaque && !material.alpha_test;
					const auto blocks = occluders[i] || (plan.order[i] != plan.sky && material.cls == world_material::surface_class::shadow_only);
					casters[i] = blocks && (world->dpvs.surfaces[i].flags & 1);
					sun_occluders[i] = casters[i] && plan.order[i] < plan.prop_begin;
				}
				static_model_clusters::plan_world_proxies(world, zone, casters, base_name);
				world->dpvs.smodelVisDataCount = (static_model_clusters::current().iw7_count + 31) >> 5;
				convert_static_models(asset, world, sun_count, allocator);
				{
					auto* root = zone->aabbTrees[0].aabbTree; // IW7 tests smodelIndexes only on leaf nodes: every static model must be in a leaf
					std::vector<char> listed_in_leaf(world->dpvs.smodelCount, 0);
					for (auto n = 0; n < zone->aabbTreeCounts[0].aabbTreeCount; n++)
					{
						const auto& node = root[n];
						if (node.childCount == 0)
						{
							for (auto m = 0; m < node.smodelIndexCount; m++)
							{
								listed_in_leaf[node.smodelIndexes[m]] = 1;
							}
						}
					}
					std::vector<char> listed_in_root(world->dpvs.smodelCount, 0);
					for (auto m = 0; m < root->smodelIndexCount; m++)
					{
						listed_in_root[root->smodelIndexes[m]] = 1;
					}
					std::vector<unsigned short> leaf_list;
					std::vector<unsigned short> root_list(root->smodelIndexes, root->smodelIndexes + root->smodelIndexCount);
					auto added_root = 0u;
					for (auto m = 0u; m < world->dpvs.smodelCount; m++)
					{
						if (!listed_in_leaf[m])
						{
							leaf_list.push_back(static_cast<unsigned short>(m));
							if (!listed_in_root[m])
							{
								root_list.push_back(static_cast<unsigned short>(m));
								added_root++;
							}
						}
					}
					if (!leaf_list.empty())
					{
						auto& leaf = root[unlisted_slot];
						leaf.bounds = world->dpvs.smodelInsts[leaf_list[0]].bounds;
						leaf.smodelIndexCount = static_cast<unsigned short>(leaf_list.size());
						leaf.smodelIndexes = allocator.allocate_array<unsigned short>(leaf_list.size());
						std::memcpy(leaf.smodelIndexes, leaf_list.data(), sizeof(unsigned short) * leaf_list.size());
					}
					if (added_root)
					{
						root->smodelIndexCount = static_cast<unsigned short>(root_list.size());
						root->smodelIndexes = allocator.allocate_array<unsigned short>(root_list.size());
						std::memcpy(root->smodelIndexes, root_list.data(), sizeof(unsigned short) * root_list.size());
					}
					auto grown = 0u;
					enclose_static_models(root, world, grown);
					ZONETOOL_INFO("gfxworld: %zu static models not in an AABB leaf added to a root leaf (%u added to root); %u nodes grown to enclose their "
						"static models (IW7 culls a node's list by its bounds; BO3's nodes list models reaching past them)", leaf_list.size(), added_root, grown);
				}
				convert_brush_models(asset, world, plan, allocator);

				if (sky)
				{
					world->skyCount = 1;
					world->skies = allocator.allocate_array<zonetool::iw7::GfxSky>(1);
					auto& entry = world->skies[0];
					entry.skySurfCount = 1;
					entry.skyStartSurfs = allocator.allocate_array<int>(1);
					entry.skyStartSurfs[0] = static_cast<int>(asset->dpvs.staticSurfaceCount);
					entry.skyImage = allocator.allocate<zonetool::iw7::GfxImage>();
					entry.skyImage->name = allocator.duplicate_string(sky->image);
					entry.skySamplerState = sky->sampler_state;
				}

				world->dpvs.sunShadowOptCount = sun_count;
				world->dpvs.sunSurfVisDataCount = (world->dpvs.surfaceVisDataCount + 31) & ~31u;

				{
					float mins[3], maxs[3];
					for (auto k = 0; k < 3; k++)
					{
						mins[k] = asset->mins[k] - (sky ? 1.0f : 0.0f);
						maxs[k] = asset->maxs[k] + (sky ? 1.0f : 0.0f);
					}
					set_bounds(world->bounds, mins, maxs);
				}
				world->checksum = asset->checksum;

				world->materialMemoryCount = asset->materialMemoryCount;
				world->materialMemory = allocator.allocate_array<zonetool::iw7::MaterialMemory>(asset->materialMemoryCount);
				for (auto i = 0; i < asset->materialMemoryCount; i++)
				{
					auto* stub = allocator.allocate<zonetool::iw7::Material>();
					stub->name = allocator.duplicate_string(world_material::get(asset->materialMemory[i].material).name);
					world->materialMemory[i].material = stub;
					world->materialMemory[i].memory = asset->materialMemory[i].memory;
				}

				world->materialLod0SizeThreshold = 0.5f;

				const auto prop_dynents = static_cast<unsigned int>(map::placed_dynents().props.size());
				for (auto i = 0; i < 2; i++)
				{
					world->dpvsDyn.dynEntClientCount[i] = i == 0 ? map::reserved_dynents + prop_dynents : 0;
					world->dpvsDyn.dynEntClientWordCount[i] = (world->dpvsDyn.dynEntClientCount[i] + 31) >> 5;
				}

				const auto static_lights = world->primaryLightCount - world->lastSunPrimaryLightIndex
					- world->movingScriptablePrimaryLightCount - 1;
				world->staticSpotOmniPrimaryLightCountAligned = (static_lights + 31) & ~31u;
				world->primaryLightMotionDetectBitsEntries = world->staticSpotOmniPrimaryLightCountAligned >> 4;
				world->entityMotionBitsEntries = 134;
				world->numPrimaryLightEntityShadowVisEntries = world->staticSpotOmniPrimaryLightCountAligned * 0x86;
				for (auto i = 0; i < 2; i++)
				{
					world->dynEntMotionBitsEntries[i] = ((world->dpvsDyn.dynEntClientCount[i] + 31) >> 5) * 2;
					world->numPrimaryLightDynEntShadowVisEntries[i] =
						(world->staticSpotOmniPrimaryLightCountAligned * world->dpvsDyn.dynEntClientCount[i]) >> 4;
				}

				world->lightRegion = allocator.allocate_array<zonetool::iw7::GfxLightRegion>(world->primaryLightCount);

				{
					std::map<std::string, std::uint32_t> left_out;
					for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
					{
						if (sun_occluders[i] || plan.order[i] == plan.sky)
						{
							continue;
						}
						const auto& material = *plan.materials[plan.order[i]];
						const auto* why = !occluders[i] ? (material.alpha_test ? "alpha tested" : "not opaque") : "casts no shadow (flag 1 clear)";
						left_out[utils::string::va("%s: %s", why, material.name.data())] += world->dpvs.surfaces[i].tris.triCount;
					}
					for (const auto& [key, triangles] : left_out)
					{
						ZONETOOL_INFO("lightmap: sun blockers leave out world %s (%u triangles)", key.data(), triangles);
					}
				}
				const world_lightmap::sun_blockers sun_blockers(asset, world, zone, sun_occluders);
				{
					std::unordered_map<unsigned int, std::vector<unsigned int>> pieces;
					for (auto k = 0u; k < props.surfaces.size(); k++)
					{
						pieces.emplace(plan.remap[plan.prop_begin + k], props.surfaces[k].pieces);
					}
					world_lightmap::bake(asset, world, zone, sun_blockers, pieces, allocator);
				}
				reflection_probes::convert(asset, world, allocator);
				{
					std::vector<char> sun_only(world->surfaceCount, 0);
					for (auto i = 0u; i < world->surfaceCount; i++)
					{
						sun_only[i] = plan.order[i] >= plan.prop_begin && plan.order[i] != plan.sky;
					}
					world_lights::set_sun_only_casters(std::move(sun_only));
				}
				world_lights::build(world, allocator);
				world_lightgrid::build(asset, world, zone, occluders, sun_blockers, allocator);
				generate_umbra_tome(world, zone, plan, allocator);

				if (world->modelCount > 0)
				{
					const auto& b = world->models[0].bounds;
					float mid[3], half[3];
					for (auto k = 0; k < 3; k++)
					{
						mid[k] = b.midPoint[k];
						half[k] = std::max(b.halfSize[k], 1.0f) + 1024.0f;
					}
					world->heightfieldCount = 1;
					world->heightfields = allocator.allocate_array<zonetool::iw7::GfxHeightfield>(1);
					auto& field = world->heightfields[0];
					std::memcpy(field.bounds.midPoint, mid, sizeof(mid));
					std::memcpy(field.bounds.halfSize, half, sizeof(half));
					std::memset(field.lookupMatrix, 0, sizeof(field.lookupMatrix));
					field.lookupMatrix[0][0] = 0.5f / half[0];
					field.lookupMatrix[1][1] = -0.5f / half[1];
					field.lookupMatrix[2][2] = 0.5f / half[2];
					field.lookupMatrix[3][0] = 0.5f - mid[0] * 0.5f / half[0];
					field.lookupMatrix[3][1] = 0.5f + mid[1] * 0.5f / half[1];
					field.lookupMatrix[3][2] = 0.5f - mid[2] * 0.5f / half[2];
					field.lookupMatrix[3][3] = 1.0f;

					const auto name = map::map_name(asset->name) + "_heightmap0";
					static std::uint8_t pixels[4] = { 0, 0, 0, 0 };
					zonetool::iw7::GfxImage image{};
					image.imageFormat = DXGI_FORMAT_R16_UNORM;
					image.flags = 3;
					image.mapType = zonetool::iw7::MAPTYPE_2D;
					image.semantic = zonetool::iw7::TS_FUNCTION;
					image.category = zonetool::iw7::IMG_CATEGORY_AUTO_GENERATED;
					image.dataLen1 = sizeof(pixels);
					image.dataLen2 = sizeof(pixels);
					image.width = 1;
					image.height = 1;
					image.depth = 1;
					image.numElements = 1;
					image.levelCount = 1;
					image.pixelData = pixels;
					image.name = name.data();
					zonetool::iw7::gfx_image::dump(&image);
					field.image = allocator.allocate<zonetool::iw7::GfxImage>();
					field.image->name = allocator.duplicate_string(name);
				}

				ZONETOOL_INFO("gfxworld \"%s\": %u surfaces (%u static: opaque [%u, %u) decal [%u, %u) trans [%u, %u) "
					"emissive [%u, %u)), %u vertices, %u indices", world->name, world->surfaceCount,
					world->dpvs.staticSurfaceCount, plan.range_begin[0], plan.range_end[0], plan.range_begin[1],
					plan.range_end[1], plan.range_begin[2], plan.range_end[2], plan.range_begin[3], plan.range_end[3],
					zone->vertexCount, world->draw.indexCount);

				return world;
			}

			void set_umbra_smallest_hole(const float units)
			{
				umbra_smallest_hole = units;
			}

			void set_play_areas(std::vector<play_area> areas)
			{
				umbra_play_areas = std::move(areas);
			}

			void split_large_surfaces(GfxWorld* asset, utils::memory::allocator& allocator)
			{
				const auto surface_count = static_cast<unsigned int>(asset->surfaceCount);
				const auto static_count = asset->dpvs.staticSurfaceCount;
				std::vector<GfxSurface> surfaces;
				std::vector<unsigned int> first(surface_count + 1);
				auto split = 0u;
				for (auto s = 0u; s < surface_count; s++)
				{
					first[s] = static_cast<unsigned int>(surfaces.size());
					const auto& source = asset->dpvs.surfaces[s];
					auto done = 0u;
					do
					{
						auto& part = surfaces.emplace_back(source);
						part.tris.baseIndex = source.tris.baseIndex + static_cast<int>(done * 3);
						part.tris.triCount = static_cast<unsigned short>(std::min(source.tris.triCount - done, max_surface_triangles));
						done += part.tris.triCount;
					} while (done < source.tris.triCount);
					split += surfaces.size() - first[s] > 1;
				}
				first[surface_count] = static_cast<unsigned int>(surfaces.size());
				if (!split)
				{
					return;
				}

				std::vector<unsigned int> first_slot(static_count + 1);
				std::vector<ushort> sorted;
				for (auto k = 0u; k < static_count; k++)
				{
					first_slot[k] = static_cast<unsigned int>(sorted.size());
					const auto s = asset->dpvs.sortedSurfIndex[k];
					for (auto part = first[s]; part < first[s + 1]; part++)
					{
						sorted.push_back(static_cast<ushort>(part));
					}
				}
				first_slot[static_count] = static_cast<unsigned int>(sorted.size());
				if (surfaces.size() > 0xFFFF)
				{
					ZONETOOL_FATAL("gfxworld: %zu surfaces after the large ones are split", surfaces.size());
				}

				for (auto c = 0; c < asset->dpvsPlanes.cellCount; c++)
				{
					auto& cell = asset->cells[c];
					for (auto t = 0; cell.aabbTree && t < cell.aabbTreeCount; t++)
					{
						auto& tree = cell.aabbTree[t];
						if (tree.surfaceCount)
						{
							const auto end = first_slot[tree.startSurfIndex + tree.surfaceCount];
							tree.startSurfIndex = static_cast<ushort>(first_slot[tree.startSurfIndex]);
							tree.surfaceCount = static_cast<ushort>(end - tree.startSurfIndex);
						}
					}
				}
				for (auto m = 0; m < asset->modelCount; m++)
				{
					auto& model = asset->models[m];
					if (model.surfaceCount && model.startSurfIndex != 0xFFFFFFFF)
					{
						const auto end = first[model.startSurfIndex + model.surfaceCount];
						model.startSurfIndex = first[model.startSurfIndex];
						model.surfaceCount = end - model.startSurfIndex;
					}
				}

				asset->dpvs.surfaces = allocator.allocate_array<GfxSurface>(surfaces.size());
				std::ranges::copy(surfaces, asset->dpvs.surfaces);
				asset->dpvs.sortedSurfIndex = allocator.allocate_array<ushort>(sorted.size());
				std::ranges::copy(sorted, asset->dpvs.sortedSurfIndex);
				asset->dpvs.staticSurfaceCount = first[static_count];
				asset->surfaceCount = static_cast<int>(surfaces.size());
				ZONETOOL_INFO("gfxworld: %u surfaces with more than %u triangles split, %zu surfaces in all", split, max_surface_triangles, surfaces.size());
			}

			void dump(GfxWorld* asset)
			{
				auto* world = convert(asset, persistent_allocator);
				zonetool::iw7::gfx_world::dump(world);
				zonetool::iw7::gfx_world_tr::dump(world->draw.transientZones[0]);
			}
		}
	}
}
