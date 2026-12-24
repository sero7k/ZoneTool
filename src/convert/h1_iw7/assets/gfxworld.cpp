#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "comworld.hpp"
#include "material.hpp"
#include "particle_system.hpp"

#include <iw7/assets/gfxworld.hpp>
#include <iw7/assets/gfximage.hpp>
#include <iw7/common/level_builder.hpp>

#include <formats/lightgrid/probes.hpp>
#include <formats/lightgrid/sh.hpp>
#include <formats/lightgrid/tree.hpp>
#include <utils/umbra/tome.hpp>
#include <parallel.hpp>

#pragma warning( push )
#pragma warning( disable : 4459 )
#include <DirectXTex.h>
#pragma warning( pop )

#include <nmmintrin.h>

#include <deque>
#include <map>
#include <numeric>

namespace
{
	uint32_t crc32c_hw(const void* data, size_t len)
	{
		const uint8_t* p = (const uint8_t*)data;
		uint32_t crc = 0xFFFFFFFF;

		while (len--)
			crc = _mm_crc32_u8(crc, *p++);

		return ~crc;
	}

	static inline uint32_t crc32Hash(const char* ptr, uint32_t length)
	{
		return crc32c_hw(ptr, length);
	}

	static inline uint32_t crc32Hash(const uint32_t* ptr, uint32_t length)
	{
		return crc32c_hw(ptr, length);
	}

	static inline uint32_t computeCRC32(zonetool::h1::Umbra::ImpTome* tome)
	{
		return crc32Hash(&tome->m_size, tome->m_size - 8);
	}
}

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace
		{
			bool uses_lightmap(const Material* material)
			{
				return source_techset_name(material).find("_nolm_") == std::string_view::npos;
			}

			std::string clean_name(const std::string& name)
			{
				auto new_name = name;

				for (auto i = 0u; i < name.size(); i++)
				{
					switch (new_name[i])
					{
					case '*':
						new_name[i] = '_';
						break;
					}
				}

				return new_name;
			}
		}

		namespace
		{
			void expand_bounds(float* lows, float* highs, const Bounds& bounds)
			{
				for (auto k = 0; k < 3; k++)
				{
					lows[k] = std::min(lows[k], bounds.midPoint[k] - bounds.halfSize[k]);
					highs[k] = std::max(highs[k], bounds.midPoint[k] + bounds.halfSize[k]);
				}
			}

			void convert_reflection_probes(GfxWorld* asset, zonetool::iw7::GfxWorld* new_asset, utils::memory::allocator& allocator,
				zonetool::iw7::GfxImage* probe_array_image, const std::vector<float>& probe_irrad_scales)
			{
				constexpr auto fallback_half_extent = 262144.0f;
				constexpr auto fallback_feather = 8.0f;
				constexpr auto volume_margin = 16.0f;
				constexpr auto volume_feather = 32.0f;
				constexpr auto orphan_minimum_half_size = 64.0f;
				constexpr auto orphan_maximum_half_size = 2048.0f;

				const unsigned int first_probe = asset->draw.reflectionProbeCount > 1 ? 1u : 0u;
				const unsigned int probe_count = asset->draw.reflectionProbeCount > first_probe
					? (asset->draw.reflectionProbeCount - first_probe)
					: 1u;
				const unsigned int instance_count = probe_count + 1u;

				auto& data = new_asset->draw.reflectionProbeData;
				data.reflectionProbeCount = probe_count;
				data.sharedReflectionProbeCount = 0;
				data.reflectionProbes = allocator.allocate_array<zonetool::iw7::GfxReflectionProbe>(probe_count);
				data.reflectionProbeArrayImage = probe_array_image;
				data.probeRelightingCount = 0;
				data.probeRelightingData = nullptr;
				data.reflectionProbeGBufferImageCount = 0;
				data.reflectionProbeGBufferImages = nullptr;
				data.reflectionProbeGBufferTextures = nullptr;
				data.reflectionProbeLightgridSampleData = allocator.allocate_array<zonetool::iw7::GfxReflectionProbeSampleData>(probe_count);
				for (unsigned int i = 0; i < probe_count; i++)
				{
					const float irrad = (i < probe_irrad_scales.size() && probe_irrad_scales[i] > 1e-4f)
						? probe_irrad_scales[i]
						: 1.0f;
					const float sh0 = irrad / 0.282095f;
					const std::uint32_t dwords[2] = {
						static_cast<std::uint32_t>(half_float::float_to_half(sh0)),
						0u,
					};
					std::memcpy(data.reflectionProbeLightgridSampleData[i].unk, dwords, sizeof(dwords));
				}
				data.reflectionProbeLightgridSampleDataBuffer = nullptr;
				data.reflectionProbeLightgridSampleDataBufferView = nullptr;
				data.reflectionProbeLightgridSampleDataBufferRWView = nullptr;

				struct probe_region
				{
					unsigned int references = 0;
					float lows[3]{FLT_MAX, FLT_MAX, FLT_MAX};
					float highs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
				};

				std::vector<probe_region> regions(asset->draw.reflectionProbeCount);
				const auto add_bounds = [&](const unsigned int probe, const Bounds& bounds)
				{
					if (probe < regions.size())
					{
						regions[probe].references++;
						expand_bounds(regions[probe].lows, regions[probe].highs, bounds);
					}
				};

				for (unsigned int i = 0; i < asset->surfaceCount; i++)
				{
					add_bounds(asset->dpvs.surfaces[i].laf.fields.reflectionProbeIndex, asset->dpvs.surfacesBounds[i].bounds);
				}

				for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
				{
					add_bounds(asset->dpvs.smodelDrawInsts[i].reflectionProbeIndex, asset->dpvs.smodelInsts[i].bounds);
				}

				const auto nearest_distance = [&](const unsigned int index)
				{
					auto best = FLT_MAX;
					const auto* a = asset->draw.reflectionProbeOrigins[index].origin;
					for (auto j = first_probe; j < asset->draw.reflectionProbeCount; j++)
					{
						if (j == index)
						{
							continue;
						}

						const auto* b = asset->draw.reflectionProbeOrigins[j].origin;
						const float delta[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
						best = std::min(best, std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]));
					}

					return best;
				};

				data.reflectionProbeInstanceCount = instance_count;
				const auto instances = allocator.allocate_array<zonetool::iw7::GfxReflectionProbeInstance>(instance_count);
				data.reflectionProbeInstances = instances;
				const auto instance_indices = allocator.allocate_array<unsigned int>(instance_count + 1);

				for (unsigned int i = 0; i < probe_count; i++)
				{
					const auto source_index = std::min(first_probe + i, asset->draw.reflectionProbeCount - 1);
					const auto& origin = asset->draw.reflectionProbeOrigins[source_index];
					auto& probe = data.reflectionProbes[i];
					auto& instance = instances[i];

					probe.livePath = nullptr;
					std::memcpy(probe.origin, origin.origin, sizeof(probe.origin));
					std::memset(probe.angles, 0, sizeof(probe.angles));
					probe.probeRelightingIndex = static_cast<unsigned int>(-1);

					if (i == 0)
					{
						probe.probeInstanceCount = 2;
						probe.probeInstances = &instance_indices[0];
						probe.probeInstances[0] = 0;
						probe.probeInstances[1] = probe_count;
					}
					else
					{
						probe.probeInstanceCount = 1;
						probe.probeInstances = &instance_indices[i + 1];
						probe.probeInstances[0] = i;
					}

					std::memcpy(instance.probePosition, origin.origin, sizeof(instance.probePosition));
					instance.probeImageIndex = static_cast<unsigned short>(i);
					instance.probeRotation[3] = 1.0f;
					instance.volumeObb.xAxis[0] = 1.0f;
					instance.volumeObb.yAxis[1] = 1.0f;
					instance.volumeObb.zAxis[2] = 1.0f;

					float half[3];
					const auto& region = regions[source_index];
					if (region.references)
					{
						for (auto k = 0; k < 3; k++)
						{
							instance.volumeObb.center[k] = (region.lows[k] + region.highs[k]) * 0.5f;
							half[k] = (region.highs[k] - region.lows[k]) * 0.5f + volume_margin;
						}
					}
					else
					{
						auto extent = nearest_distance(source_index) * 0.5f;
						if (!(extent > 0.0f) || extent > orphan_maximum_half_size)
						{
							extent = orphan_maximum_half_size;
						}
						extent = std::max(extent, orphan_minimum_half_size);
						for (auto k = 0; k < 3; k++)
						{
							instance.volumeObb.center[k] = origin.origin[k];
							half[k] = extent;
						}
					}

					std::memcpy(instance.volumeObb.halfSize, half, sizeof(half));
					instance.priority = -(half[0] + half[1] + half[2]);
					for (auto k = 0; k < 3; k++)
					{
						instance.feather[k] = std::min(volume_feather, half[k] * 0.25f);
					}
				}

				auto& fallback = instances[probe_count];
				const auto* fallback_origin = data.reflectionProbes[0].origin;
				std::memcpy(fallback.probePosition, fallback_origin, sizeof(fallback.probePosition));
				std::memcpy(fallback.volumeObb.center, fallback_origin, sizeof(fallback.volumeObb.center));
				fallback.probeImageIndex = 0;
				fallback.probeRotation[3] = 1.0f;
				fallback.volumeObb.xAxis[0] = 1.0f;
				fallback.volumeObb.yAxis[1] = 1.0f;
				fallback.volumeObb.zAxis[2] = 1.0f;
				for (auto k = 0; k < 3; k++)
				{
					fallback.volumeObb.halfSize[k] = fallback_half_extent;
					fallback.feather[k] = fallback_feather;
				}
				fallback.priority = -FLT_MAX;
			}

			std::uint64_t lg_key(const int x, const int y, const int z)
			{
				return (static_cast<std::uint64_t>(x) << 32) | (static_cast<std::uint64_t>(y) << 16) | static_cast<std::uint64_t>(z);
			}

			void lg_pos(const std::uint64_t key, int* position)
			{
				position[0] = static_cast<int>((key >> 32) & 0xFFFF);
				position[1] = static_cast<int>((key >> 16) & 0xFFFF);
				position[2] = static_cast<int>(key & 0xFFFF);
			}

			std::uint64_t sight_bucket_key(const int x, const int y, const int z)
			{
				return (static_cast<std::uint64_t>(x + 0x8000) << 32) | (static_cast<std::uint64_t>(y + 0x8000) << 16) | static_cast<std::uint64_t>(z + 0x8000);
			}

			void sight_bucket_range(const world_sight& sight, const float* mins, const float* maxs, int* low, int* high)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto bounds_low = sight.bounds_min[axis] - 128.0f;
					const auto bounds_high = sight.bounds_max[axis] + 128.0f;
					low[axis] = static_cast<int>(std::floor(std::clamp(mins[axis], bounds_low, bounds_high) / 128.0f));
					high[axis] = static_cast<int>(std::floor(std::clamp(maxs[axis], bounds_low, bounds_high) / 128.0f));
				}
			}

			void add_to_buckets(const world_sight& sight, std::unordered_map<std::uint64_t, std::vector<unsigned int>>& buckets,
				const float* mins, const float* maxs, const unsigned int index)
			{
				int low[3], high[3];
				sight_bucket_range(sight, mins, maxs, low, high);
				for (auto z = low[2]; z <= high[2]; z++)
				{
					for (auto y = low[1]; y <= high[1]; y++)
					{
						for (auto x = low[0]; x <= high[0]; x++)
						{
							buckets[sight_bucket_key(x, y, z)].push_back(index);
						}
					}
				}
			}

			std::vector<unsigned int> bucket_candidates(const world_sight& sight, const std::unordered_map<std::uint64_t, std::vector<unsigned int>>& buckets,
				const float* start, const float* end)
			{
				float mins[3], maxs[3];
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = std::min(start[axis], end[axis]);
					maxs[axis] = std::max(start[axis], end[axis]);
				}

				int low[3], high[3];
				sight_bucket_range(sight, mins, maxs, low, high);

				std::vector<unsigned int> candidates;
				for (auto z = low[2]; z <= high[2]; z++)
				{
					for (auto y = low[1]; y <= high[1]; y++)
					{
						for (auto x = low[0]; x <= high[0]; x++)
						{
							const auto bucket = buckets.find(sight_bucket_key(x, y, z));
							if (bucket != buckets.end())
							{
								candidates.insert(candidates.end(), bucket->second.begin(), bucket->second.end());
							}
						}
					}
				}

				std::sort(candidates.begin(), candidates.end());
				candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
				return candidates;
			}

			void mark_leaf_brushes(const ClipInfo& info, const int root, std::vector<bool>& visited, std::vector<bool>& marked)
			{
				const auto& tree = info.bCollisionTree;
				std::vector<int> stack{root};
				while (!stack.empty())
				{
					const auto index = stack.back();
					stack.pop_back();
					if (index < 0 || static_cast<unsigned int>(index) >= tree.leafbrushNodesCount || visited[index])
					{
						continue;
					}
					visited[index] = true;

					const auto& node = tree.leafbrushNodes[index];
					if (node.leafBrushCount > 0)
					{
						for (auto i = 0; node.data.leaf.brushes && i < node.leafBrushCount; i++)
						{
							if (node.data.leaf.brushes[i] < marked.size())
							{
								marked[node.data.leaf.brushes[i]] = true;
							}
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

			void mark_tree_partitions(const ClipInfo& info, const unsigned int root, std::vector<bool>& visited, std::vector<bool>& marked)
			{
				const auto& tree = info.pCollisionTree;
				std::vector<int> stack{static_cast<int>(root)};
				while (!stack.empty())
				{
					const auto index = stack.back();
					stack.pop_back();
					if (index < 0 || index >= tree.aabbTreeCount || visited[index])
					{
						continue;
					}
					visited[index] = true;

					const auto& node = tree.aabbTrees[index];
					if (!node.childCount)
					{
						if (node.u.partitionIndex >= 0 && node.u.partitionIndex < info.pCollisionData.partitionCount)
						{
							marked[node.u.partitionIndex] = true;
						}
						continue;
					}

					for (auto child = 0; child < node.childCount; child++)
					{
						stack.push_back(node.u.firstChildIndex + child);
					}
				}
			}

			world_sight build_world_sight(const clipMap_t* clip, const float* bounds_min, const float* bounds_max)
			{
				world_sight sight;
				std::memcpy(sight.bounds_min, bounds_min, sizeof(sight.bounds_min));
				std::memcpy(sight.bounds_max, bounds_max, sizeof(sight.bounds_max));
				if (!clip || !clip->leafs)
				{
					return sight;
				}

				const auto& info = clip->info;
				const auto blocking = CONTENTS_SOLID | CONTENTS_CLIPSHOT; // sub_6D7E40

				std::vector<bool> world_brushes(info.bCollisionData.numBrushes, false);
				std::vector<bool> world_partitions(static_cast<std::size_t>(std::max(info.pCollisionData.partitionCount, 0)), false);
				std::vector<bool> visited_nodes(info.bCollisionTree.leafbrushNodesCount, false);
				std::vector<bool> visited_trees(static_cast<std::size_t>(std::max(info.pCollisionTree.aabbTreeCount, 0)), false);
				for (auto i = 0u; i < clip->numLeafs; i++)
				{
					const auto& leaf = clip->leafs[i];
					if ((leaf.brushContents & blocking) && info.bCollisionTree.leafbrushNodes)
					{
						mark_leaf_brushes(info, leaf.leafBrushNode, visited_nodes, world_brushes);
					}

					for (auto k = 0u; (leaf.terrainContents & blocking) && info.pCollisionTree.aabbTrees && k < leaf.collAabbCount; k++)
					{
						const auto root = leaf.firstCollAabbIndex + k;
						if (root >= static_cast<unsigned int>(info.pCollisionTree.aabbTreeCount))
						{
							continue;
						}

						const auto material = info.pCollisionTree.aabbTrees[root].materialIndex;
						if (material < info.numMaterials && (info.materials[material].contents & blocking))
						{
							mark_tree_partitions(info, root, visited_trees, world_partitions);
						}
					}
				}

				const auto& brushes = info.bCollisionData;
				for (auto b = 0u; brushes.brushes && brushes.brushBounds && brushes.brushContents && b < brushes.numBrushes; b++)
				{
					if (!world_brushes[b] || !(brushes.brushContents[b] & blocking))
					{
						continue;
					}

					const auto& bounds = brushes.brushBounds[b];
					sight_brush brush{};
					for (auto axis = 0; axis < 3; axis++)
					{
						brush.mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
						brush.maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];

						std::array<float, 4> low_plane{}, high_plane{};
						low_plane[axis] = -1.0f;
						low_plane[3] = -brush.mins[axis];
						high_plane[axis] = 1.0f;
						high_plane[3] = brush.maxs[axis];
						brush.planes.push_back(low_plane);
						brush.planes.push_back(high_plane);
					}

					const auto& source = brushes.brushes[b];
					for (auto i = 0; source.sides && i < source.numsides; i++)
					{
						if (source.sides[i].planeIndex < static_cast<unsigned int>(info.planeCount))
						{
							const auto& plane = info.planes[source.sides[i].planeIndex];
							brush.planes.push_back({plane.normal[0], plane.normal[1], plane.normal[2], plane.dist});
						}
					}

					add_to_buckets(sight, sight.brush_buckets, brush.mins, brush.maxs, static_cast<unsigned int>(sight.brushes.size()));
					sight.brushes.emplace_back(std::move(brush));
				}

				const auto& patches = info.pCollisionData;
				for (auto p = 0; patches.partitions && patches.triIndices && patches.verts && p < patches.partitionCount; p++)
				{
					if (!world_partitions[p])
					{
						continue;
					}

					const auto& partition = patches.partitions[p];
					const auto vert_base = 1024u * partition.firstVertSegment;
					for (auto t = partition.firstTri; t < partition.firstTri + partition.triCount && t < patches.triCount; t++)
					{
						sight_triangle triangle{};
						auto valid = true;
						for (auto corner = 0; corner < 3 && valid; corner++)
						{
							const auto index = vert_base + patches.triIndices[t * 3 + corner];
							valid = index < patches.vertCount;
							if (valid)
							{
								std::memcpy(triangle.verts[corner], patches.verts[index], sizeof(triangle.verts[corner]));
							}
						}

						if (!valid)
						{
							continue;
						}

						const auto& v = triangle.verts;
						const float edge1[3] = {v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2]};
						const float edge2[3] = {v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2]};
						triangle.normal[0] = edge2[1] * edge1[2] - edge2[2] * edge1[1]; // front side, CM_TracePointThroughTriangle
						triangle.normal[1] = edge2[2] * edge1[0] - edge2[0] * edge1[2];
						triangle.normal[2] = edge2[0] * edge1[1] - edge2[1] * edge1[0];
						if (triangle.normal[0] == 0.0f && triangle.normal[1] == 0.0f && triangle.normal[2] == 0.0f)
						{
							continue;
						}

						for (auto axis = 0; axis < 3; axis++)
						{
							triangle.mins[axis] = std::min({v[0][axis], v[1][axis], v[2][axis]});
							triangle.maxs[axis] = std::max({v[0][axis], v[1][axis], v[2][axis]});
						}

						add_to_buckets(sight, sight.triangle_buckets, triangle.mins, triangle.maxs, static_cast<unsigned int>(sight.triangles.size()));
						sight.triangles.emplace_back(triangle);
					}
				}

				ZONETOOL_INFO("clipMap \"%s\": light grid sight uses %zu brushes and %zu terrain triangles", clip->name, sight.brushes.size(), sight.triangles.size());
				return sight;
			}

			bool segment_hits_triangle(const sight_triangle& triangle, const float* start, const float* direction, float* fraction)
			{
				const auto& v = triangle.verts;
				const float edge1[3] = {v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2]};
				const float edge2[3] = {v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2]};
				const float p[3] = {direction[1] * edge2[2] - direction[2] * edge2[1], direction[2] * edge2[0] - direction[0] * edge2[2], direction[0] * edge2[1] - direction[1] * edge2[0]};
				const auto determinant = edge1[0] * p[0] + edge1[1] * p[1] + edge1[2] * p[2];
				if (std::fabs(determinant) < 1e-8f)
				{
					return false;
				}

				const auto inverse = 1.0f / determinant;
				const float offset[3] = {start[0] - v[0][0], start[1] - v[0][1], start[2] - v[0][2]};
				const auto u = (offset[0] * p[0] + offset[1] * p[1] + offset[2] * p[2]) * inverse;
				if (u < 0.0f || u > 1.0f)
				{
					return false;
				}

				const float q[3] = {offset[1] * edge1[2] - offset[2] * edge1[1], offset[2] * edge1[0] - offset[0] * edge1[2], offset[0] * edge1[1] - offset[1] * edge1[0]};
				const auto w = (direction[0] * q[0] + direction[1] * q[1] + direction[2] * q[2]) * inverse;
				if (w < 0.0f || u + w > 1.0f)
				{
					return false;
				}

				*fraction = (edge2[0] * q[0] + edge2[1] * q[1] + edge2[2] * q[2]) * inverse;
				return *fraction >= 0.0f && *fraction <= 1.0f;
			}

			bool segment_brush_fractions(const sight_brush& brush, const float* start, const float* end, float* enter, float* exit)
			{
				*enter = -FLT_MAX;
				*exit = FLT_MAX;
				for (const auto& plane : brush.planes)
				{
					const auto start_distance = plane[0] * start[0] + plane[1] * start[1] + plane[2] * start[2] - plane[3];
					const auto end_distance = plane[0] * end[0] + plane[1] * end[1] + plane[2] * end[2] - plane[3];
					if (start_distance > 0.0f && end_distance > 0.0f)
					{
						return false;
					}

					if (start_distance <= 0.0f && end_distance <= 0.0f)
					{
						continue;
					}

					const auto fraction = start_distance / (start_distance - end_distance);
					if (start_distance > 0.0f)
					{
						*enter = std::max(*enter, fraction);
					}
					else
					{
						*exit = std::min(*exit, fraction);
					}
				}
				return *enter <= *exit;
			}

			bool sight_blocked(const world_sight& sight, const float* start, const float* end)
			{
				const float delta[3] = {end[0] - start[0], end[1] - start[1], end[2] - start[2]};
				for (const auto index : bucket_candidates(sight, sight.brush_buckets, start, end))
				{
					auto enter = 0.0f, exit = 0.0f;
					if (segment_brush_fractions(sight.brushes[index], start, end, &enter, &exit))
					{
						return true;
					}
				}

				for (const auto index : bucket_candidates(sight, sight.triangle_buckets, start, end))
				{
					const auto& triangle = sight.triangles[index];
					auto fraction = 0.0f;
					if (triangle.normal[0] * delta[0] + triangle.normal[1] * delta[1] + triangle.normal[2] * delta[2] < 0.0f
						&& segment_hits_triangle(triangle, start, delta, &fraction))
					{
						return true;
					}
				}
				return false;
			}

			bool nearest_hit_is_back_side(const world_sight& sight, const float* position, int* hit_axis, float* hit_sign, float* hit_distance)
			{
				*hit_distance = FLT_MAX;
				auto back_side = false;
				for (auto axis = 0; axis < 3; axis++)
				{
					for (const auto sign : {1.0f, -1.0f})
					{
						float delta[3]{};
						delta[axis] = sign * 64.0f;
						const float end[3] = {position[0] + delta[0], position[1] + delta[1], position[2] + delta[2]};

						for (const auto index : bucket_candidates(sight, sight.triangle_buckets, position, end))
						{
							const auto& triangle = sight.triangles[index];
							auto fraction = 0.0f;
							if (segment_hits_triangle(triangle, position, delta, &fraction) && fraction * 64.0f > 0.01f && fraction * 64.0f < *hit_distance)
							{
								*hit_distance = fraction * 64.0f;
								*hit_axis = axis;
								*hit_sign = sign;
								back_side = triangle.normal[axis] * sign > 0.0f;
							}
						}

						for (const auto index : bucket_candidates(sight, sight.brush_buckets, position, end))
						{
							auto enter = 0.0f, exit = 0.0f;
							if (!segment_brush_fractions(sight.brushes[index], position, end, &enter, &exit))
							{
								continue;
							}

							const auto inside = enter <= 0.0f;
							const auto distance = (inside ? std::min(exit, 1.0f) : enter) * 64.0f;
							if (distance > 0.01f && distance < *hit_distance)
							{
								*hit_distance = distance;
								*hit_axis = axis;
								*hit_sign = sign;
								back_side = inside;
							}
						}
					}
				}
				return back_side;
			}

			bool move_out_of_geometry(const world_sight& sight, const float* position, float* out)
			{
				std::memcpy(out, position, sizeof(float) * 3);
				for (auto step = 0; step < 4; step++)
				{
					auto axis = 0;
					auto sign = 0.0f;
					auto distance = 0.0f;
					if (!nearest_hit_is_back_side(sight, out, &axis, &sign, &distance))
					{
						return step > 0;
					}
					out[axis] += sign * (distance + 1.0f);
				}

				std::memcpy(out, position, sizeof(float) * 3);
				return false;
			}

			void convert_probe_volume_h1(GfxWorld* asset, zonetool::iw7::GfxWorld* new_asset, utils::memory::allocator& allocator)
			{
				constexpr float sh_scale = 1.0f;
				constexpr unsigned int smodel_probe_samples = 2;

				float fallback_sh[28]{};
				{
					auto avg_channel = [](const float bins[56][3])
					{
						double sum = 0.0;
						for (unsigned int j = 0; j < 56; j++)
						{
							sum += bins[j][0] + bins[j][1] + bins[j][2];
						}
						return static_cast<float>(sum / (56.0 * 3.0));
					};

					const float default_avg = avg_channel(new_asset->lightGrid.defaultLightGridColors.rgb);
					const float sky_avg = avg_channel(new_asset->lightGrid.skyLightGridColors.rgb);
					ZONETOOL_INFO("GfxWorld \"%s\": lightGrid default avg=%.4f, sky avg=%.4f", asset->name, default_avg, sky_avg);

					if (default_avg > 1e-6f)
					{
						lightgrid_probes::project_sh(new_asset->lightGrid.defaultLightGridColors.rgb, lightgrid_sh::grid_basis_dirs, 56, 1.0f, fallback_sh);
					}
					else if (sky_avg > 1e-6f)
					{
						lightgrid_probes::project_sh(new_asset->lightGrid.skyLightGridColors.rgb, lightgrid_sh::grid_basis_dirs, 56, 1.0f, fallback_sh);
					}
					else
					{
						const float flat_ambient[3] = {0.35f, 0.35f, 0.35f};
						lightgrid_probes::constant_sh(flat_ambient, 1.0f, fallback_sh);
					}
					fallback_sh[27] = 1.0f;
				}

				using probe_sh = std::array<float, 28>;
				std::unordered_map<std::uint64_t, probe_sh> grid_samples;
				std::unordered_set<std::uint64_t> traced_cells;

				const auto& src_grid = asset->lightGrid;
				const auto& src_tree = src_grid.tree[0];

				const lightgrid_sh::encoder_config cfg{
					static_cast<std::int8_t>(src_grid.rangeExponent8BitsEncoding),
					static_cast<std::int8_t>(src_grid.rangeExponent12BitsEncoding),
					static_cast<std::int8_t>(src_grid.rangeExponent16BitsEncoding),
				};

				std::vector<probe_sh> palette_cache(src_grid.paletteEntryCount, probe_sh{});
				std::vector<char> palette_cached(src_grid.paletteEntryCount, 0);
				const auto palette_entry = [&](const unsigned int color_index) -> const probe_sh*
				{
					if (!src_grid.paletteBitstream || !src_grid.paletteEntryAddress
						|| color_index >= src_grid.paletteEntryCount || color_index == src_grid.missingGridColorIndex)
					{
						return nullptr;
					}
					if (!palette_cached[color_index])
					{
						const int addr = src_grid.paletteEntryAddress[color_index];
						if (addr >= 0 && static_cast<unsigned int>(addr) < src_grid.paletteBitstreamSize)
						{
							float bins[56][3]{};
							lightgrid_sh::sh_coeffs sh{};
							lightgrid_sh::decode_entry(cfg, src_grid.paletteBitstream + addr, sh);
							lightgrid_sh::sh_to_hdr_colors(sh, bins);
							lightgrid_probes::project_sh(bins, lightgrid_sh::grid_basis_dirs, 56, sh_scale, palette_cache[color_index].data());
						}
						palette_cached[color_index] = 1;
					}
					return &palette_cache[color_index];
				};

				if (src_tree.nodeCount > 0 && src_tree.p_nodeTable && src_tree.p_leafTable
					&& src_grid.paletteBitstream && src_grid.paletteEntryAddress && src_grid.paletteEntryCount > 0)
				{
					lightgrid_tree::tree_view view{};
					view.max_depth = src_tree.maxDepth;
					view.node_count = src_tree.nodeCount;
					view.coord_min_grid_space = src_tree.coordMinGridSpace;
					view.coord_max_grid_space = src_tree.coordMaxGridSpace;
					view.default_color_index_bit_count = src_tree.defaultColorIndexBitCount;
					view.default_light_index_bit_count = src_tree.defaultLightIndexBitCount;
					view.node_table = src_tree.p_nodeTable;
					view.leaf_table_size = src_tree.leafTableSize;
					view.leaf_table = src_tree.p_leafTable;
					view.size_bits = lightgrid_tree::leaf_size_bits::h1;

					const int min_x = std::max(0, src_tree.coordMinGridSpace[0]);
					const int max_x = std::min(0xFFFF, src_tree.coordMaxGridSpace[0]);
					const int min_y = std::max(0, src_tree.coordMinGridSpace[1]);
					const int max_y = std::min(0xFFFF, src_tree.coordMaxGridSpace[1]);
					const int min_z = std::max(0, src_tree.coordMinGridSpace[2]);
					const int max_z = std::min(0xFFFF, src_tree.coordMaxGridSpace[2]);

					unsigned int buried_skipped = 0;
					for (int z = min_z; z <= max_z; z++)
					{
						for (int y = min_y; y <= max_y; y++)
						{
							for (int x = min_x; x <= max_x; x++)
							{
								const unsigned short pos[3] = {
									static_cast<unsigned short>(x),
									static_cast<unsigned short>(y),
									static_cast<unsigned short>(z)
								};
								lightgrid_tree::raw_result res{};
								if (!lightgrid_tree::lookup(view, pos, res))
								{
									continue;
								}
								const auto* entry = palette_entry(res.color_index);
								if (!entry)
								{
									continue;
								}

								const float mean_lum = 0.282095f * (0.2126f * (*entry)[0] + 0.7152f * (*entry)[9] + 0.0722f * (*entry)[18]);
								if (!(mean_lum > 1e-4f))
								{
									buried_skipped++;
									continue;
								}

								auto cell = *entry;
								cell[27] = (res.light_index >= 1 && res.light_index <= asset->lastSunPrimaryLightIndex) ? 1.0f : 0.0f;
								grid_samples[lg_key(x, y, z)] = cell;
								if (res.trace_lo || res.trace_hi)
								{
									traced_cells.insert(lg_key(x, y, z));
								}
							}
						}
					}
					if (buried_skipped)
					{
						ZONETOOL_INFO("GfxWorld \"%s\": skipped %u buried/black H1 lightGrid cells", asset->name, buried_skipped);
					}
				}

				ZONETOOL_INFO("GfxWorld \"%s\": %zu H1 lightGrid cells decoded for probe volume", asset->name, grid_samples.size());

				float world_min[3], world_max[3];
				for (auto axis = 0; axis < 3; axis++)
				{
					world_min[axis] = asset->bounds.midPoint[axis] - asset->bounds.halfSize[axis];
					world_max[axis] = asset->bounds.midPoint[axis] + asset->bounds.halfSize[axis];
				}
				const auto sight = build_world_sight(db_find_x_asset_header_safe(ASSET_TYPE_CLIPMAP, asset->name).clipMap, world_min, world_max);

				unsigned int moved_samples = 0;
				unsigned int blocked_samples = 0;
				const auto sample_from = [&](const float* sample_position, const bool move_out, float* out_sh)
				{
					float position[3];
					std::memcpy(position, sample_position, sizeof(position));
					const auto moved = move_out && move_out_of_geometry(sight, sample_position, position);
					moved_samples += moved ? 1 : 0;

					const auto x = static_cast<int>(std::floor(position[0] / 32.0f)) + 4096;
					const auto y = static_cast<int>(std::floor(position[1] / 32.0f)) + 4096;
					const auto z = static_cast<int>(std::floor(position[2] / 64.0f)) + 2048;

					const float fraction[3] =
					{
						position[0] / 32.0f - std::floor(position[0] / 32.0f),
						position[1] / 32.0f - std::floor(position[1] / 32.0f),
						position[2] / 64.0f - std::floor(position[2] / 64.0f),
					};

					const probe_sh* corner_cells[8]{};
					float corner_weights[8]{};
					bool corner_visible[8]{};
					auto any_visible = false;
					auto any_blocked = false;
					for (auto corner = 0; corner < 8; corner++)
					{
						const int offset[3] = {corner & 1, (corner >> 1) & 1, (corner >> 2) & 1};
						if (x + offset[0] > 0xFFFF || y + offset[1] > 0xFFFF || z + offset[2] > 0xFFFF || x < 0 || y < 0 || z < 0)
						{
							continue;
						}

						const auto key = lg_key(x + offset[0], y + offset[1], z + offset[2]);
						const auto found = grid_samples.find(key);
						if (found == grid_samples.end())
						{
							continue;
						}

						auto weight = 1.0f;
						for (auto axis = 0; axis < 3; axis++)
						{
							weight *= offset[axis] ? fraction[axis] : 1.0f - fraction[axis];
						}

						const float corner_position[3] =
						{
							static_cast<float>(x + offset[0] - 4096) * 32.0f,
							static_cast<float>(y + offset[1] - 4096) * 32.0f,
							static_cast<float>(z + offset[2] - 2048) * 64.0f,
						};
						const float direction[3] = {position[0] - corner_position[0], position[1] - corner_position[1], position[2] - corner_position[2]};
						const auto length = std::sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
						const auto nudge = length > 0.0f ? 0.01f / length : 0.0f;
						const float nudged[3] = {corner_position[0] + direction[0] * nudge, corner_position[1] + direction[1] * nudge, corner_position[2] + direction[2] * nudge};

						corner_cells[corner] = &found->second;
						corner_weights[corner] = weight;
						corner_visible[corner] = !moved || !traced_cells.contains(key) || !sight_blocked(sight, position, nudged); // R_LightgridLookup (0x6D8120)
						any_visible |= corner_visible[corner];
						any_blocked |= !corner_visible[corner];
					}

					float blended[28]{};
					auto total_weight = 0.0f;
					for (auto corner = 0; corner < 8; corner++)
					{
						if (!corner_cells[corner] || (any_visible && !corner_visible[corner]))
						{
							continue;
						}

						for (auto k = 0; k < 28; k++)
						{
							blended[k] += (*corner_cells[corner])[k] * corner_weights[corner];
						}
						total_weight += corner_weights[corner];
					}

					if (total_weight > 0.0f)
					{
						blocked_samples += any_visible && any_blocked ? 1 : 0;
						for (auto k = 0; k < 28; k++)
						{
							out_sh[k] = blended[k] / total_weight;
						}
						return;
					}

					const float* best = nullptr;
					auto best_distance = 0x7FFFFFFF;
					for (auto dz = -3; dz <= 3; dz++)
					{
						for (auto dy = -3; dy <= 3; dy++)
						{
							for (auto dx = -3; dx <= 3; dx++)
							{
								if (x + dx < 0 || y + dy < 0 || z + dz < 0 || x + dx > 0xFFFF || y + dy > 0xFFFF || z + dz > 0xFFFF)
								{
									continue;
								}

								const auto found = grid_samples.find(lg_key(x + dx, y + dy, z + dz));
								if (found == grid_samples.end())
								{
									continue;
								}

								const auto distance = dx * dx + dy * dy + 4 * dz * dz;
								if (distance < best_distance)
								{
									best_distance = distance;
									best = found->second.data();
								}
							}
						}
					}

					if (best)
					{
						std::memcpy(out_sh, best, sizeof(float) * 28);
						return;
					}

					std::memcpy(out_sh, fallback_sh, sizeof(float) * 28);
				};
				const auto sample = [&](const float* position, float* out_sh)
				{
					sample_from(position, false, out_sh);
				};
				const auto sample_probe = [&](const float* position, float* out_sh)
				{
					sample_from(position, true, out_sh);
				};

				lightgrid_probes::build_params params{};
				if (!grid_samples.empty())
				{
					int gx_min = 0x7FFFFFFF, gy_min = 0x7FFFFFFF, gz_min = 0x7FFFFFFF;
					int gx_max = -0x7FFFFFFF, gy_max = -0x7FFFFFFF, gz_max = -0x7FFFFFFF;
					for (const auto& cell : grid_samples)
					{
						int p[3];
						lg_pos(cell.first, p);
						gx_min = std::min(gx_min, p[0]); gx_max = std::max(gx_max, p[0]);
						gy_min = std::min(gy_min, p[1]); gy_max = std::max(gy_max, p[1]);
						gz_min = std::min(gz_min, p[2]); gz_max = std::max(gz_max, p[2]);
					}
					params.bounds_min[0] = static_cast<float>(gx_min - 4096) * 32.0f - 256.0f;
					params.bounds_min[1] = static_cast<float>(gy_min - 4096) * 32.0f - 256.0f;
					params.bounds_min[2] = static_cast<float>(gz_min - 2048) * 64.0f - 256.0f;
					params.bounds_max[0] = static_cast<float>(gx_max - 4096 + 1) * 32.0f + 256.0f;
					params.bounds_max[1] = static_cast<float>(gy_max - 4096 + 1) * 32.0f + 256.0f;
					params.bounds_max[2] = static_cast<float>(gz_max - 2048 + 1) * 64.0f + 256.0f;
				}
				else
				{
					for (auto i = 0; i < 3; i++)
					{
						params.bounds_min[i] = asset->bounds.midPoint[i] - asset->bounds.halfSize[i];
						params.bounds_max[i] = asset->bounds.midPoint[i] + asset->bounds.halfSize[i];
					}
				}

				std::unordered_set<std::uint64_t> coarse_samples;
				for (const auto& cell : grid_samples)
				{
					const auto key = cell.first;
					coarse_samples.insert(lg_key(static_cast<int>(key >> 32) >> 3,
						static_cast<int>((key >> 16) & 0xFFFF) >> 3, static_cast<int>(key & 0xFFFF) >> 3));
				}

				if (!grid_samples.empty())
				{
					params.cell_occupied = [&grid_samples, &coarse_samples](const float* low, const float size)
					{
						const auto low_x = static_cast<int>(std::floor(low[0] / 32.0f)) + 4096 - 1;
						const auto high_x = static_cast<int>(std::floor((low[0] + size) / 32.0f)) + 4096 + 1;
						const auto low_y = static_cast<int>(std::floor(low[1] / 32.0f)) + 4096 - 1;
						const auto high_y = static_cast<int>(std::floor((low[1] + size) / 32.0f)) + 4096 + 1;
						const auto low_z = static_cast<int>(std::floor(low[2] / 64.0f)) + 2048 - 1;
						const auto high_z = static_cast<int>(std::floor((low[2] + size) / 64.0f)) + 2048 + 1;

						auto near_samples = false;
						for (auto z = std::max(low_z, 0) >> 3; !near_samples && z <= std::min(high_z, 0xFFFF) >> 3; z++)
						{
							for (auto y = std::max(low_y, 0) >> 3; !near_samples && y <= std::min(high_y, 0xFFFF) >> 3; y++)
							{
								for (auto x = std::max(low_x, 0) >> 3; x <= std::min(high_x, 0xFFFF) >> 3; x++)
								{
									if (coarse_samples.contains(lg_key(x, y, z)))
									{
										near_samples = true;
										break;
									}
								}
							}
						}
						if (!near_samples)
						{
							return false;
						}

						for (auto z = std::max(low_z, 0); z <= std::min(high_z, 0xFFFF); z++)
						{
							for (auto y = std::max(low_y, 0); y <= std::min(high_y, 0xFFFF); y++)
							{
								for (auto x = std::max(low_x, 0); x <= std::min(high_x, 0xFFFF); x++)
								{
									if (grid_samples.contains(lg_key(x, y, z)))
									{
										return true;
									}
								}
							}
						}
						return false;
					};
				}

				const auto build_start = std::chrono::steady_clock::now();
				auto volume = lightgrid_probes::build(params, sample_probe, sh_scale);
				ZONETOOL_INFO("GfxWorld \"%s\": %u probes moved out of geometry, %u drop blocked H1 lightGrid corners",
					asset->name, moved_samples, blocked_samples);
				ZONETOOL_INFO("GfxWorld \"%s\": probe volume built in %.1fs", asset->name,
					std::chrono::duration<double>(std::chrono::steady_clock::now() - build_start).count());

				auto& probe_data = new_asset->lightGrid.probeData;
				probe_data.zoneCount = 1;
				probe_data.zones = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridZone>(1);
				auto& zone = probe_data.zones[0];

				unsigned short fallback_probe[32]{};
				lightgrid_probes::encode_probe_sh(fallback_sh, fallback_probe);

				if (!volume.valid)
				{
					ZONETOOL_WARNING("GfxWorld \"%s\": probe volume build failed, using flat ambient probe", asset->name);
					std::memcpy(zone.fallbackProbeData.coeffs, fallback_probe, sizeof(zone.fallbackProbeData.coeffs));
					probe_data.gpuVisibleProbesCount = 2;
					probe_data.gpuVisibleProbePositions = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridProbePosition>(2);
					for (unsigned int i = 0; i < 2; i++)
					{
						std::memcpy(probe_data.gpuVisibleProbePositions[i].origin, asset->bounds.midPoint, sizeof(float[3]));
					}
					probe_data.gpuVisibleProbesData = allocator.allocate_array<zonetool::iw7::GfxSHProbeData>(2 + 0x2000);
					for (unsigned int i = 0; i < 2; i++)
					{
						std::memcpy(&probe_data.gpuVisibleProbesData[i], fallback_probe, sizeof(fallback_probe));
					}
					for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
					{
						new_asset->dpvs.smodelDrawInsts[i].firstProbe = 0;
						new_asset->dpvs.smodelDrawInsts[i].unk2 = 0;
						new_asset->dpvs.smodelDrawInsts[i].probeCount = 2;
					}
					return;
				}

				ZONETOOL_INFO("GfxWorld \"%s\": probe volume of %u probes, %u tetrahedrons, %u leaves",
					asset->name, volume.probe_count, volume.tetrahedron_count, volume.leaf_count);

				volume.leaf_nodes.assign(volume.leaf_count, 2);
				volume.light_list = {16384, 1, 0};

				const auto sample_around_bounds = [&](const Bounds& bounds, float* out_sh)
				{
					const float offsets[5][3] =
					{
						{0.0f, 0.0f, 0.0f},
						{bounds.halfSize[0] + 16.0f, 0.0f, 0.0f},
						{-bounds.halfSize[0] - 16.0f, 0.0f, 0.0f},
						{0.0f, bounds.halfSize[1] + 16.0f, 0.0f},
						{0.0f, -bounds.halfSize[1] - 16.0f, 0.0f},
					};

					float total[28]{};
					for (const auto& offset : offsets)
					{
						const float point[3] =
						{
							bounds.midPoint[0] + offset[0],
							bounds.midPoint[1] + offset[1],
							bounds.midPoint[2] + offset[2],
						};
						float point_sh[28]{};
						sample(point, point_sh);
						for (auto k = 0; k < 28; k++)
						{
							total[k] += point_sh[k];
						}
					}
					for (auto k = 0; k < 28; k++)
					{
						out_sh[k] = total[k] / 5.0f;
					}
				};

				unsigned int palette_lit_count = 0;
				unsigned int lightmap_lit_count = 0;

				const auto smodel_count = asset->dpvs.smodelCount;
				const auto sample_count = smodel_count * smodel_probe_samples;
				probe_data.gpuVisibleProbesCount = sample_count;
				probe_data.gpuVisibleProbePositions = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridProbePosition>(std::max(sample_count, 1u));
				probe_data.gpuVisibleProbesData = allocator.allocate_array<zonetool::iw7::GfxSHProbeData>(sample_count + 0x2000);

				for (unsigned int i = 0; i < smodel_count; i++)
				{
					float position[3];
					std::memcpy(position, asset->dpvs.smodelInsts[i].lightingOrigin, sizeof(position));

					const auto flags = asset->dpvs.smodelDrawInsts[i].flags;
					const auto* lighting = asset->dpvs.smodelLightingInsts ? &asset->dpvs.smodelLightingInsts[i] : nullptr;
					const auto* entry = lighting && (flags & (STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING | STATIC_MODEL_FLAG_GROUND_LIGHTING))
						? palette_entry(lighting->ambientLightingInfo.colorIndex) : nullptr;

					float sh[28]{};
					if (entry)
					{
						std::memcpy(sh, entry->data(), sizeof(sh));
						sh[27] = std::clamp(lighting->ambientLightingInfo.primaryLightWeight, 0.0f, 1.0f);
						palette_lit_count++;
					}
					else if (flags & STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING)
					{
						sample_around_bounds(asset->dpvs.smodelInsts[i].bounds, sh);
						lightmap_lit_count++;
					}
					else
					{
						sample(position, sh);
					}
					unsigned short coefficients[32];
					lightgrid_probes::encode_probe_sh(sh, coefficients);

					for (unsigned int k = 0; k < smodel_probe_samples; k++)
					{
						const auto slot = i * smodel_probe_samples + k;
						std::memcpy(probe_data.gpuVisibleProbePositions[slot].origin, position, sizeof(position));
						std::memcpy(&probe_data.gpuVisibleProbesData[slot], coefficients, sizeof(coefficients));
					}

					auto& instance = new_asset->dpvs.smodelDrawInsts[i];
					instance.firstProbe = i * smodel_probe_samples;
					instance.unk2 = 0;
					instance.probeCount = static_cast<unsigned short>(smodel_probe_samples);
				}
				ZONETOOL_INFO("GfxWorld \"%s\": %u smodels lit from their H1 lightgrid palette entry, %u lightmapped smodels from the grid around their bounds",
					asset->name, palette_lit_count, lightmap_lit_count);

				static_assert(sizeof(zonetool::iw7::GfxSHProbeData) == sizeof(unsigned short) * 32);
				probe_data.probeCount = volume.probe_count;
				probe_data.probes = allocator.allocate_array<zonetool::iw7::GfxSHProbeData>(volume.probe_count);
				std::memcpy(probe_data.probes, volume.probes.data(), sizeof(unsigned short) * volume.probes.size());
				probe_data.probePositions = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridProbePosition>(volume.probe_count);
				std::memcpy(probe_data.probePositions, volume.probe_positions.data(), sizeof(float) * volume.probe_positions.size());

				probe_data.tetrahedronCount = volume.tetrahedron_count;
				probe_data.tetrahedrons = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridTetrahedron>(volume.tetrahedron_count);
				std::memcpy(probe_data.tetrahedrons, volume.tetrahedrons.data(), sizeof(unsigned int) * volume.tetrahedrons.size());
				probe_data.tetrahedronNeighbors = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridTetrahedronNeighbors>(volume.tetrahedron_count);
				std::memcpy(probe_data.tetrahedronNeighbors, volume.tetrahedron_neighbors.data(), sizeof(unsigned int) * volume.tetrahedron_neighbors.size());

				unsigned int visible_tetrahedrons = 0;
				for (unsigned int t = 0; t < volume.tetrahedron_count; t++)
				{
					for (auto k = 0; k < 4; k++)
					{
						if (volume.tetrahedrons[t * 4 + k] & 0x80000000u)
						{
							visible_tetrahedrons++;
							break;
						}
					}
				}

				probe_data.tetrahedronCountVisible = visible_tetrahedrons;
				probe_data.tetrahedronVisibility = nullptr;
				if (visible_tetrahedrons)
				{
					probe_data.tetrahedronVisibility = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridTetrahedronVisibility>(visible_tetrahedrons);
					std::memset(probe_data.tetrahedronVisibility, 0xFF, sizeof(zonetool::iw7::GfxGpuLightGridTetrahedronVisibility) * visible_tetrahedrons);
				}

				probe_data.voxelStartTetrahedronCount = static_cast<unsigned int>(volume.voxel_start_tetrahedron.size());
				probe_data.voxelStartTetrahedron = allocator.allocate_array<zonetool::iw7::GfxGpuLightGridVoxelStartTetrahedron>(probe_data.voxelStartTetrahedronCount);
				std::memcpy(probe_data.voxelStartTetrahedron, volume.voxel_start_tetrahedron.data(), sizeof(unsigned int) * volume.voxel_start_tetrahedron.size());

				zone.numProbes = volume.zone_num_probes;
				zone.firstProbe = volume.zone_first_probe;
				zone.numTetrahedrons = volume.zone_num_tetrahedrons;
				zone.firstTetrahedron = volume.zone_first_tetrahedron;
				zone.firstVoxelTetrahedronIndex = volume.zone_first_voxel_tetrahedron_index;
				zone.numVoxelTetrahedronIndices = volume.zone_num_voxel_tetrahedron_indices;
				std::memcpy(zone.fallbackProbeData.coeffs, volume.zone_fallback_coeffs, sizeof(zone.fallbackProbeData.coeffs));

				new_asset->voxelTreeCount = 1;
				new_asset->voxelTree = allocator.allocate_array<zonetool::iw7::GfxVoxelTree>(1);
				auto& tree = new_asset->voxelTree[0];
				for (auto i = 0; i < 3; i++)
				{
					tree.zoneBound.midPoint[i] = (volume.bound_min[i] + volume.bound_max[i]) * 0.5f;
					tree.zoneBound.halfSize[i] = (volume.bound_max[i] - volume.bound_min[i]) * 0.5f;
				}

				tree.voxelTopDownViewNodeCount = static_cast<int>(volume.top_down_view_nodes.size());
				tree.voxelInternalNodeCount = static_cast<int>(volume.internal_nodes.size());
				tree.voxelLeafNodeCount = static_cast<int>(volume.leaf_nodes.size());
				tree.lightListArraySize = static_cast<int>(volume.light_list.size());

				tree.voxelTreeHeader = allocator.allocate<zonetool::iw7::GfxVoxelTreeHeader>();
				std::memcpy(tree.voxelTreeHeader->rootNodeDimension, volume.root_node_dimension, sizeof(int[4]));
				std::memcpy(tree.voxelTreeHeader->nodeCoordBitShift, volume.node_coord_bit_shift, sizeof(int[4]));
				std::memcpy(&tree.voxelTreeHeader->boundMin, volume.bound_min, sizeof(float[4]));
				std::memcpy(&tree.voxelTreeHeader->boundMax, volume.bound_max, sizeof(float[4]));

				static_assert(sizeof(zonetool::iw7::GfxVoxelTopDownViewNode) == sizeof(lightgrid_probes::top_down_view_node));
				static_assert(sizeof(zonetool::iw7::GfxVoxelInternalNode) == sizeof(lightgrid_probes::voxel_tree_node));
				tree.voxelTopDownViewNodeArray = allocator.allocate_array<zonetool::iw7::GfxVoxelTopDownViewNode>(tree.voxelTopDownViewNodeCount);
				std::memcpy(tree.voxelTopDownViewNodeArray, volume.top_down_view_nodes.data(), sizeof(zonetool::iw7::GfxVoxelTopDownViewNode) * tree.voxelTopDownViewNodeCount);
				tree.voxelInternalNodeArray = allocator.allocate_array<zonetool::iw7::GfxVoxelInternalNode>(tree.voxelInternalNodeCount);
				std::memcpy(tree.voxelInternalNodeArray, volume.internal_nodes.data(), sizeof(zonetool::iw7::GfxVoxelInternalNode) * tree.voxelInternalNodeCount);
				tree.voxelLeafNodeArray = allocator.allocate_array<zonetool::iw7::GfxVoxelLeafNode>(tree.voxelLeafNodeCount);
				std::memcpy(tree.voxelLeafNodeArray, volume.leaf_nodes.data(), sizeof(unsigned short) * volume.leaf_nodes.size());
				tree.lightListArray = allocator.allocate_array<unsigned short>(tree.lightListArraySize);
				std::memcpy(tree.lightListArray, volume.light_list.data(), sizeof(unsigned short) * volume.light_list.size());
				tree.voxelInternalNodeDynamicLightList = allocator.allocate_array<unsigned int>(2 * tree.voxelInternalNodeCount);
			}

			void build_world_lights_h1(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, utils::memory::allocator& allocator)
			{
				constexpr float pi = 3.14159265358979f;
				constexpr unsigned int proxy_segments = 12;
				constexpr unsigned int spot_rings = 3;
				constexpr unsigned int omni_rings = 7;
				constexpr float wide_spot_cutoff = 1.3962634f;
				constexpr float proxy_margin = 1.20f;
				constexpr float view_frustum_near_fraction = 0.01f;
				constexpr unsigned int aabb_leaf_lights = 4;

				using vec3 = std::array<float, 3>;

				const auto dot3 = [](const float* a, const float* b) -> float
				{
					return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
				};
				const auto cross3 = [](const float* a, const float* b) -> vec3
				{
					return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
				};
				const auto normalized = [&](vec3 v) -> vec3
				{
					const auto len = std::sqrt(dot3(v.data(), v.data()));
					if (len > 0.0f)
					{
						for (auto& c : v)
						{
							c /= len;
						}
					}
					return v;
				};
				const auto pack_normal_10_10_10_2 = [](const vec3& n) -> std::uint32_t
				{
					const auto enc = [](const float c) -> std::uint32_t
					{
						return static_cast<std::uint32_t>(std::lround(std::clamp(c * 0.5f + 0.5f, 0.0f, 1.0f) * 1023.0f)) & 0x3FFu;
					};
					return enc(n[0]) | (enc(n[1]) << 10) | (enc(n[2]) << 20) | (3u << 30);
				};

				struct proxy
				{
					std::vector<vec3> vertices;
					std::vector<std::array<unsigned int, 3>> triangles;
				};

				const auto proxy_basis = [&](const vec3& axis, vec3& u, vec3& v)
				{
					const vec3 helper = std::fabs(axis[2]) > 0.9f ? vec3{ 1.0f, 0.0f, 0.0f } : vec3{ 0.0f, 0.0f, 1.0f };
					u = normalized(cross3(helper.data(), axis.data()));
					v = normalized(cross3(axis.data(), u.data()));
				};
				const auto circumscribe = [](const float polar_gap) -> float
				{
					return 1.0f / (std::cos(pi / proxy_segments) * std::cos(polar_gap * 0.5f));
				};
				const auto add_ring = [](proxy& p, const float origin[3], const vec3& axis, const vec3& u, const vec3& v,
					const float theta, const float dist)
				{
					std::vector<unsigned int> out;
					out.reserve(proxy_segments);
					for (auto s = 0u; s < proxy_segments; s++)
					{
						const auto phi = 2.0f * pi * static_cast<float>(s) / proxy_segments;
						vec3 q{};
						for (auto c = 0; c < 3; c++)
						{
							q[c] = origin[c] + (axis[c] * std::cos(theta) + (u[c] * std::cos(phi) + v[c] * std::sin(phi)) * std::sin(theta)) * dist;
						}
						out.push_back(static_cast<unsigned int>(p.vertices.size()));
						p.vertices.push_back(q);
					}
					return out;
				};
				const auto bridge = [](proxy& p, const std::vector<unsigned int>& inner, const std::vector<unsigned int>& outer)
				{
					for (auto s = 0u; s < proxy_segments; s++)
					{
						const auto n = (s + 1) % proxy_segments;
						p.triangles.push_back({ inner[s], outer[s], outer[n] });
						p.triangles.push_back({ inner[s], outer[n], inner[n] });
					}
				};
				const auto cap = [](proxy& p, const unsigned int pole, const std::vector<unsigned int>& r, const bool flip)
				{
					for (auto s = 0u; s < proxy_segments; s++)
					{
						const auto n = (s + 1) % proxy_segments;
						p.triangles.push_back(flip ? std::array<unsigned int, 3>{ pole, r[n], r[s] } : std::array<unsigned int, 3>{ pole, r[s], r[n] });
					}
				};
				const auto spot_proxy = [&](const float origin[3], const vec3& axis, const float half_angle, const float range)
				{
					proxy p;
					vec3 u{}, v{};
					proxy_basis(axis, u, v);
					const auto step = std::atan(std::tan(half_angle) / std::cos(pi / proxy_segments)) / spot_rings;
					const auto dist = range * circumscribe(step) * proxy_margin;
					const auto apex = static_cast<unsigned int>(p.vertices.size());
					p.vertices.push_back({ origin[0], origin[1], origin[2] });
					const auto tip = static_cast<unsigned int>(p.vertices.size());
					p.vertices.push_back({ origin[0] + axis[0] * dist, origin[1] + axis[1] * dist, origin[2] + axis[2] * dist });
					std::vector<std::vector<unsigned int>> rings;
					for (auto k = 1u; k <= spot_rings; k++)
					{
						rings.push_back(add_ring(p, origin, axis, u, v, step * static_cast<float>(k), dist));
					}
					cap(p, tip, rings.front(), false);
					for (auto k = 0u; k + 1 < rings.size(); k++)
					{
						bridge(p, rings[k], rings[k + 1]);
					}
					cap(p, apex, rings.back(), true);
					return p;
				};
				const auto omni_proxy = [&](const float origin[3], const float range)
				{
					proxy p;
					const vec3 axis{ 0.0f, 0.0f, 1.0f };
					vec3 u{}, v{};
					proxy_basis(axis, u, v);
					const auto step = pi / (omni_rings + 1);
					const auto dist = range * circumscribe(step) * proxy_margin;
					const auto north = static_cast<unsigned int>(p.vertices.size());
					p.vertices.push_back({ origin[0], origin[1], origin[2] + dist });
					const auto south = static_cast<unsigned int>(p.vertices.size());
					p.vertices.push_back({ origin[0], origin[1], origin[2] - dist });
					std::vector<std::vector<unsigned int>> rings;
					for (auto k = 1u; k <= omni_rings; k++)
					{
						rings.push_back(add_ring(p, origin, axis, u, v, step * static_cast<float>(k), dist));
					}
					cap(p, north, rings.front(), false);
					for (auto k = 0u; k + 1 < rings.size(); k++)
					{
						bridge(p, rings[k], rings[k + 1]);
					}
					cap(p, south, rings.back(), true);
					return p;
				};

				const auto light_count = world->primaryLightCount;
				world->frustumLights = allocator.allocate_array<zonetool::iw7::GfxFrustumLights>(light_count);
				world->lightViewFrustums = allocator.allocate_array<zonetool::iw7::GfxLightViewFrustum>(light_count);
				world->shadowGeomOptimized = allocator.allocate_array<zonetool::iw7::GfxShadowGeometry>(light_count);
				world->lightAABB = {};
				world->lightLists = {};

				std::vector<com_world::light_info> source_lights = com_world::last_primary_lights();
				if (source_lights.size() < light_count)
				{
					if (const auto* cw = db_find_x_asset_header_safe(ASSET_TYPE_COMWORLD, asset->name).comWorld; cw && cw->primaryLights)
					{
						source_lights.clear();
						source_lights.reserve(cw->primaryLightCount);
						for (auto i = 0u; i < cw->primaryLightCount; i++)
						{
							const auto& src = cw->primaryLights[i];
							com_world::light_info info{};
							info.type = static_cast<zonetool::iw7::GfxLightType>(src.type);
							std::memcpy(info.origin, src.origin, sizeof(info.origin));
							std::memcpy(info.dir, src.dir, sizeof(info.dir));
							std::memcpy(info.bulb_length, src.bulbLength, sizeof(info.bulb_length));
							info.radius = src.radius;
							info.cos_half_fov_outer = src.cosHalfFovOuter;
							const auto is_spot = info.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT;
							info.can_use_shadow_map = is_spot && src.canUseShadowMap != 0;
							info.needs_dynamic_shadows = info.can_use_shadow_map;
							source_lights.push_back(info);
						}
					}
				}

				if (source_lights.empty())
				{
					return;
				}

				struct local_light
				{
					bool local = false;
					bool spot = false;
					vec3 origin{};
					vec3 axis{};
					float radius = 0.0f;
					float tube = 0.0f;
					float half_angle = 0.0f;
					vec3 hull_min{}, hull_max{};
				};

				const auto reaches = [&](const local_light& l, const zonetool::iw7::Bounds& b) -> bool
				{
					const auto r = std::sqrt(dot3(b.halfSize, b.halfSize));
					const float delta[3] = { b.midPoint[0] - l.origin[0], b.midPoint[1] - l.origin[1], b.midPoint[2] - l.origin[2] };
					const auto dist = std::sqrt(dot3(delta, delta));
					if (dist - r > l.radius)
					{
						return false;
					}
					for (auto k = 0; k < 3; k++)
					{
						if (b.midPoint[k] + b.halfSize[k] < l.hull_min[k] || b.midPoint[k] - b.halfSize[k] > l.hull_max[k])
						{
							return false;
						}
					}
					if (l.spot && l.tube <= 0.0f && dist > 0.001f)
					{
						const auto theta = std::acos(std::clamp(dot3(delta, l.axis.data()) / dist, -1.0f, 1.0f));
						if (theta > l.half_angle + std::asin(std::min(1.0f, r / dist)))
						{
							return false;
						}
					}
					return true;
				};

				const auto build_view_frustum = [&](const com_world::light_info& src, zonetool::iw7::GfxLightViewFrustum& dest) -> bool
				{
					const auto axis = normalized({ -src.dir[0], -src.dir[1], -src.dir[2] });
					if (!(std::sqrt(dot3(axis.data(), axis.data())) > 0.5f))
					{
						return false;
					}
					const auto axial = std::fabs(axis[2]) > 0.9f;
					const vec3 helper{ axial ? 1.0f : 0.0f, 0.0f, axial ? 0.0f : 1.0f };
					const auto hd = dot3(helper.data(), axis.data());
					const auto right = normalized({ helper[0] - axis[0] * hd, helper[1] - axis[1] * hd, helper[2] - axis[2] * hd });
					const auto up = cross3(axis.data(), right.data());
					const auto cos_outer = std::max(0.017452f, src.cos_half_fov_outer);
					const auto tan_half = std::sqrt(std::max(0.0f, 1.0f - cos_outer * cos_outer)) / cos_outer;
					const auto near_dist = std::max(1.0f, src.radius * view_frustum_near_fraction);
					const auto far_dist = std::max(near_dist + 1.0f, src.radius);

					vec3 verts[8]{};
					for (auto slice = 0; slice < 2; slice++)
					{
						const auto depth = slice ? far_dist : near_dist;
						const auto extent = depth * tan_half;
						for (auto corner = 0; corner < 4; corner++)
						{
							const auto sx = (corner == 0 || corner == 3) ? -extent : extent;
							const auto sy = corner < 2 ? -extent : extent;
							for (auto k = 0; k < 3; k++)
							{
								verts[slice * 4 + corner][k] = src.origin[k] + axis[k] * depth + right[k] * sx + up[k] * sy;
							}
						}
					}
					static constexpr unsigned short quads[6][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };
					std::vector<unsigned short> indices;
					indices.reserve(36);
					for (const auto& q : quads)
					{
						indices.insert(indices.end(), { q[0], q[1], q[2], q[0], q[2], q[3] });
					}
					auto volume = 0.0f;
					for (auto t = 0u; t + 2 < indices.size(); t += 3)
					{
						const auto c = cross3(verts[indices[t + 1]].data(), verts[indices[t + 2]].data());
						volume += dot3(verts[indices[t]].data(), c.data());
					}
					if (volume < 0.0f)
					{
						for (auto t = 0u; t + 2 < indices.size(); t += 3)
						{
							std::swap(indices[t + 1], indices[t + 2]);
						}
					}
					vec3 centre{};
					for (const auto& v : verts)
					{
						for (auto k = 0; k < 3; k++)
						{
							centre[k] += v[k] * 0.125f;
						}
					}
					dest.vertexCount = 8;
					dest.vertices = allocator.allocate_array<std::remove_pointer_t<decltype(dest.vertices)>>(8);
					std::memcpy(dest.vertices, verts, sizeof(verts));
					dest.indexCount = static_cast<unsigned int>(indices.size());
					dest.indices = allocator.allocate_array<unsigned short>(indices.size());
					std::memcpy(dest.indices, indices.data(), sizeof(unsigned short) * indices.size());
					dest.planeCount = 6;
					dest.planes = allocator.allocate_array<std::remove_pointer_t<decltype(dest.planes)>>(6);
					for (auto f = 0; f < 6; f++)
					{
						const auto& a = verts[quads[f][0]];
						const auto& b = verts[quads[f][1]];
						const auto& c = verts[quads[f][2]];
						const vec3 ab{ b[0] - a[0], b[1] - a[1], b[2] - a[2] };
						const vec3 ac{ c[0] - a[0], c[1] - a[1], c[2] - a[2] };
						auto n = normalized(cross3(ab.data(), ac.data()));
						auto d = -dot3(n.data(), a.data());
						if (dot3(n.data(), centre.data()) + d < 0.0f)
						{
							for (auto& k : n)
							{
								k = -k;
							}
							d = -d;
						}
						dest.planes[f][0] = n[0];
						dest.planes[f][1] = n[1];
						dest.planes[f][2] = n[2];
						dest.planes[f][3] = d;
					}
					return true;
				};

				std::vector<local_light> lights(light_count);
				auto hulls = 0u, spots_as_spheres = 0u, frustums = 0u;
				for (auto i = world->lastSunPrimaryLightIndex + 1; i < light_count && i < source_lights.size(); i++)
				{
					const auto& src = source_lights[i];
					auto& l = lights[i];
					if ((src.type != zonetool::iw7::GFX_LIGHT_TYPE_SPOT && src.type != zonetool::iw7::GFX_LIGHT_TYPE_OMNI)
						|| !(src.radius > 0.0f) || !std::isfinite(src.radius))
					{
						continue;
					}
					l.local = true;
					l.origin = { src.origin[0], src.origin[1], src.origin[2] };
					l.axis = normalized({ -src.dir[0], -src.dir[1], -src.dir[2] });
					l.half_angle = std::acos(std::clamp(src.cos_half_fov_outer, -1.0f, 1.0f));
					l.spot = src.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT && dot3(l.axis.data(), l.axis.data()) > 0.5f;

					const auto tube = std::sqrt(src.bulb_length[0] * src.bulb_length[0] + src.bulb_length[1] * src.bulb_length[1]
						+ src.bulb_length[2] * src.bulb_length[2]);
					const auto hull_radius = (src.radius + tube) * 1.05f;
					l.tube = tube;
					l.radius = hull_radius;

					const auto p = l.spot && l.tube <= 0.0f && l.half_angle < wide_spot_cutoff
						? spot_proxy(src.origin, l.axis, l.half_angle, hull_radius)
						: omni_proxy(src.origin, hull_radius);
					spots_as_spheres += l.spot && (l.tube > 0.0f || l.half_angle >= wide_spot_cutoff);

					auto& dest = world->frustumLights[i];
					dest.vertexCount = static_cast<unsigned int>(p.vertices.size());
					dest.vertices = allocator.allocate_array<char>(32 * p.vertices.size());
					l.hull_min = { FLT_MAX, FLT_MAX, FLT_MAX };
					l.hull_max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
					for (auto v = 0u; v < p.vertices.size(); v++)
					{
						auto* dst_v = &dest.vertices[32 * v];
						const float pos4[4] = { p.vertices[v][0], p.vertices[v][1], p.vertices[v][2], 1.0f };
						std::memcpy(dst_v, pos4, sizeof(pos4));
						const float out_dir[3] = { p.vertices[v][0] - src.origin[0], p.vertices[v][1] - src.origin[1], p.vertices[v][2] - src.origin[2] };
						const auto normal = dot3(out_dir, out_dir) < 1e-6f ? vec3{ -l.axis[0], -l.axis[1], -l.axis[2] } : normalized({ out_dir[0], out_dir[1], out_dir[2] });
						const auto packed_normal = pack_normal_10_10_10_2(normal);
						std::memcpy(dst_v + 28, &packed_normal, sizeof(packed_normal));
						for (auto k = 0; k < 3; k++)
						{
							l.hull_min[k] = std::min(l.hull_min[k], p.vertices[v][k]);
							l.hull_max[k] = std::max(l.hull_max[k], p.vertices[v][k]);
						}
					}
					dest.indexCount = static_cast<unsigned int>(p.triangles.size() * 3);
					dest.indices = allocator.allocate_array<unsigned short>(p.triangles.size() * 3);
					for (auto t = 0u; t < p.triangles.size(); t++)
					{
						dest.indices[t * 3 + 0] = static_cast<unsigned short>(p.triangles[t][0]);
						dest.indices[t * 3 + 1] = static_cast<unsigned short>(p.triangles[t][2]);
						dest.indices[t * 3 + 2] = static_cast<unsigned short>(p.triangles[t][1]);
					}
					hulls++;

					if (src.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT && src.can_use_shadow_map
						&& src.cos_half_fov_outer > 0.0f && src.cos_half_fov_outer < 1.0f)
					{
						frustums += build_view_frustum(src, world->lightViewFrustums[i]) ? 1u : 0u;
					}
				}

				const auto opaque_begin = world->dpvs.litOpaqueSurfsBegin;
				const auto opaque_end = std::min(world->dpvs.litOpaqueSurfsEnd, world->surfaceCount);
				std::size_t caster_total = 0;
				for (auto i = 0u; i < light_count; i++)
				{
					const auto& l = lights[i];
					if (!l.local)
					{
						continue;
					}
					std::vector<unsigned int> caster_surfaces;
					std::vector<unsigned short> caster_models;
					for (auto s = opaque_begin; s < opaque_end; s++)
					{
						if ((world->dpvs.surfaces[s].flags & 1) && reaches(l, world->dpvs.surfacesBounds[s].bounds))
						{
							caster_surfaces.push_back(s);
						}
					}
					for (auto m = 0u; m < world->dpvs.smodelCount; m++)
					{
						if (!(world->dpvs.smodelDrawInsts[m].flags & zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW)
							&& reaches(l, world->dpvs.smodelInsts[m].bounds))
						{
							caster_models.push_back(static_cast<unsigned short>(m));
						}
					}
					if (caster_surfaces.size() > 0xFFFF || caster_models.size() > 0xFFFF)
					{
						ZONETOOL_WARNING("world lights: light %u casters exceed 16-bit count (%zu surfs, %zu models), clamping",
							i, caster_surfaces.size(), caster_models.size());
						if (caster_surfaces.size() > 0xFFFF) caster_surfaces.resize(0xFFFF);
						if (caster_models.size() > 0xFFFF) caster_models.resize(0xFFFF);
					}
					auto& dst = world->shadowGeomOptimized[i];
					dst.surfaceCount = static_cast<unsigned short>(caster_surfaces.size());
					dst.smodelCount = static_cast<unsigned short>(caster_models.size());
					if (dst.surfaceCount)
					{
						dst.sortedSurfIndex = allocator.allocate_array<unsigned int>(dst.surfaceCount);
						std::memcpy(dst.sortedSurfIndex, caster_surfaces.data(), sizeof(unsigned int) * dst.surfaceCount);
					}
					if (dst.smodelCount)
					{
						dst.smodelIndex = allocator.allocate_array<unsigned short>(dst.smodelCount);
						std::memcpy(dst.smodelIndex, caster_models.data(), sizeof(unsigned short) * dst.smodelCount);
					}
					caster_total += caster_surfaces.size() + caster_models.size();
				}

				std::vector<unsigned int> dynamic;
				for (auto i = 0u; i < light_count && i < source_lights.size(); i++)
				{
					const auto& src = source_lights[i];
					if (lights[i].local && src.can_use_shadow_map && src.needs_dynamic_shadows)
					{
						dynamic.push_back(i);
					}
				}
				if (!dynamic.empty())
				{
					struct aabb_node
					{
						vec3 lo, hi;
						unsigned short first = 0, count = 0;
					};
					std::vector<aabb_node> nodes;
					std::vector<unsigned short> order;
					const auto bounds_of = [&](const std::vector<unsigned int>& list, aabb_node& n)
					{
						n.lo = { FLT_MAX, FLT_MAX, FLT_MAX };
						n.hi = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
						for (const auto idx : list)
						{
							for (auto k = 0; k < 3; k++)
							{
								n.lo[k] = std::min(n.lo[k], lights[idx].hull_min[k]);
								n.hi[k] = std::max(n.hi[k], lights[idx].hull_max[k]);
							}
						}
					};
					struct pending
					{
						std::vector<unsigned int> list;
						std::size_t node;
					};
					std::deque<pending> queue;
					nodes.emplace_back();
					queue.push_back({ dynamic, 0 });
					while (!queue.empty())
					{
						auto item = std::move(queue.front());
						queue.pop_front();
						bounds_of(item.list, nodes[item.node]);
						if (item.list.size() <= aabb_leaf_lights)
						{
							nodes[item.node].first = static_cast<unsigned short>(0x8000 | order.size());
							nodes[item.node].count = static_cast<unsigned short>(item.list.size());
							for (const auto idx : item.list)
							{
								order.push_back(static_cast<unsigned short>(idx));
							}
							continue;
						}
						const auto& n = nodes[item.node];
						auto axis = 0;
						for (auto k = 1; k < 3; k++)
						{
							if (n.hi[k] - n.lo[k] > n.hi[axis] - n.lo[axis])
							{
								axis = k;
							}
						}
						std::sort(item.list.begin(), item.list.end(), [&](const unsigned int a, const unsigned int b)
						{
							return lights[a].hull_min[axis] + lights[a].hull_max[axis] < lights[b].hull_min[axis] + lights[b].hull_max[axis];
						});
						const auto half = item.list.size() / 2;
						const auto first = nodes.size();
						nodes[item.node].first = static_cast<unsigned short>(first);
						nodes[item.node].count = 2;
						nodes.emplace_back();
						nodes.emplace_back();
						queue.push_back({ { item.list.begin(), item.list.begin() + half }, first });
						queue.push_back({ { item.list.begin() + half, item.list.end() }, first + 1 });
					}
					if (nodes.size() <= 0x7FFF && order.size() <= 0x7FFF)
					{
						auto& aabb = world->lightAABB;
						aabb.nodeCount = static_cast<unsigned short>(nodes.size());
						aabb.lightCount = static_cast<unsigned short>(order.size());
						aabb.nodeArray = allocator.allocate_array<zonetool::iw7::GfxLightAABBNode>(nodes.size());
						for (auto i = 0u; i < nodes.size(); i++)
						{
							auto& dst = aabb.nodeArray[i];
							for (auto k = 0; k < 3; k++)
							{
								dst.bound.midPoint[k] = (nodes[i].lo[k] + nodes[i].hi[k]) * 0.5f;
								dst.bound.halfSize[k] = (nodes[i].hi[k] - nodes[i].lo[k]) * 0.5f;
							}
							dst.firstChild = nodes[i].first;
							dst.childCount = nodes[i].count;
						}
						aabb.lightArray = allocator.allocate_array<unsigned short>(order.size());
						std::memcpy(aabb.lightArray, order.data(), sizeof(unsigned short) * order.size());
					}
				}

				const auto static_count = std::min(world->dpvs.staticSurfaceCount, world->surfaceCount);
				std::vector<unsigned char> is_sky(static_count, 0);
				for (auto s = 0u; s < static_count; s++)
				{
					const auto* mat = asset->dpvs.surfaces[s].material;
					if (mat && mat->techniqueSet && mat->techniqueSet->name && std::strstr(mat->techniqueSet->name, "sky"))
					{
						is_sky[s] = 1;
					}
				}
				const auto hits_of = [&](const zonetool::iw7::Bounds& bounds, std::vector<unsigned short>& hits)
				{
					for (auto i = 0u; i < light_count; i++)
					{
						if (lights[i].local && reaches(lights[i], bounds))
						{
							hits.push_back(static_cast<unsigned short>(i));
						}
					}
				};

				std::vector<std::vector<unsigned short>> surface_hits(static_count);
				for (auto s = 0u; s < static_count; s++)
				{
					if (!is_sky[s])
					{
						hits_of(world->dpvs.surfacesBounds[s].bounds, surface_hits[s]);
					}
				}
				std::vector<std::vector<unsigned short>> model_hits(world->dpvs.smodelCount);
				for (auto m = 0u; m < world->dpvs.smodelCount; m++)
				{
					hits_of(world->dpvs.smodelInsts[m].bounds, model_hits[m]);
				}

				std::vector<unsigned short> lists{ 0 };
				std::map<std::vector<unsigned short>, unsigned int> interned;
				const auto intern = [&](std::vector<unsigned short> hits) -> unsigned int
				{
					if (hits.empty())
					{
						return 0;
					}
					const auto found = interned.find(hits);
					if (found != interned.end())
					{
						return found->second;
					}
					const auto offset = static_cast<unsigned int>(lists.size());
					lists.push_back(static_cast<unsigned short>(hits.size()));
					lists.insert(lists.end(), hits.begin(), hits.end());
					interned.emplace(std::move(hits), offset);
					return offset;
				};

				std::vector<unsigned short> every_light;
				for (auto i = 0u; i < light_count; i++)
				{
					if (lights[i].local)
					{
						every_light.push_back(static_cast<unsigned short>(i));
					}
				}
				intern(every_light);

				std::vector<unsigned int> surface_offsets(static_count), model_offsets(world->dpvs.smodelCount);
				const auto hits_at = [&](const unsigned int k) -> std::vector<unsigned short>&
				{
					return k < static_count ? surface_hits[k] : model_hits[k - static_count];
				};
				const auto offset_at = [&](const unsigned int k) -> unsigned int&
				{
					return k < static_count ? surface_offsets[k] : model_offsets[k - static_count];
				};
				std::vector<unsigned int> order(static_count + world->dpvs.smodelCount);
				std::iota(order.begin(), order.end(), 0u);
				std::ranges::stable_sort(order, [&](const unsigned int a, const unsigned int b) { return hits_at(a).size() < hits_at(b).size(); });

				auto shared_surfaces = 0u, shared_models = 0u;
				for (const auto idx : order)
				{
					auto& hits = hits_at(idx);
					if (hits.empty() || interned.contains(hits) || lists.size() + hits.size() + 1 <= 0xFFFF)
					{
						offset_at(idx) = intern(std::move(hits));
						continue;
					}
					const std::vector<unsigned short>* best = nullptr;
					for (const auto& [list, offset] : interned)
					{
						if ((!best || list.size() < best->size()) && list.size() >= hits.size() && std::ranges::includes(list, hits))
						{
							best = &list;
						}
					}
					offset_at(idx) = best ? interned.at(*best) : 0;
					(idx < static_count ? shared_surfaces : shared_models)++;
				}

				auto longest = 0u;
				for (const auto& [list, offset] : interned)
				{
					longest = std::max(longest, static_cast<unsigned int>(list.size()));
				}
				for (auto s = 0u; s < static_count; s++)
				{
					const auto offset = static_cast<unsigned short>(surface_offsets[s]);
					std::memcpy(&world->dpvs.surfaces[s].unk1, &offset, sizeof(offset));
				}
				for (auto m = 0u; m < world->dpvs.smodelCount; m++)
				{
					world->dpvs.smodelDrawInsts[m].unk11 = static_cast<unsigned short>(model_offsets[m]);
				}

				auto& ll = world->lightLists;
				ll.surfaceListOffsetCount = static_count;
				ll.surfaceListOffsets = allocator.allocate_array<unsigned int>(std::max(1u, static_count));
				if (!surface_offsets.empty())
				{
					std::memcpy(ll.surfaceListOffsets, surface_offsets.data(), sizeof(unsigned int) * surface_offsets.size());
				}
				ll.smodelListOffsetCount = world->dpvs.smodelCount;
				ll.smodelListOffsets = allocator.allocate_array<unsigned int>(std::max(1u, world->dpvs.smodelCount));
				if (!model_offsets.empty())
				{
					std::memcpy(ll.smodelListOffsets, model_offsets.data(), sizeof(unsigned int) * model_offsets.size());
				}
				ll.listsSize = static_cast<unsigned int>(lists.size());
				ll.lists = allocator.allocate_array<unsigned short>(lists.size());
				std::memcpy(ll.lists, lists.data(), sizeof(unsigned short) * lists.size());

				ZONETOOL_INFO("world lights: %u hulls (%u wide spots as spheres), %u shadow frustums, %zu shadow casters, %zu dynamic lights in %u AABB nodes, light lists %zu distinct (longest %u) in %zu entries (shared %u surfs, %u models)",
					hulls, spots_as_spheres, frustums, caster_total, dynamic.size(), world->lightAABB.nodeCount,
					interned.size(), longest, lists.size(), shared_surfaces, shared_models);
			}

			void generate_umbra_tome_h1(GfxWorld* asset, zonetool::iw7::GfxWorld* world, utils::memory::allocator& allocator)
			{
				namespace umbra = utils::umbra;
				constexpr auto tome_version_magic = 0xD6000014u;
				constexpr auto lod_base_distance = 128.0f;
				constexpr auto view_volume_half_extent = 262144.0f;
				constexpr auto box_target = umbra::SCENE_OBJECT_TARGET | umbra::SCENE_OBJECT_VOLUME;

				world->numUmbraGates = 0;
				world->umbraGates = nullptr;
				world->umbraTomePtr = nullptr;

				const auto draw_everything_tome = [&]()
				{
					static_assert(sizeof(zonetool::iw7::Umbra::ImpTome) == 368);
					constexpr auto origin = 200000.0f;
					constexpr auto extent = 64.0f;
					const auto tome = allocator.allocate<zonetool::iw7::Umbra::ImpTome>();
					tome->m_versionMagic = tome_version_magic;
					tome->m_size = sizeof(zonetool::iw7::Umbra::ImpTome);
					tome->m_lodBaseDistance = lod_base_distance;
					tome->m_flags = 0;
					tome->m_treeMin = {origin, origin, origin};
					tome->m_treeMax = {origin + extent, origin + extent, origin + extent};
					tome->m_boundsMin = tome->m_treeMin;
					tome->m_boundsMax = tome->m_treeMax;
					tome->m_clusterCoordScale = 1.0f;
					const auto* bytes = reinterpret_cast<const unsigned char*>(&tome->m_size);
					const auto crc_size = tome->m_size - offsetof(zonetool::iw7::Umbra::ImpTome, m_size);
					auto crc = 0xFFFFFFFFu;
					for (std::size_t i = 0; i < crc_size; i++)
					{
						crc ^= bytes[i];
						for (auto bit = 0; bit < 8; bit++)
						{
							crc = (crc & 1u) ? ((crc >> 1) ^ 0x82F63B78u) : (crc >> 1);
						}
					}
					tome->m_crc32 = ~crc;
					world->umbraTomeSize = tome->m_size;
					world->umbraTomeData = reinterpret_cast<char*>(tome);
				};

				if (umbra::find_generator().empty() || !asset->dpvs.surfaces || !world->dpvs.sortedSurfIndex)
				{
					ZONETOOL_WARNING("umbra: umbra-tomegen.exe or surfaces missing, using draw-everything tome");
					draw_everything_tome();
					return;
				}

				const auto finite3 = [](const float* v)
				{
					return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
				};

				const auto is_opaque_h1_material = [](const Material* mat)
				{
					if (!mat || !mat->stateBitsTable || !mat->stateBitsCount || mat->cameraRegion != CAMERA_REGION_LIT_OPAQUE)
					{
						return false;
					}
					if (mat->name && std::string_view(mat->name).find("non_occluder") != std::string_view::npos)
					{
						return false;
					}
					const auto ts = source_techset_name(mat);
					if (ts.find("_t0") != std::string_view::npos || ts.find("_b0") != std::string_view::npos
						|| ts.find("_ba0") != std::string_view::npos || ts.find("_ndw") != std::string_view::npos)
					{
						return false;
					}

					bool depth_prepass_writes = false;
					const auto prepass_entry = static_cast<unsigned char>(mat->stateBitsEntry[TECHNIQUE_ZPREPASS]);
					if (prepass_entry != 0xFF && prepass_entry < mat->stateBitsCount)
					{
						const auto pre_bits0 = mat->stateBitsTable[prepass_entry].loadBits[0];
						const auto pre_bits1 = mat->stateBitsTable[prepass_entry].loadBits[1];
						if (!(pre_bits0 & GFXS0_ATEST_DISABLE)) return false;
						if (pre_bits1 & GFXS1_POLYGON_OFFSET_MASK) return false;
						depth_prepass_writes = (pre_bits1 & GFXS1_DEPTHWRITE) != 0;
					}

					auto passes = 0u;
					for (const auto tech : {TECHNIQUE_UNLIT, TECHNIQUE_EMISSIVE, TECHNIQUE_LIT, TECHNIQUE_LIT_DIR, TECHNIQUE_LIT_DIR_SHADOW})
					{
						const auto entry = static_cast<unsigned char>(mat->stateBitsEntry[tech]);
						if (entry == 0xFF || entry >= mat->stateBitsCount)
						{
							continue;
						}
						passes++;
						const auto bits0 = mat->stateBitsTable[entry].loadBits[0];
						const auto bits1 = mat->stateBitsTable[entry].loadBits[1];
						if (!(bits0 & GFXS0_ATEST_DISABLE)) return false;
						if (!depth_prepass_writes && !(bits1 & GFXS1_DEPTHWRITE)) return false;
						if (bits1 & GFXS1_POLYGON_OFFSET_MASK) return false;
					}
					return passes > 0;
				};

				umbra::tome_input input;
				input.name = world->baseName ? world->baseName : "world";
				input.params.thread_count = static_cast<std::uint32_t>(zonetool::parallel::detail::pool::instance().thread_count());
				input.params.smallest_hole = 2.0f; // 4 closes 8 unit window slots (mp_venus tower)
				input.params.object_group_cost = 0.001f; // group size of mp_frontier

				std::unordered_map<unsigned int, unsigned int> sorted_position;
				sorted_position.reserve(world->dpvs.staticSurfaceCount);
				for (auto sorted = 0u; sorted < world->dpvs.staticSurfaceCount; sorted++)
				{
					sorted_position.emplace(world->dpvs.sortedSurfIndex[sorted], sorted);
				}

				std::unordered_set<unsigned int> sky_surfaces;
				for (auto i = 0; i < asset->skyCount; i++)
				{
					const auto& sky = asset->skies[i];
					for (auto j = 0; j < sky.skySurfCount; j++)
					{
						const auto value = static_cast<unsigned int>(sky.skyStartSurfs[j]);
						sky_surfaces.insert(value);
						if (value < world->dpvs.staticSurfaceCount)
						{
							sky_surfaces.insert(world->dpvs.sortedSurfIndex[value]);
						}
					}
				}

				umbra::scene_view_volume volume{};
				for (auto axis = 0; axis < 3; axis++)
				{
					volume.mins[axis] = -view_volume_half_extent;
					volume.maxs[axis] = view_volume_half_extent;
				}
				input.view_volumes.push_back(volume);
				const auto view_box_model = input.add_box_model(volume.mins, volume.maxs);

				unsigned int occluders = 0, surfaces = 0, smodels = 0;
				for (auto surface = 0u; surface < asset->surfaceCount; surface++)
				{
					const auto sorted = sorted_position.find(surface);
					if (sorted == sorted_position.end())
					{
						continue;
					}
					const auto user_id = umbra::USER_ID_SURFACE | (sorted->second & umbra::USER_ID_INDEX_MASK);
					if (sky_surfaces.contains(surface))
					{
						input.objects.push_back({view_box_model, user_id, box_target});
						continue;
					}

					const auto& tris = asset->dpvs.surfaces[surface].tris;
					const auto vertices = asset->draw.vd.vertices;
					const auto indices = asset->draw.indices;
					const bool is_occluder = is_opaque_h1_material(asset->dpvs.surfaces[surface].material);
					bool ok = tris.triCount && tris.vertexCount && vertices && indices
						&& tris.firstVertex <= asset->draw.vertexCount
						&& tris.vertexCount <= asset->draw.vertexCount - tris.firstVertex
						&& tris.baseIndex <= asset->draw.indexCount
						&& tris.triCount * 3u <= asset->draw.indexCount - tris.baseIndex;

					umbra::tome_model model;
					if (ok)
					{
						std::vector<int> remap(tris.vertexCount, -1);
						model.indices.reserve(static_cast<std::size_t>(tris.triCount) * 3);
						for (auto i = 0u; i < tris.triCount * 3u; i++)
						{
							const auto index = indices[tris.baseIndex + i];
							if (index >= tris.vertexCount)
							{
								ok = false;
								break;
							}
							if (remap[index] == -1)
							{
								const auto* xyz = vertices[tris.firstVertex + index].xyz;
								if (!finite3(xyz))
								{
									ok = false;
									break;
								}
								remap[index] = static_cast<int>(model.vertices.size() / 3);
								model.vertices.insert(model.vertices.end(), xyz, xyz + 3);
							}
							model.indices.push_back(static_cast<unsigned int>(remap[index]));
						}
					}
					if (!ok)
					{
						input.objects.push_back({view_box_model, user_id, box_target});
						continue;
					}

					input.models.emplace_back(std::move(model));
					const auto model_index = static_cast<unsigned int>(input.models.size() - 1);
					auto flags = static_cast<unsigned int>(umbra::SCENE_OBJECT_TARGET);
					if (is_occluder)
					{
						flags |= umbra::SCENE_OBJECT_OCCLUDER;
						occluders++;
					}
					surfaces++;
					input.objects.push_back({model_index, user_id, flags});
				}

				for (auto i = 0u; i < asset->dpvs.smodelCount && i < umbra::USER_ID_INDEX_MASK; i++)
				{
					const auto& bounds = asset->dpvs.smodelInsts[i].bounds;
					float mins[3]{}, maxs[3]{};
					for (auto axis = 0; axis < 3; axis++)
					{
						mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
						maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];
					}
					if (!finite3(mins) || !finite3(maxs))
					{
						continue;
					}
					input.objects.push_back({input.add_box_model(mins, maxs), umbra::USER_ID_SMODEL | (i + 1), box_target});
					smodels++;
				}

				const auto& lights = com_world::last_primary_lights();
				for (auto i = 0u; i < world->primaryLightCount; i++)
				{
					auto model_index = view_box_model;
					if (i < lights.size())
					{
						const auto& light = lights[i];
						if ((light.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT || light.type == zonetool::iw7::GFX_LIGHT_TYPE_OMNI)
							&& light.radius > 0.0f && std::isfinite(light.radius) && finite3(light.origin))
						{
							float mins[3]{}, maxs[3]{};
							for (auto axis = 0; axis < 3; axis++)
							{
								mins[axis] = light.origin[axis] - light.radius;
								maxs[axis] = light.origin[axis] + light.radius;
							}
							model_index = input.add_box_model(mins, maxs);
						}
					}
					input.objects.push_back({model_index, umbra::USER_ID_PRIMARY_LIGHT | i, box_target});
				}

				const auto add_never_culled = [&](const unsigned int type, const unsigned int count)
				{
					for (auto i = 0u; i < count; i++)
					{
						input.objects.push_back({view_box_model, type | i, box_target});
					}
				};
				add_never_culled(umbra::USER_ID_REFLECTION_PROBE, world->draw.reflectionProbeData.reflectionProbeInstanceCount);
				add_never_culled(umbra::USER_ID_VOLUMETRIC, world->draw.volumetrics.volumetricCount);
				add_never_culled(umbra::USER_ID_DECAL, world->draw.decalVolumeCollectionCount);

				const auto log = [](const std::string& line)
				{
					ZONETOOL_INFO("umbra: %s", line.data());
				};

				umbra::tome_result result;
				for (auto attempt = 0;; attempt++)
				{
					if (!umbra::generate_tome(input, result, log))
					{
						ZONETOOL_WARNING("umbra: %s, using draw-everything tome", result.error.data());
						draw_everything_tome();
						return;
					}

					const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
					const std::unordered_set<unsigned int> present(ids.begin(), ids.end());
					std::vector<unsigned int> dropped;
					const umbra::tome_object* always_visible = nullptr;
					for (auto& object : input.objects)
					{
						if (!present.contains(object.user_id))
						{
							dropped.push_back(object.user_id);
							object.model = view_box_model;
							object.flags = box_target;
						}
						else if (object.model == view_box_model)
						{
							always_visible = &object;
						}
					}
					if (dropped.empty())
					{
						break;
					}
					ZONETOOL_WARNING("umbra: optimizer dropped %zu of %zu targets", dropped.size(), input.objects.size());
					if (always_visible && umbra::add_user_ids(result.data, dropped, always_visible->user_id))
					{
						umbra::inspect_tome(result.data.data(), result.data.size(), result.stats);
						ZONETOOL_INFO("umbra: added the dropped targets to an always visible object");
						break;
					}
					if (attempt > 0)
					{
						ZONETOOL_WARNING("umbra: targets still missing after retry, using draw-everything tome");
						draw_everything_tome();
						return;
					}
				}

				const auto& stats = result.stats;
				ZONETOOL_INFO("umbra: tome 0x%X, %u bytes, %d objects (%u user IDs), %d tiles, %u cells, %u portals, %u surfaces (%u occluders), %u smodels in %.1fs",
					stats.version, stats.size, stats.object_count, stats.user_id_count, stats.tile_count, stats.cell_count, stats.portal_count,
					surfaces, occluders, smodels, result.generation_seconds);

				if (stats.object_count <= 0)
				{
					draw_everything_tome();
					return;
				}

				const auto data = allocator.allocate_array<char>(result.data.size());
				std::memcpy(data, result.data.data(), result.data.size());
				world->umbraTomeSize = static_cast<unsigned int>(result.data.size());
				world->umbraTomeData = data;
			}

			zonetool::iw7::GfxImage* convert_h1_lightmap_secondary(GfxImage* src, const char* name, utils::memory::allocator& allocator)
			{
				if (!src || !src->pixelData || src->imageFormat != DXGI_FORMAT_R16G16B16A16_FLOAT || src->width == 0 || src->height == 0)
				{
					return nullptr;
				}
				namespace builder = zonetool::iw7::level_builder;
				const unsigned int w = src->width;
				const unsigned int h = src->height;
				const unsigned int blocks_x = (w + 3) / 4;
				const unsigned int blocks_y = (h + 3) / 4;
				const unsigned int byte_size = blocks_x * blocks_y * 16;
				auto* pixels = allocator.allocate_array<std::uint8_t>(byte_size);
				const auto* src_h = reinterpret_cast<const std::uint16_t*>(src->pixelData);
				auto* out = pixels;
				for (unsigned int by = 0; by < blocks_y; by++)
				{
					for (unsigned int bx = 0; bx < blocks_x; bx++)
					{
						std::uint16_t texels[16][3]{};
						for (unsigned int t = 0; t < 16; t++)
						{
							const unsigned int x = std::min(bx * 4 + (t % 4), w - 1);
							const unsigned int y = std::min(by * 4 + (t / 4), h - 1);
							const auto* p = src_h + (static_cast<std::size_t>(y) * w + x) * 4;
							for (int c = 0; c < 3; c++)
							{
								const std::uint16_t hv = p[c];
								texels[t][c] = ((hv & 0x8000u) != 0 || (hv & 0x7C00u) == 0x7C00u) ? static_cast<std::uint16_t>(0) : hv;
							}
						}
						builder::bc6h_encode_block(texels, out);
						out += 16;
					}
				}

				const auto image = allocator.allocate<zonetool::iw7::GfxImage>();
				image->name = allocator.duplicate_string(name);
				image->imageFormat = DXGI_FORMAT_BC6H_UF16;
				image->flags = 0x3B;
				image->mapType = zonetool::iw7::MAPTYPE_2D;
				image->semantic = zonetool::iw7::TS_FUNCTION;
				image->category = zonetool::iw7::IMG_CATEGORY_LIGHTMAP;
				image->width = static_cast<unsigned short>(w);
				image->height = static_cast<unsigned short>(h);
				image->depth = 1;
				image->numElements = 1;
				image->levelCount = 1;
				image->streamed = false;
				image->dataLen1 = byte_size;
				image->dataLen2 = byte_size;
				image->pixelData = pixels;
				return image;
			}

			zonetool::iw7::GfxImage* convert_h1_lightmap_secondunorm(GfxImage* src, const char* name, utils::memory::allocator& allocator)
			{
				if (!src || !src->pixelData || src->imageFormat != DXGI_FORMAT_R16G16B16A16_FLOAT || src->width == 0 || src->height < 2)
				{
					return nullptr;
				}
				const unsigned int w = src->width;
				const unsigned int h = src->height / 2;
				const unsigned int byte_size = w * h * 2;
				auto* pixels = allocator.allocate_array<std::uint8_t>(byte_size);
				const auto* src_h = reinterpret_cast<const std::uint16_t*>(src->pixelData);
				const std::size_t half_stride = static_cast<std::size_t>(w) * h * 4;
				for (unsigned int y = 0; y < h; y++)
				{
					for (unsigned int x = 0; x < w; x++)
					{
						const std::size_t idx = (static_cast<std::size_t>(y) * w + x) * 4;
						const float nx = std::clamp(half_float::half_to_float(src_h[idx + 3]), -1.0f, 1.0f);
						const float ny = std::clamp(half_float::half_to_float(src_h[half_stride + idx + 3]), -1.0f, 1.0f);
						const float nz = std::sqrt(std::max(0.0f, 1.0f - nx * nx - ny * ny));
						const float inv_l1 = 1.0f / std::max(std::fabs(nx) + std::fabs(ny) + nz, 1e-6f);
						const std::size_t out_idx = (static_cast<std::size_t>(y) * w + x) * 2;
						pixels[out_idx + 0] = static_cast<std::uint8_t>(std::clamp(((nx + ny) * inv_l1 * 0.5f + 0.5f) * 255.0f + 0.5f, 0.0f, 255.0f));
						pixels[out_idx + 1] = static_cast<std::uint8_t>(std::clamp(((nx - ny) * inv_l1 * 0.5f + 0.5f) * 255.0f + 0.5f, 0.0f, 255.0f));
					}
				}

				const auto image = allocator.allocate<zonetool::iw7::GfxImage>();
				image->name = allocator.duplicate_string(name);
				image->imageFormat = DXGI_FORMAT_R8G8_UNORM;
				image->flags = 0x3B;
				image->mapType = zonetool::iw7::MAPTYPE_2D;
				image->semantic = zonetool::iw7::TS_FUNCTION;
				image->category = zonetool::iw7::IMG_CATEGORY_LIGHTMAP;
				image->width = static_cast<unsigned short>(w);
				image->height = static_cast<unsigned short>(h);
				image->depth = 1;
				image->numElements = 1;
				image->levelCount = 1;
				image->streamed = false;
				image->dataLen1 = byte_size;
				image->dataLen2 = byte_size;
				image->pixelData = pixels;
				return image;
			}
		}

		namespace gfx_world
		{
			namespace
			{
				bool has_emissive_material(const XModel* model)
				{
					if (!model || !model->materialHandles)
					{
						return false;
					}
					for (auto i = 0; i < model->numsurfs; i++)
					{
						const auto* material = model->materialHandles[i];
						if (material && material->cameraRegion == CAMERA_REGION_EMISSIVE)
						{
							return true;
						}
					}
					return false;
				}

				bool is_lightmapped_surface_ts(const std::string_view ts)
				{
					return (ts.starts_with("ml_") || ts.starts_with("mlc_"))
						&& ts != "ml_shadowcaster"
						&& ts.find("_ndw") == std::string_view::npos
						&& ts.find("_b0") == std::string_view::npos
						&& ts.find("_ba0") == std::string_view::npos
						&& ts.find("_im") == std::string_view::npos
						&& ts.find("_misv") == std::string_view::npos
						&& ts.find("unlit") == std::string_view::npos;
				}

				bool has_lightmapped_surface(const XModel* model)
				{
					if (!model || !model->materialHandles || model->numsurfs == 0)
					{
						return false;
					}
					for (auto i = 0; i < model->numsurfs; i++)
					{
						const auto* material = model->materialHandles[i];
						if (is_lightmapped_surface_ts(source_techset_name(material)))
						{
							return true;
						}
					}
					return false;
				}

				bool is_lightmapped_model(const XModel* model)
				{
					if (!model || !model->materialHandles || model->numsurfs == 0)
					{
						return false;
					}
					bool any = false;
					for (auto i = 0; i < model->numsurfs; i++)
					{
						const auto* material = model->materialHandles[i];
						const auto ts = source_techset_name(material);
						if (ts.empty())
						{
							return false;
						}
						if (ts == "ml_shadowcaster" || ts == "m_shadowcaster")
						{
							continue;
						}
						if (!is_lightmapped_surface_ts(ts))
						{
							return false;
						}
						any = true;
					}
					return any;
				}

				bool is_vertexlit_model(const XModel* model)
				{
					if (!model || !model->materialHandles || model->numsurfs == 0)
					{
						return false;
					}
					bool any = false;
					for (auto i = 0; i < model->numsurfs; i++)
					{
						const auto* material = model->materialHandles[i];
						const auto ts = source_techset_name(material);
						if (ts.empty())
						{
							return false;
						}
						if (ts == "m_shadowcaster")
						{
							continue;
						}
						if ((!ts.starts_with("mv_") && !ts.starts_with("mvc_"))
							|| ts.find("_ndw") != std::string_view::npos
							|| ts.find("_b0") != std::string_view::npos
							|| ts.find("_ba0") != std::string_view::npos
							|| ts.find("_im") != std::string_view::npos
							|| ts.find("_t0") != std::string_view::npos
							|| ts.find("_misv") != std::string_view::npos
							|| ts.find("unlit") != std::string_view::npos)
						{
							return false;
						}
						any = true;
					}
					return any;
				}

				bool has_flag_material(const XModel* model)
				{
					if (!model || !model->materialHandles)
					{
						return false;
					}
					for (auto i = 0; i < model->numsurfs; i++)
					{
						const auto* material = model->materialHandles[i];
						if (source_techset_name(material).find("_flag") != std::string_view::npos)
						{
							return true;
						}
					}
					return false;
				}

				unsigned int get_model_vertex_count(const XModel* model)
				{
					auto count = 0u;
					if (!model)
					{
						return count;
					}
					for (auto i = 0; i < model->numLods; i++)
					{
						const auto* surfaces = model->lodInfo[i].modelSurfs;
						if (!surfaces || !surfaces->surfs)
						{
							continue;
						}
						for (auto j = 0; j < surfaces->numsurfs; j++)
						{
							count += surfaces->surfs[j].vertCount;
						}
					}
					return count;
				}
			}

			float sample_h1_lightgrid_luminance(const GfxWorld* asset, const float* position, const float default_lum)
			{
				const auto& src_grid = asset->lightGrid;
				const auto& src_tree = src_grid.tree[0];
				if (!position || src_tree.nodeCount == 0 || !src_tree.p_nodeTable || !src_tree.p_leafTable
					|| !src_grid.paletteBitstream || !src_grid.paletteEntryAddress || src_grid.paletteEntryCount == 0)
				{
					return default_lum;
				}

				lightgrid_tree::tree_view view{};
				view.max_depth = src_tree.maxDepth;
				view.node_count = src_tree.nodeCount;
				view.coord_min_grid_space = src_tree.coordMinGridSpace;
				view.coord_max_grid_space = src_tree.coordMaxGridSpace;
				view.default_color_index_bit_count = src_tree.defaultColorIndexBitCount;
				view.default_light_index_bit_count = src_tree.defaultLightIndexBitCount;
				view.node_table = src_tree.p_nodeTable;
				view.leaf_table_size = src_tree.leafTableSize;
				view.leaf_table = src_tree.p_leafTable;
				view.size_bits = lightgrid_tree::leaf_size_bits::h1;

				const lightgrid_sh::encoder_config cfg{
					static_cast<std::int8_t>(src_grid.rangeExponent8BitsEncoding),
					static_cast<std::int8_t>(src_grid.rangeExponent12BitsEncoding),
					static_cast<std::int8_t>(src_grid.rangeExponent16BitsEncoding),
				};

				const auto gx = static_cast<int>(std::floor(position[0] / 32.0f)) + 4096;
				const auto gy = static_cast<int>(std::floor(position[1] / 32.0f)) + 4096;
				const auto gz = static_cast<int>(std::floor(position[2] / 64.0f)) + 2048;

				const auto eval_cell = [&](const int cx, const int cy, const int cz, float& out_lum) -> bool
				{
					if (cx < 0 || cy < 0 || cz < 0 || cx > 0xFFFF || cy > 0xFFFF || cz > 0xFFFF)
					{
						return false;
					}
					const unsigned short pos[3] = {
						static_cast<unsigned short>(cx),
						static_cast<unsigned short>(cy),
						static_cast<unsigned short>(cz)
					};
					lightgrid_tree::raw_result res{};
					if (!lightgrid_tree::lookup(view, pos, res))
					{
						return false;
					}
					if (res.color_index >= src_grid.paletteEntryCount || res.color_index == src_grid.missingGridColorIndex)
					{
						return false;
					}
					const int addr = src_grid.paletteEntryAddress[res.color_index];
					if (addr < 0 || static_cast<unsigned int>(addr) >= src_grid.paletteBitstreamSize)
					{
						return false;
					}
					float bins[56][3]{};
					lightgrid_sh::sh_coeffs sh{};
					lightgrid_sh::decode_entry(cfg, src_grid.paletteBitstream + addr, sh);
					lightgrid_sh::sh_to_hdr_colors(sh, bins);
					double sum = 0.0;
					for (unsigned int j = 0; j < 56; j++)
					{
						sum += 0.299 * bins[j][0] + 0.587 * bins[j][1] + 0.114 * bins[j][2];
					}
					const float lum = static_cast<float>(sum / 56.0);
					if (!(lum > 0.0f) || !std::isfinite(lum))
					{
						return false;
					}
					out_lum = lum;
					return true;
				};

				float lum = 0.0f;
				if (eval_cell(gx, gy, gz, lum))
				{
					return lum;
				}

				int best_dist = 0x7FFFFFFF;
				float best_lum = default_lum;
				for (int dz = -2; dz <= 2; dz++)
				{
					for (int dy = -2; dy <= 2; dy++)
					{
						for (int dx = -2; dx <= 2; dx++)
						{
							const int d2 = dx * dx + dy * dy + dz * dz;
							if (d2 >= best_dist)
							{
								continue;
							}
							if (eval_cell(gx + dx, gy + dy, gz + dz, lum))
							{
								best_dist = d2;
								best_lum = lum;
							}
						}
					}
				}
				return best_lum;
			}

			zonetool::iw7::GfxImage* generate_reflection_probe_array_image(const GfxWorld* asset, utils::memory::allocator& allocator,
				std::vector<float>& out_irrad_scales)
			{
				out_irrad_scales.clear();
				const auto* draw = &asset->draw;
				constexpr unsigned int first_probe = 1;
				if (draw->reflectionProbeCount <= first_probe || !draw->reflectionProbes)
				{
					ZONETOOL_WARNING("reflection probes: %u probes, *reflection_probe_array not built", draw->reflectionProbeCount);
					return nullptr;
				}

				const auto probe_count = draw->reflectionProbeCount - first_probe;
				const auto* reference = draw->reflectionProbes[first_probe];
				if (!reference)
				{
					ZONETOOL_WARNING("reflection probe %u is null, *reflection_probe_array not built", first_probe);
					return nullptr;
				}

				const unsigned int width = reference->width;
				const unsigned int levels = reference->levelCount;
				for (auto i = first_probe; i < draw->reflectionProbeCount; i++)
				{
					const auto* probe = draw->reflectionProbes[i];
					if (!probe || !probe->pixelData || probe->width != width || probe->height != width
						|| probe->levelCount != levels || probe->imageFormat != reference->imageFormat || !width || !levels)
					{
						ZONETOOL_WARNING("reflection probe %u is unusable, *reflection_probe_array not built", i);
						return nullptr;
					}
				}

				double default_sum = 0.0;
				for (unsigned int j = 0; j < 56; j++)
				{
					const float r = half_float::half_to_float(asset->lightGrid.defaultLightGridColors.rgb[j][0]);
					const float g = half_float::half_to_float(asset->lightGrid.defaultLightGridColors.rgb[j][1]);
					const float b = half_float::half_to_float(asset->lightGrid.defaultLightGridColors.rgb[j][2]);
					default_sum += 0.299 * r + 0.587 * g + 0.114 * b;
				}
				const float default_lum = (default_sum > 1e-7 && std::isfinite(default_sum))
					? static_cast<float>(default_sum / 56.0)
					: 1.0f;

				namespace builder = zonetool::iw7::level_builder;

				unsigned int face_bytes = 0;
				for (auto level = 0u; level < levels; level++)
				{
					face_bytes += builder::bc6h_surface_bytes(std::max(1u, width >> level));
				}

				const auto size = face_bytes * 6 * probe_count;
				const auto pixels = allocator.allocate_array<std::uint8_t>(size);
				auto* out = pixels;

				out_irrad_scales.resize(probe_count, default_lum);
				for (auto probe_index = 0u; probe_index < probe_count; probe_index++)
				{
					const auto src_idx = first_probe + probe_index;
					const auto* probe = draw->reflectionProbes[src_idx];
					const float* origin = draw->reflectionProbeOrigins ? draw->reflectionProbeOrigins[src_idx].origin : nullptr;
					const float irrad_scale = sample_h1_lightgrid_luminance(asset, origin, default_lum);
					out_irrad_scales[probe_index] = irrad_scale;
					ZONETOOL_INFO("reflection probe %u: irrad_scale=%.6f", src_idx, irrad_scale);
					const auto* source = probe->pixelData;
					for (auto face = 0u; face < 6; face++)
					{
						for (auto level = 0u; level < levels; level++)
						{
							const auto level_width = std::max(1u, width >> level);

							DirectX::Image face_image{};
							face_image.width = level_width;
							face_image.height = level_width;
							face_image.format = static_cast<DXGI_FORMAT>(probe->imageFormat);
							face_image.pixels = const_cast<std::uint8_t*>(source);
							DirectX::ComputePitch(face_image.format, face_image.width, face_image.height, face_image.rowPitch, face_image.slicePitch);

							DirectX::ScratchImage converted;
							const auto hr = DirectX::Convert(face_image, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT,
								DirectX::TEX_THRESHOLD_DEFAULT, converted);
							if (FAILED(hr))
							{
								ZONETOOL_WARNING("reflection probe %u: convert from format %u failed (0x%08X)",
									src_idx, static_cast<unsigned int>(probe->imageFormat), static_cast<unsigned int>(hr));
								return nullptr;
							}

							const auto* rgba = reinterpret_cast<const float*>(converted.GetImage(0, 0, 0)->pixels);
							const auto blocks = (level_width + 3) / 4;
							for (auto block_y = 0u; block_y < blocks; block_y++)
							{
								for (auto block_x = 0u; block_x < blocks; block_x++)
								{
									std::uint16_t texels[16][3]{};
									for (auto t = 0u; t < 16; t++)
									{
										const auto x = std::min(block_x * 4 + (t % 4), level_width - 1);
										const auto y = std::min(block_y * 4 + (t / 4), level_width - 1);
										const auto* pixel = rgba + (static_cast<std::size_t>(y) * level_width + x) * 4;
										for (auto c = 0; c < 3; c++)
										{
											texels[t][c] = builder::bc6h_float_to_half(pixel[c] * irrad_scale);
										}
									}

									builder::bc6h_encode_block(texels, out);
									out += 16;
								}
							}

							source += face_image.slicePitch;
						}
					}
				}

				const auto image = allocator.allocate<zonetool::iw7::GfxImage>();
				image->name = allocator.duplicate_string("*reflection_probe_array");
				image->imageFormat = DXGI_FORMAT_BC6H_UF16;
				image->flags = 0x28301;
				image->mapType = zonetool::iw7::MAPTYPE_CUBE_ARRAY;
				image->semantic = zonetool::iw7::TS_FUNCTION;
				image->category = zonetool::iw7::IMG_CATEGORY_AUTO_GENERATED;
				image->width = static_cast<unsigned short>(width);
				image->height = static_cast<unsigned short>(width);
				image->depth = 1;
				image->numElements = static_cast<unsigned short>(probe_count);
				image->levelCount = static_cast<unsigned char>(levels);
				image->streamed = false;
				image->dataLen1 = size;
				image->dataLen2 = size;
				image->pixelData = pixels;

				ZONETOOL_INFO("reflection probes: *reflection_probe_array %ux%u, %u probes, %u levels, %u bytes",
					width, width, probe_count, levels, size);
				return image;
			}

			zonetool::iw7::GfxWorld* convert(GfxWorld* asset, utils::memory::allocator& allocator)
			{
				auto new_asset = allocator.allocate<zonetool::iw7::GfxWorld>();

				REINTERPRET_CAST_SAFE(name);
				REINTERPRET_CAST_SAFE(baseName);
				new_asset->bspVersion = 159;
				COPY_VALUE(planeCount);
				COPY_VALUE(nodeCount);
				COPY_VALUE(surfaceCount);

				COPY_VALUE(skyCount);
				new_asset->skies = allocator.allocate_array<zonetool::iw7::GfxSky>(asset->skyCount);
				for (int i = 0; i < asset->skyCount; i++)
				{
					COPY_VALUE(skies[i].skySurfCount);
					REINTERPRET_CAST_SAFE(skies[i].skyStartSurfs);
					COPY_ASSET(skies[i].skyImage);
					COPY_VALUE(skies[i].skySamplerState);
				}

				COPY_VALUE(lastSunPrimaryLightIndex);
				COPY_VALUE(primaryLightCount);
				new_asset->movingScriptablePrimaryLightCount = 0;

				new_asset->sortKeyLitDecal = 7;
				new_asset->sortKeyEffectDecal = 14;
				new_asset->sortKeyTopDecal = 17;
				new_asset->sortKeyEffectAuto = 35;
				new_asset->sortKeyDistortion = 24;
				new_asset->sortKeyEffectDistortion = 36;
				new_asset->sortKey2D = 41;
				new_asset->sortKeyOpaqueBegin = 1;
				new_asset->sortKeyOpaqueEnd = 6;
				new_asset->sortKeyDecalBegin = 7;
				new_asset->sortKeyDecalEnd = 17;
				new_asset->sortKeyTransBegin = 18;
				new_asset->sortKeyTransEnd = 34;
				new_asset->sortKeyEmissiveBegin = 35;
				new_asset->sortKeyEmissiveEnd = 40;

				const int source_cell_count = asset->dpvsPlanes.cellCount;
				const bool merge_cells = source_cell_count > 1;
				new_asset->dpvsPlanes.cellCount = merge_cells ? 1 : source_cell_count;
				REINTERPRET_CAST_SAFE(dpvsPlanes.planes);
				if (merge_cells && asset->dpvsPlanes.nodes && asset->nodeCount > 0)
				{
					new_asset->dpvsPlanes.nodes = allocator.allocate_array<unsigned short>(asset->nodeCount);
					std::memcpy(new_asset->dpvsPlanes.nodes, asset->dpvsPlanes.nodes, sizeof(unsigned short) * asset->nodeCount);
					std::vector<int> pending{0};
					while (!pending.empty())
					{
						const int node = pending.back();
						pending.pop_back();
						if (node < 0 || node + 1 >= asset->nodeCount)
						{
							continue;
						}
						auto& value = new_asset->dpvsPlanes.nodes[node];
						if (value == 0)
						{
							continue;
						}
						if (value <= static_cast<unsigned short>(source_cell_count))
						{
							value = 1;
							continue;
						}
						value = static_cast<unsigned short>(value - (source_cell_count + 1) + 2);
						pending.push_back(node + 2);
						pending.push_back(node + new_asset->dpvsPlanes.nodes[node + 1]);
					}
				}
				else
				{
					REINTERPRET_CAST_SAFE(dpvsPlanes.nodes);
				}
				if (asset->dpvsPlanes.sceneEntCellBits)
				{
					new_asset->dpvsPlanes.sceneEntCellBits = allocator.allocate_array<unsigned int>(
						static_cast<std::size_t>(new_asset->dpvsPlanes.cellCount) * 512);
				}

				if (merge_cells)
				{
					new_asset->cells = allocator.allocate_array<zonetool::iw7::GfxCell>(1);
					float lows[3]{FLT_MAX, FLT_MAX, FLT_MAX};
					float highs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (int i = 0; i < source_cell_count; i++)
					{
						expand_bounds(lows, highs, asset->cells[i].bounds);
					}
					for (int k = 0; k < 3; k++)
					{
						new_asset->cells[0].bounds.midPoint[k] = (lows[k] + highs[k]) * 0.5f;
						new_asset->cells[0].bounds.halfSize[k] = (highs[k] - lows[k]) * 0.5f;
					}
				}
				else
				{
					new_asset->cells = allocator.allocate_array<zonetool::iw7::GfxCell>(source_cell_count);
					for (int i = 0; i < source_cell_count; i++)
					{
						COPY_ARR(cells[i].bounds);
						COPY_VALUE(cells[i].portalCount);
						REINTERPRET_CAST_SAFE(cells[i].portals);
					}
				}

				new_asset->cellTransientInfos = allocator.allocate_array<zonetool::iw7::GfxCellTransientInfo>(new_asset->dpvsPlanes.cellCount);
				for (unsigned short i = 0; i < new_asset->dpvsPlanes.cellCount; i++)
				{
					new_asset->cellTransientInfos[i].aabbTreeIndex = i;
					new_asset->cellTransientInfos[i].transientZone = 0;
				}

				assert(asset->draw.reflectionProbeCount);
				std::vector<float> probe_irrad_scales;
				auto* probe_array_image = generate_reflection_probe_array_image(asset, allocator, probe_irrad_scales);
				convert_reflection_probes(asset, new_asset, allocator, probe_array_image, probe_irrad_scales);

				// todo...
				new_asset->draw.lightmapReindexData;

				new_asset->draw.iesLookupTexture = zonetool::iw7::level_builder::generate_ies_lookup(allocator);

				new_asset->draw.decalVolumeCollectionCount = 0;
				new_asset->draw.decalVolumeCollections = nullptr;
				
				COPY_ASSET(draw.lightmapOverridePrimary);
				COPY_ASSET(draw.lightmapOverrideSecondary);
				
				const int nolm_index = asset->draw.lightmapCount;
				new_asset->draw.lightMapCount = asset->draw.lightmapCount + 1;
				new_asset->draw.lightMaps = allocator.allocate_array<zonetool::iw7::GfxLightMap*>(new_asset->draw.lightMapCount);
				for (int i = 0; i < asset->draw.lightmapCount; i++)
				{
					new_asset->draw.lightMaps[i] = allocator.allocate<zonetool::iw7::GfxLightMap>();
					new_asset->draw.lightMaps[i]->name = allocator.duplicate_string(utils::string::va("*lightmap%d", i));
					if (asset->draw.lightmaps[i].primary) // primary
					{
						new_asset->draw.lightMaps[i]->textures[0] = allocator.allocate<zonetool::iw7::GfxImage>();
						new_asset->draw.lightMaps[i]->textures[0]->name = asset->draw.lightmaps[i].primary->name;
					}
					if (asset->draw.lightmaps[i].secondary) // secondary
					{
						new_asset->draw.lightMaps[i]->textures[1] = allocator.allocate<zonetool::iw7::GfxImage>();
						new_asset->draw.lightMaps[i]->textures[1]->name = asset->draw.lightmaps[i].secondary->name;
					}
					//new_asset->draw.lightMaps[i]->textures[2] = nullptr; // secondunorm
					new_asset->draw.lightMaps[i]->textures[2] = allocator.allocate<zonetool::iw7::GfxImage>();
					new_asset->draw.lightMaps[i]->textures[2]->name = allocator.duplicate_string(utils::string::va("*lightmap%d_secondunorm", i));
				}
				{
					auto* lm = allocator.allocate<zonetool::iw7::GfxLightMap>();
					lm->name = allocator.duplicate_string(utils::string::va("*lightmap%d", nolm_index));
					lm->textures[0] = allocator.allocate<zonetool::iw7::GfxImage>();
					lm->textures[0]->name = allocator.duplicate_string(utils::string::va("*lightmap%d_primary", nolm_index));
					lm->textures[1] = allocator.allocate<zonetool::iw7::GfxImage>();
					lm->textures[1]->name = allocator.duplicate_string(utils::string::va("*lightmap%d_secondary", nolm_index));
					lm->textures[2] = allocator.allocate<zonetool::iw7::GfxImage>();
					lm->textures[2]->name = allocator.duplicate_string(utils::string::va("*lightmap%d_secondunorm", nolm_index));
					new_asset->draw.lightMaps[nolm_index] = lm;
				}
				new_asset->draw.lightmapTextures = nullptr; // runtime data, allocated elsewhere

				new_asset->draw.unused1 = nullptr;
				new_asset->draw.unused2 = nullptr;
				new_asset->draw.unused3 = nullptr;

				new_asset->draw.transientZoneCount = 1;
				new_asset->draw.transientZones[0] = allocator.allocate<zonetool::iw7::GfxWorldTransientZone>();
				new_asset->draw.transientZones[0]->name = allocator.duplicate_string(filesystem::get_fastfile());
				new_asset->draw.transientZones[0]->transientZoneIndex = 0;

				new_asset->draw.transientZones[0]->vertexCount = asset->draw.vertexCount;
				new_asset->draw.transientZones[0]->vd.vertices = allocator.allocate_array<zonetool::iw7::GfxWorldVertex>(asset->draw.vertexCount);
				for (unsigned int i = 0; i < asset->draw.vertexCount; i++)
				{
					static_assert(sizeof(zonetool::h1::GfxWorldVertex) == sizeof(zonetool::iw7::GfxWorldVertex));
					memcpy(&new_asset->draw.transientZones[0]->vd.vertices[i], &asset->draw.vd.vertices[i], sizeof(zonetool::h1::GfxWorldVertex));

					//float default_visibility[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
					//new_asset->draw.transientZones[0]->vd.vertices[i].selfVisibility.packed = self_visibility::XSurfacePackSelfVisibility(default_visibility);
				}

				new_asset->draw.transientZones[0]->vertexLayerDataSize = 0;
				new_asset->draw.transientZones[0]->vld.data = nullptr;

				auto convert_aabb_node = [](zonetool::iw7::GfxAabbTree* dst, const GfxAabbTree* src, const int children_index_delta)
				{
					std::memcpy(&dst->bounds, &src->bounds, sizeof(float[2][3]));
					dst->startSurfIndex = src->startSurfIndex;
					dst->surfaceCount = src->surfaceCount;
					dst->smodelIndexCount = src->smodelIndexCount;
					dst->smodelIndexes = src->smodelIndexes;
					dst->childCount = src->childCount;
					const int children_index = src->childrenOffset / static_cast<int>(sizeof(zonetool::h1::GfxAabbTree)) + children_index_delta;
					dst->childrenOffset = children_index * static_cast<int>(sizeof(zonetool::iw7::GfxAabbTree));
				};

				new_asset->draw.transientZones[0]->cellCount = new_asset->dpvsPlanes.cellCount;
				new_asset->draw.transientZones[0]->aabbTreeCounts = allocator.allocate_array<zonetool::iw7::GfxCellTreeCount>(new_asset->dpvsPlanes.cellCount);
				new_asset->draw.transientZones[0]->aabbTrees = allocator.allocate_array<zonetool::iw7::GfxCellTree>(new_asset->dpvsPlanes.cellCount);
				if (merge_cells)
				{
					std::vector<int> cell_roots;
					int node_count = 1;
					for (int i = 0; i < source_cell_count; i++)
					{
						if (asset->aabbTreeCounts[i].aabbTreeCount > 0)
						{
							cell_roots.push_back(i);
							node_count += asset->aabbTreeCounts[i].aabbTreeCount;
						}
					}

					auto* tree = allocator.allocate_array<zonetool::iw7::GfxAabbTree>(node_count);
					auto& root = tree[0];
					float lows[3]{FLT_MAX, FLT_MAX, FLT_MAX};
					float highs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					unsigned int surface_begin = UINT_MAX;
					unsigned int surface_end = 0;
					std::vector<unsigned short> root_models;

					const int child_slots = static_cast<int>(cell_roots.size());
					int next_node = 1 + child_slots;
					for (int slot = 0; slot < child_slots; slot++)
					{
						const int cell = cell_roots[slot];
						const auto* nodes = asset->aabbTrees[cell].aabbTree;
						const int count = asset->aabbTreeCounts[cell].aabbTreeCount;

						const int root_slot = 1 + slot;
						convert_aabb_node(&tree[root_slot], &nodes[0], next_node - 1 - root_slot);
						for (int j = 1; j < count; j++)
						{
							convert_aabb_node(&tree[next_node + j - 1], &nodes[j], 0);
						}
						next_node += count - 1;

						expand_bounds(lows, highs, nodes[0].bounds);
						if (nodes[0].surfaceCount)
						{
							surface_begin = std::min<unsigned int>(surface_begin, nodes[0].startSurfIndex);
							surface_end = std::max<unsigned int>(surface_end, nodes[0].startSurfIndex + nodes[0].surfaceCount);
						}
						if (nodes[0].smodelIndexes && nodes[0].smodelIndexCount)
						{
							root_models.insert(root_models.end(), nodes[0].smodelIndexes, nodes[0].smodelIndexes + nodes[0].smodelIndexCount);
						}
					}

					for (int k = 0; k < 3; k++)
					{
						root.bounds.midPoint[k] = (lows[k] + highs[k]) * 0.5f;
						root.bounds.halfSize[k] = (highs[k] - lows[k]) * 0.5f;
					}
					root.childCount = static_cast<unsigned short>(child_slots);
					root.childrenOffset = static_cast<int>(sizeof(zonetool::iw7::GfxAabbTree));
					if (surface_begin < surface_end)
					{
						root.startSurfIndex = surface_begin;
						root.surfaceCount = static_cast<unsigned short>(surface_end - surface_begin);
					}
					root.smodelIndexCount = static_cast<unsigned short>(root_models.size());
					if (!root_models.empty())
					{
						root.smodelIndexes = allocator.allocate_array<unsigned short>(root_models.size());
						std::memcpy(root.smodelIndexes, root_models.data(), sizeof(unsigned short) * root_models.size());
					}

					new_asset->draw.transientZones[0]->aabbTreeCounts[0].aabbTreeCount = node_count;
					new_asset->draw.transientZones[0]->aabbTrees[0].aabbTree = tree;
					ZONETOOL_INFO("GfxWorld \"%s\": merged %d H1 DPVS cells into 1 IW7 cell (%d AABB nodes)", asset->name, source_cell_count, node_count);
				}
				else
				{
					for (int i = 0; i < source_cell_count; i++)
					{
						new_asset->draw.transientZones[0]->aabbTreeCounts[i].aabbTreeCount = asset->aabbTreeCounts[i].aabbTreeCount;
						new_asset->draw.transientZones[0]->aabbTrees[i].aabbTree = allocator.allocate_array<zonetool::iw7::GfxAabbTree>(asset->aabbTreeCounts[i].aabbTreeCount);
						for (int j = 0; j < asset->aabbTreeCounts[i].aabbTreeCount; j++)
						{
							convert_aabb_node(&new_asset->draw.transientZones[0]->aabbTrees[i].aabbTree[j], &asset->aabbTrees[i].aabbTree[j], 0);
						}
					}
				}

				new_asset->draw.indexCount = asset->draw.indexCount;
				new_asset->draw.indices = asset->draw.indices;

				new_asset->draw.volumetrics.volumetricCount = 0;
				new_asset->draw.volumetrics.volumetrics = nullptr;
				constexpr int unk_values[] = {0, 0, 5, 5, 6, 32, 32, 64, 0};
				memcpy(new_asset->lightGrid.unk, unk_values, sizeof(unk_values));
				COPY_VALUE(lightGrid.tableVersion);
				COPY_VALUE(lightGrid.paletteVersion);
				COPY_VALUE(lightGrid.rangeExponent8BitsEncoding);
				COPY_VALUE(lightGrid.rangeExponent12BitsEncoding);
				COPY_VALUE(lightGrid.rangeExponent16BitsEncoding);
				COPY_VALUE(lightGrid.stageCount);
				COPY_VALUE(lightGrid.stageLightingContrastGain);
				COPY_VALUE(lightGrid.paletteEntryCount);
				COPY_VALUE(lightGrid.paletteEntryAddress);
				COPY_VALUE(lightGrid.paletteBitstreamSize);
				COPY_VALUE(lightGrid.paletteBitstream);
				for (unsigned int j = 0; j < 56; j++)
				{
					auto& rgb = asset->lightGrid.skyLightGridColors.rgb[j];
					auto& dest_rgb = new_asset->lightGrid.skyLightGridColors.rgb[j];
					dest_rgb[0] = half_float::half_to_float(rgb[0]);
					dest_rgb[1] = half_float::half_to_float(rgb[1]);
					dest_rgb[2] = half_float::half_to_float(rgb[2]);
				}
				for (unsigned int j = 0; j < 56; j++)
				{
					auto& rgb = asset->lightGrid.defaultLightGridColors.rgb[j];
					auto& dest_rgb = new_asset->lightGrid.defaultLightGridColors.rgb[j];
					dest_rgb[0] = half_float::half_to_float(rgb[0]);
					dest_rgb[1] = half_float::half_to_float(rgb[1]);
					dest_rgb[2] = half_float::half_to_float(rgb[2]);
				}
				new_asset->lightGrid.tree.maxDepth = asset->lightGrid.tree[0].maxDepth;
				new_asset->lightGrid.tree.nodeCount = asset->lightGrid.tree[0].nodeCount;
				new_asset->lightGrid.tree.leafCount = asset->lightGrid.tree[0].leafCount;
				memcpy(&new_asset->lightGrid.tree.coordMinGridSpace, &asset->lightGrid.tree[0].coordMinGridSpace, sizeof(int[3]));
				memcpy(&new_asset->lightGrid.tree.coordMaxGridSpace, &asset->lightGrid.tree[0].coordMaxGridSpace, sizeof(int[3]));
				memcpy(&new_asset->lightGrid.tree.coordHalfSizeGridSpace, &asset->lightGrid.tree[0].coordHalfSizeGridSpace, sizeof(int[3]));
				new_asset->lightGrid.tree.defaultColorIndexBitCount = asset->lightGrid.tree[0].defaultColorIndexBitCount;
				new_asset->lightGrid.tree.defaultLightIndexBitCount = asset->lightGrid.tree[0].defaultLightIndexBitCount;
				new_asset->lightGrid.tree.p_nodeTable = asset->lightGrid.tree[0].p_nodeTable;
				new_asset->lightGrid.tree.leafTableSize = asset->lightGrid.tree[0].leafTableSize;
				new_asset->lightGrid.tree.p_leafTable = asset->lightGrid.tree[0].p_leafTable;

				memset(&new_asset->lightGrid.probeData, 0, sizeof(zonetool::iw7::GfxLightGridProbeData));
				new_asset->voxelTreeCount = 0;
				new_asset->voxelTree = nullptr;

				new_asset->frustumLights = nullptr;
				new_asset->lightViewFrustums = nullptr;

				new_asset->heightfieldCount = 0;
				new_asset->heightfields = nullptr;

				new_asset->lightLists = {};
				
				COPY_VALUE(modelCount);
				new_asset->models = allocator.allocate_array<zonetool::iw7::GfxBrushModel>(asset->modelCount);
				for (int i = 0; i < asset->modelCount; i++)
				{
					COPY_ARR(models[i].bounds);
					COPY_VALUE(models[i].radius);
					COPY_VALUE(models[i].startSurfIndex);
					COPY_VALUE(models[i].surfaceCount);
				}

				std::memcpy(&new_asset->bounds, &asset->bounds, sizeof(Bounds));

				COPY_VALUE(checksum);
				COPY_VALUE(materialMemoryCount);
				REINTERPRET_CAST_SAFE(materialMemory);
				COPY_VALUE_CAST(sun);
				COPY_ARR(outdoorLookupMatrix);
				COPY_ASSET(outdoorImage);
				new_asset->dustMaterial = nullptr;
				new_asset->materialLod0SizeThreshold = 0.5f;

				new_asset->shadowGeomOptimized = nullptr;
				REINTERPRET_CAST_SAFE(lightRegion);

				new_asset->lightAABB = {};

				// dpvs
				{
					COPY_VALUE(dpvs.smodelCount);
					COPY_VALUE(dpvs.staticSurfaceCount);
					COPY_VALUE(dpvs.litOpaqueSurfsBegin);
					COPY_VALUE(dpvs.litOpaqueSurfsEnd);
					COPY_VALUE(dpvs.litDecalSurfsBegin);
					COPY_VALUE(dpvs.litDecalSurfsEnd);
					COPY_VALUE(dpvs.litTransSurfsBegin);
					COPY_VALUE(dpvs.litTransSurfsEnd);
					COPY_VALUE(dpvs.emissiveSurfsBegin);
					COPY_VALUE(dpvs.emissiveSurfsEnd);
					new_asset->dpvs.smodelVisDataCount = (new_asset->dpvs.smodelCount + 0x1F) >> 5;
					new_asset->dpvs.surfaceVisDataCount = (new_asset->surfaceCount + 0x1F) >> 5;
					new_asset->dpvs.primaryLightVisDataCount = (new_asset->primaryLightCount + 0x1F) >> 5;
					new_asset->dpvs.reflectionProbeVisDataCount = (new_asset->draw.reflectionProbeData.reflectionProbeInstanceCount + 0x1F) >> 5;
					new_asset->dpvs.volumetricVisDataCount = (new_asset->draw.volumetrics.volumetricCount + 0x1F) >> 5;
					new_asset->dpvs.decalVisDataCount = (new_asset->draw.decalVolumeCollectionCount + 0x1F) >> 5;
					new_asset->dpvs.lodData = allocator.allocate_array<unsigned int>(asset->dpvs.smodelCount + 1);
					for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
					{
						new_asset->dpvs.lodData[i + 1] = i;
					}
					REINTERPRET_CAST_SAFE(dpvs.sortedSurfIndex);
					REINTERPRET_CAST_SAFE(dpvs.smodelInsts);

					const auto sun_light_count = std::min<unsigned int>(new_asset->lastSunPrimaryLightIndex, 5);
					const auto sun_light_mask = static_cast<unsigned char>((1 << sun_light_count) - 1);

					new_asset->dpvs.surfaces = allocator.allocate_array<zonetool::iw7::GfxSurface>(asset->surfaceCount);
					for (unsigned int i = 0; i < asset->surfaceCount; i++)
					{
						COPY_VALUE(dpvs.surfaces[i].tris.vertexLayerData);
						COPY_VALUE(dpvs.surfaces[i].tris.firstVertex);
						COPY_VALUE(dpvs.surfaces[i].tris.maxEdgeLength);
						COPY_VALUE(dpvs.surfaces[i].tris.vertexCount);
						COPY_VALUE(dpvs.surfaces[i].tris.triCount);
						COPY_VALUE(dpvs.surfaces[i].tris.baseIndex);
						new_asset->dpvs.surfaces[i].material = reinterpret_cast<zonetool::iw7::Material*>(asset->dpvs.surfaces[i].material);
						const auto lm_idx = asset->dpvs.surfaces[i].laf.fields.lightmapIndex;
						new_asset->dpvs.surfaces[i].lightmapIndex = lm_idx == 0x1F || !uses_lightmap(asset->dpvs.surfaces[i].material)
							? static_cast<unsigned char>(nolm_index) : lm_idx;
						new_asset->dpvs.surfaces[i].flags = (asset->dpvs.surfaces[i].laf.fields.flags & 1)
							? static_cast<unsigned char>(1 | (sun_light_mask << 3))
							: 0;

						new_asset->dpvs.surfaces[i].unk1 = 0;
						new_asset->dpvs.surfaces[i].unk2 = 0;
						new_asset->dpvs.surfaces[i].unk3 = 0;
						new_asset->dpvs.surfaces[i].unk4 = 0;

						new_asset->dpvs.surfaces[i].transientZone = 0;
					}

					{
						struct h1_vld_fmt
						{
							std::uint8_t stride;
							std::uint8_t uv_count;
							std::uint8_t rot_count;
						};

						static constexpr h1_vld_fmt h1_vld_formats[234] =
						{
							{  0,0,0}, {  8,1,0}, { 12,1,0}, { 16,1,0}, { 12,1,1}, { 16,1,1}, { 20,1,1}, { 16,2,0},
							{ 20,2,0}, { 24,2,0}, { 28,2,0}, { 20,2,1}, { 24,2,1}, { 28,2,1}, { 32,2,1}, { 24,2,2},
							{ 28,2,2}, { 32,2,2}, { 36,2,2}, { 24,3,0}, { 28,3,0}, { 32,3,0}, { 36,3,0}, { 40,3,0},
							{ 28,3,1}, { 32,3,1}, { 36,3,1}, { 40,3,1}, { 44,3,1}, { 32,3,2}, { 36,3,2}, { 40,3,2},
							{ 44,3,2}, { 48,3,2}, { 36,3,3}, { 40,3,3}, { 44,3,3}, { 48,3,3}, { 52,3,3}, { 36,4,0},
							{ 40,4,0}, { 44,4,0}, { 48,4,0}, { 52,4,0}, { 60,4,0}, { 40,4,1}, { 44,4,1}, { 48,4,1},
							{ 52,4,1}, { 56,4,1}, { 64,4,1}, { 44,4,2}, { 48,4,2}, { 52,4,2}, { 56,4,2}, { 60,4,2},
							{ 68,4,2}, { 48,4,3}, { 52,4,3}, { 56,4,3}, { 60,4,3}, { 64,4,3}, { 72,4,3}, { 52,4,4},
							{ 56,4,4}, { 60,4,4}, { 64,4,4}, { 68,4,4}, { 76,4,4}, { 44,5,0}, { 48,5,0}, { 52,5,0},
							{ 56,5,0}, { 60,5,0}, { 68,5,0}, { 72,5,0}, { 48,5,1}, { 52,5,1}, { 56,5,1}, { 60,5,1},
							{ 64,5,1}, { 72,5,1}, { 76,5,1}, { 52,5,2}, { 56,5,2}, { 60,5,2}, { 64,5,2}, { 68,5,2},
							{ 76,5,2}, { 80,5,2}, { 56,5,3}, { 60,5,3}, { 64,5,3}, { 68,5,3}, { 72,5,3}, { 80,5,3},
							{ 84,5,3}, { 60,5,4}, { 64,5,4}, { 68,5,4}, { 72,5,4}, { 76,5,4}, { 84,5,4}, { 88,5,4},
							{ 52,6,0}, { 56,6,0}, { 60,6,0}, { 64,6,0}, { 68,6,0}, { 76,6,0}, { 80,6,0}, { 84,6,0},
							{ 56,6,1}, { 60,6,1}, { 64,6,1}, { 68,6,1}, { 72,6,1}, { 80,6,1}, { 84,6,1}, { 88,6,1},
							{ 60,6,2}, { 64,6,2}, { 68,6,2}, { 72,6,2}, { 76,6,2}, { 84,6,2}, { 88,6,2}, { 92,6,2},
							{ 64,6,3}, { 68,6,3}, { 72,6,3}, { 76,6,3}, { 80,6,3}, { 88,6,3}, { 92,6,3}, { 96,6,3},
							{ 68,6,4}, { 72,6,4}, { 76,6,4}, { 80,6,4}, { 84,6,4}, { 92,6,4}, { 96,6,4}, {100,6,4},
							{ 60,7,0}, { 64,7,0}, { 68,7,0}, { 72,7,0}, { 76,7,0}, { 84,7,0}, { 88,7,0}, { 92,7,0},
							{ 96,7,0}, { 64,7,1}, { 68,7,1}, { 72,7,1}, { 76,7,1}, { 80,7,1}, { 88,7,1}, { 92,7,1},
							{ 96,7,1}, {100,7,1}, { 68,7,2}, { 72,7,2}, { 76,7,2}, { 80,7,2}, { 84,7,2}, { 92,7,2},
							{ 96,7,2}, {100,7,2}, {104,7,2}, { 72,7,3}, { 76,7,3}, { 80,7,3}, { 84,7,3}, { 88,7,3},
							{ 96,7,3}, {100,7,3}, {104,7,3}, {108,7,3}, { 76,7,4}, { 80,7,4}, { 84,7,4}, { 88,7,4},
							{ 92,7,4}, {100,7,4}, {104,7,4}, {108,7,4}, {112,7,4}, { 68,8,0}, { 72,8,0}, { 76,8,0},
							{ 80,8,0}, { 84,8,0}, { 92,8,0}, { 96,8,0}, {100,8,0}, {104,8,0}, { 72,8,1}, { 76,8,1},
							{ 80,8,1}, { 84,8,1}, { 88,8,1}, { 96,8,1}, {100,8,1}, {104,8,1}, {108,8,1}, { 76,8,2},
							{ 80,8,2}, { 84,8,2}, { 88,8,2}, { 92,8,2}, {100,8,2}, {104,8,2}, {108,8,2}, {112,8,2},
							{ 80,8,3}, { 84,8,3}, { 88,8,3}, { 92,8,3}, { 96,8,3}, {104,8,3}, {108,8,3}, {112,8,3},
							{116,8,3}, { 84,8,4}, { 88,8,4}, { 92,8,4}, { 96,8,4}, {100,8,4}, {108,8,4}, {112,8,4},
							{116,8,4}, {120,8,4},
						};

						std::vector<std::uint8_t> new_vld;
						std::unordered_map<std::uint64_t, unsigned int> vld_cache;
						unsigned int layered_surfs = 0;
						unsigned int warn_surfs = 0;

						for (unsigned int i = 0; i < asset->surfaceCount; i++)
						{
							const auto* src_mat = asset->dpvs.surfaces[i].material;
							const auto info = material::get_layered_world_vld_info(src_mat);
							if (!info)
							{
								new_asset->dpvs.surfaces[i].tris.vertexLayerData = 0;
								continue;
							}

							const auto* ts = src_mat->techniqueSet;
							auto fmt_idx = ts ? ts->worldVertFormat : 0;
							if (fmt_idx == 0 && ts && ts->name)
							{
								if (const auto* full_ts = db_find_x_asset_header_safe(ASSET_TYPE_TECHNIQUE_SET, ts->name).techniqueSet)
								{
									fmt_idx = full_ts->worldVertFormat;
								}
							}

							if (fmt_idx <= 0 || fmt_idx >= 234 || !asset->draw.vld.data)
							{
								new_asset->dpvs.surfaces[i].tris.vertexLayerData = 0;
								warn_surfs++;
								continue;
							}

							const auto& h1_fmt = h1_vld_formats[fmt_idx];
							const auto vert_count = asset->dpvs.surfaces[i].tris.vertexCount;
							const auto src_off = asset->dpvs.surfaces[i].tris.vertexLayerData;
							if (src_off + static_cast<std::size_t>(vert_count) * h1_fmt.stride > asset->draw.vertexLayerDataSize)
							{
								new_asset->dpvs.surfaces[i].tris.vertexLayerData = 0;
								warn_surfs++;
								continue;
							}

							const std::uint8_t iw7_uv_count = info->layer_count - 1;
							const std::uint8_t iw7_rot_count = info->normal_count > 1 ? (info->normal_count - 1) : 0;
							const std::uint64_t cache_key = (static_cast<std::uint64_t>(src_off) << 32)
								| (static_cast<std::uint64_t>(vert_count & 0xFFFF) << 16)
								| (static_cast<std::uint64_t>(h1_fmt.stride) << 8)
								| (static_cast<std::uint64_t>(iw7_uv_count) << 4)
								| static_cast<std::uint64_t>(iw7_rot_count);
							if (const auto cached = vld_cache.find(cache_key); cached != vld_cache.end())
							{
								new_asset->dpvs.surfaces[i].tris.vertexLayerData = cached->second;
								layered_surfs++;
								continue;
							}

							const std::size_t iw7_stride = iw7_uv_count * 8u + iw7_rot_count * 4u;
							const auto new_off = static_cast<unsigned int>(new_vld.size());
							new_vld.resize(new_off + static_cast<std::size_t>(vert_count) * iw7_stride);

							for (unsigned int v = 0; v < vert_count; v++)
							{
								const auto* src = asset->draw.vld.data + src_off + static_cast<std::size_t>(v) * h1_fmt.stride;
								auto* dst = new_vld.data() + new_off + static_cast<std::size_t>(v) * iw7_stride;

								for (std::uint8_t u = 0; u < iw7_uv_count; u++)
								{
									if (u < h1_fmt.uv_count)
									{
										std::memcpy(dst + u * 8u, src + u * 8u, 8u);
									}
									else
									{
										std::memset(dst + u * 8u, 0, 8u);
									}
								}

								for (std::uint8_t r = 0; r < iw7_rot_count; r++)
								{
									std::uint32_t rot = 0xFE7F7FFEu;
									if (r < h1_fmt.rot_count)
									{
										std::memcpy(&rot, src + h1_fmt.uv_count * 8u + r * 4u, 4u);
									}
									std::memcpy(dst + iw7_uv_count * 8u + r * 4u, &rot, 4u);
								}
							}

							vld_cache.emplace(cache_key, new_off);
							new_asset->dpvs.surfaces[i].tris.vertexLayerData = new_off;
							layered_surfs++;
						}

						if (!new_vld.empty())
						{
							new_asset->draw.transientZones[0]->vertexLayerDataSize = static_cast<unsigned int>(new_vld.size());
							new_asset->draw.transientZones[0]->vld.data = allocator.allocate_array<std::uint8_t>(new_vld.size());
							std::memcpy(new_asset->draw.transientZones[0]->vld.data, new_vld.data(), new_vld.size());
						}

						ZONETOOL_INFO("Repacked vertex layer data: %u -> %u bytes (%u layered surfaces, %u skipped)",
							asset->draw.vertexLayerDataSize, new_asset->draw.transientZones[0]->vertexLayerDataSize, layered_surfs, warn_surfs);
					}

					new_asset->dpvs.surfacesBounds = allocator.allocate_array<zonetool::iw7::GfxSurfaceBounds>(asset->surfaceCount);
					for (unsigned int i = 0; i < asset->surfaceCount; i++)
					{
						COPY_ARR(dpvs.surfacesBounds[i].bounds);
					}

					bool any_h1_sun_shadow_flags = false;
					for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
					{
						if (asset->dpvs.smodelDrawInsts[i].sunShadowFlags != 0)
						{
							any_h1_sun_shadow_flags = true;
							break;
						}
					}

					unsigned int sm_anim_verts = 0, sm_no_shadow = 0, sm_sun_shadow_count = 0, sm_emissive_rigid = 0, sm_lmap = 0, sm_vlit = 0;
					new_asset->dpvs.smodelDrawInsts = allocator.allocate_array<zonetool::iw7::GfxStaticModelDrawInst>(asset->dpvs.smodelCount);
					for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
					{
						COPY_VALUE_CAST(dpvs.smodelDrawInsts[i].placement);

						new_asset->dpvs.smodelDrawInsts[i].model = 
							reinterpret_cast<zonetool::iw7::XModel*>(asset->dpvs.smodelDrawInsts[i].model);

						auto& src_draw_inst = asset->dpvs.smodelDrawInsts[i];
						auto sm_flags = static_cast<unsigned short>(src_draw_inst.flags & ~(
							zonetool::iw7::STATIC_MODEL_FLAG_GROUND_LIGHTING |
							zonetool::iw7::STATIC_MODEL_FLAG_VERTEXLIT_LIGHTING |
							zonetool::iw7::STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING |
							zonetool::iw7::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING));

						const auto* src_lighting = asset->dpvs.smodelLightingInsts ? &asset->dpvs.smodelLightingInsts[i] : nullptr;
						const bool has_valid_lmap = src_lighting
							&& (src_draw_inst.flags & zonetool::h1::STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING) != 0
							&& src_lighting->modelLightmapInfo.lightmapIndex < static_cast<unsigned int>(std::max(asset->draw.lightmapCount, 0))
							&& has_lightmapped_surface(src_draw_inst.model);
						const bool use_lmap = has_valid_lmap && is_lightmapped_model(src_draw_inst.model);
						const bool use_vlit = !use_lmap && src_lighting
							&& (src_draw_inst.flags & zonetool::h1::STATIC_MODEL_FLAG_VERTEXLIT_LIGHTING) != 0
							&& src_lighting->vertexLightingInfo.numLightingValues > 0
							&& src_lighting->vertexLightingInfo.lightingValues != nullptr
							&& is_vertexlit_model(src_draw_inst.model);

						new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.offset[0] = 0.0f;
						new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.offset[1] = 0.0f;
						new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.scale[0] = 1.0f;
						new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.scale[1] = 1.0f;
						new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.lightmapIndex = nolm_index;
						new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.numLightingValues = 0;
						new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.lightingValues = nullptr;

						if (has_valid_lmap)
						{
							new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.offset[0] = src_lighting->modelLightmapInfo.offset[0];
							new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.offset[1] = src_lighting->modelLightmapInfo.offset[1];
							new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.scale[0] = src_lighting->modelLightmapInfo.scale[0];
							new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.scale[1] = src_lighting->modelLightmapInfo.scale[1];
							new_asset->dpvs.smodelDrawInsts[i].modelLightmapInfo.lightmapIndex = static_cast<int>(src_lighting->modelLightmapInfo.lightmapIndex);
						}

						if (use_lmap)
						{
							sm_flags |= zonetool::iw7::STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING;
							sm_lmap++;
						}
						else if (use_vlit)
						{
							static_assert(sizeof(zonetool::iw7::GfxStaticModelVertexLighting) == sizeof(zonetool::h1::GfxStaticModelVertexLighting));
							const auto vtx_count = src_lighting->vertexLightingInfo.numLightingValues;
							new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.numLightingValues = vtx_count;
							new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.lightingValues =
								allocator.allocate_array<zonetool::iw7::GfxStaticModelVertexLighting>(vtx_count);
							std::memcpy(new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.lightingValues,
								src_lighting->vertexLightingInfo.lightingValues,
								sizeof(zonetool::iw7::GfxStaticModelVertexLighting) * vtx_count);
							sm_flags |= zonetool::iw7::STATIC_MODEL_FLAG_VERTEXLIT_LIGHTING;
							sm_vlit++;
						}
						else
						{
							sm_flags |= zonetool::iw7::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
							if (src_draw_inst.model && has_emissive_material(src_draw_inst.model))
							{
								const auto vtx_count = get_model_vertex_count(src_draw_inst.model);
								if (vtx_count > 0)
								{
									new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.numLightingValues = vtx_count;
									new_asset->dpvs.smodelDrawInsts[i].vertexLightingInfo.lightingValues =
										allocator.allocate_array<zonetool::iw7::GfxStaticModelVertexLighting>(vtx_count);
									sm_emissive_rigid++;
								}
							}
						}

						new_asset->dpvs.smodelDrawInsts[i].lightingHandle = asset->dpvs.smodelDrawInsts[i].lightingHandle;
						auto cull_dist = asset->dpvs.smodelDrawInsts[i].cullDist;
						if (cull_dist > 0 && cull_dist < 16000)
						{
							cull_dist = 0;
						}
						new_asset->dpvs.smodelDrawInsts[i].cullDist = cull_dist;
						if (!src_draw_inst.model || !src_draw_inst.model->reactiveMotionTweaks)
						{
							sm_flags = static_cast<unsigned short>(sm_flags & ~zonetool::iw7::STATIC_MODEL_FLAG_REACTIVEMOTION);
						}
						const bool is_animated_verts = (sm_flags & zonetool::iw7::STATIC_MODEL_FLAG_REACTIVEMOTION) != 0
							|| (src_draw_inst.model && ((src_draw_inst.model->flags & XMODEL_FLAG_ANIMATED_VERTS) != 0 || has_flag_material(src_draw_inst.model)));
						if (is_animated_verts)
						{
							sm_flags |= zonetool::iw7::STATIC_MODEL_FLAG_ANIMATED_VERTS;
							sm_anim_verts++;
						}
						else
						{
							sm_flags = static_cast<unsigned short>(sm_flags & ~zonetool::iw7::STATIC_MODEL_FLAG_ANIMATED_VERTS);
						}
						if (sm_flags & zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW) sm_no_shadow++;
						new_asset->dpvs.smodelDrawInsts[i].flags = sm_flags;
						new_asset->dpvs.smodelDrawInsts[i].primaryLightEnvIndex = 0;
						new_asset->dpvs.smodelDrawInsts[i].reflectionProbeIndex = 0;
						new_asset->dpvs.smodelDrawInsts[i].firstMtlSkinIndex = asset->dpvs.smodelDrawInsts[i].firstMtlSkinIndex;
						const unsigned char sm_sun_shadow = (sm_flags & zonetool::iw7::STATIC_MODEL_FLAG_NO_CAST_SHADOW)
							? 0
							: (is_animated_verts
								? sun_light_mask
								: (any_h1_sun_shadow_flags ? static_cast<unsigned char>(src_draw_inst.sunShadowFlags & sun_light_mask) : sun_light_mask));
						if (sm_sun_shadow) sm_sun_shadow_count++;
						new_asset->dpvs.smodelDrawInsts[i].sunShadowFlags = sm_sun_shadow;
						new_asset->dpvs.smodelDrawInsts[i].firstProbe = 0;
						new_asset->dpvs.smodelDrawInsts[i].unk2 = 0;
						new_asset->dpvs.smodelDrawInsts[i].probeCount = 2;

						new_asset->dpvs.smodelDrawInsts[i].transientZone = 0;
					}
					ZONETOOL_INFO("smodelDrawInsts: %u total, %u lmap, %u vlit, %u anim/rm 0x800, %u no_cast_shadow, %u sun_shadow, %u emissive_rigid",
						asset->dpvs.smodelCount, sm_lmap, sm_vlit, sm_anim_verts, sm_no_shadow, sm_sun_shadow_count, sm_emissive_rigid);

					//REINTERPRET_CAST_SAFE(dpvs.surfaceMaterials);
					REINTERPRET_CAST_SAFE(dpvs.surfaceCastsSunShadow);
					new_asset->dpvs.sunShadowOptCount = sun_light_count;
					new_asset->dpvs.sunSurfVisDataCount = (new_asset->dpvs.surfaceVisDataCount + 31) & ~31u;
					REINTERPRET_CAST_SAFE(dpvs.surfaceCastsSunShadowOpt);
					new_asset->dpvs.sortedSmodelIndices = allocator.allocate_array<unsigned short>(asset->dpvs.smodelCount);
					for (unsigned int i = 0; i < asset->dpvs.smodelCount; i++)
					{
						new_asset->dpvs.sortedSmodelIndices[i] = static_cast<unsigned short>(i);
					}
					//REINTERPRET_CAST_SAFE(dpvs.constantBuffers);
					COPY_VALUE(dpvs.usageCount);
				}

				convert_probe_volume_h1(asset, new_asset, allocator);

				COPY_ARR(dpvsDyn.dynEntClientWordCount);
				COPY_ARR(dpvsDyn.dynEntClientCount);
				//COPY_ARR(dpvsDyn.dynEntCellBits);

				new_asset->dpvsDyn.dynEntClientCount[0] += 64; // reserve_dynents
				new_asset->dpvsDyn.dynEntClientWordCount[0] += 2; // reserve_dynents ( 64 >> 5 )

				new_asset->dpvsDyn.dynEntCellBits[0] = allocator.allocate_array<unsigned int>(new_asset->dpvsDyn.dynEntClientCount[0] * new_asset->dpvsPlanes.cellCount); // runtime
				new_asset->dpvsDyn.dynEntCellBits[1] = allocator.allocate_array<unsigned int>(new_asset->dpvsDyn.dynEntClientCount[1] * new_asset->dpvsPlanes.cellCount); // runtime

				// 0 - 3 are valid.
				new_asset->dpvsDyn.dynEntVisData[0][0] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[0]); // runtime
				new_asset->dpvsDyn.dynEntVisData[0][1] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[0]); // runtime
				new_asset->dpvsDyn.dynEntVisData[0][2] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[0]); // runtime

				new_asset->dpvsDyn.dynEntVisData[1][0] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[1]); // runtime
				new_asset->dpvsDyn.dynEntVisData[1][1] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[1]); // runtime
				new_asset->dpvsDyn.dynEntVisData[1][2] = allocator.allocate_array<unsigned char>(32 * new_asset->dpvsDyn.dynEntClientWordCount[1]); // runtime

				COPY_VALUE(mapVtxChecksum);
				COPY_VALUE(heroOnlyLightCount);
				REINTERPRET_CAST_SAFE(heroOnlyLights);

				build_world_lights_h1(asset, new_asset, allocator);
				generate_umbra_tome_h1(asset, new_asset, allocator);

				new_asset->numUmbraGates2 = 0;
				new_asset->umbraGates2 = nullptr;
				new_asset->umbraTomeSize2 = 0;
				new_asset->umbraTomeData2 = nullptr;
				new_asset->umbraTomePtr2 = nullptr;
				new_asset->umbraUnkSize = 0;
				new_asset->umbraUnkData = nullptr;

				// umbra gates might not be needed?
				// generate umbra gates from cells
				//new_asset->numUmbraGates = new_asset->dpvsPlanes.cellCount;
				//new_asset->umbraGates = allocator.allocate_array<zonetool::iw7::UmbraGate>(new_asset->numUmbraGates);
				//for (auto i = 0; i < new_asset->numUmbraGates; i++)
				//{
				//	// just use the cell bounds for the gate bounds, not sure if this is correct but it should work
				//	memcpy(&new_asset->umbraGates[i].bounds, &asset->cells[i].bounds, sizeof(float[2][3]));
				//	new_asset->umbraGates[i].objID = i;
				//	new_asset->umbraGates[i].closeDistance = 0;
				//}

				// generate umbra tome
				//if (asset->umbraTomeData) // for old tome data we just need to add bounds
				//{
				//  // i think this is not correct yet, also it seems to work even though new data is garbage.
				//	constexpr auto extra_data_size = sizeof(zonetool::iw7::Umbra::ImpTome) - sizeof(zonetool::h1::Umbra::ImpTome);
				//	const auto* old_tome = reinterpret_cast<const zonetool::h1::Umbra::ImpTome*>(asset->umbraTomeData);
				//
				//	new_asset->umbraTomeSize = asset->umbraTomeSize + extra_data_size;
				//	new_asset->umbraTomeData = allocator.manual_allocate<char>(new_asset->umbraTomeSize);
				//
				//	auto* new_tome = reinterpret_cast<zonetool::iw7::Umbra::ImpTome*>(new_asset->umbraTomeData);
				//
				//	// copy old data
				//	memcpy(new_asset->umbraTomeData, asset->umbraTomeData, sizeof(zonetool::h1::Umbra::ImpTome));
				//	memcpy(new_asset->umbraTomeData + sizeof(zonetool::iw7::Umbra::ImpTome), 
				//		asset->umbraTomeData + sizeof(zonetool::h1::Umbra::ImpTome), 
				//		asset->umbraTomeSize - sizeof(zonetool::h1::Umbra::ImpTome));
				//
				//	// add new data
				//	new_tome->m_boundsMin.x = new_asset->bounds.midPoint[0] - new_asset->bounds.halfSize[0];
				//	new_tome->m_boundsMin.y = new_asset->bounds.midPoint[1] - new_asset->bounds.halfSize[1];
				//	new_tome->m_boundsMin.z = new_asset->bounds.midPoint[2] - new_asset->bounds.halfSize[2];
				//	new_tome->m_boundsMax.x = new_asset->bounds.midPoint[0] + new_asset->bounds.halfSize[0];
				//	new_tome->m_boundsMax.y = new_asset->bounds.midPoint[1] + new_asset->bounds.halfSize[1];
				//	new_tome->m_boundsMax.z = new_asset->bounds.midPoint[2] + new_asset->bounds.halfSize[2];
				//
				//	new_tome->m_clusterCoordScale = 8.0f;
				//
				//	// fix offsets in tome data
				//	auto fix_offset = [&](std::uint32_t& offset)
				//	{
				//		if (offset > sizeof(zonetool::h1::Umbra::ImpTome))
				//			offset += extra_data_size;
				//	};
				//	fix_offset(new_tome->m_tileTree.m_treeData.m_offset);
				//	fix_offset(new_tome->m_tileTree.m_map.m_offset);
				//	fix_offset(new_tome->m_tileTree.m_splitValues.m_offset);
				//	fix_offset(new_tome->m_objBounds.m_offset);
				//	fix_offset(new_tome->m_objDistances.m_offset);
				//	fix_offset(new_tome->m_userIDStarts.m_offset);
				//	fix_offset(new_tome->m_userIDs.m_offset);
				//	fix_offset(new_tome->m_objectLists.m_offset);
				//	fix_offset(new_tome->m_clusterLists.m_offset);
				//	fix_offset(new_tome->m_gateIndexMap.m_offset);
				//	fix_offset(new_tome->m_gateVertices.m_offset);
				//	fix_offset(new_tome->m_gateIndices.m_offset);
				//	fix_offset(new_tome->m_clusters.m_offset);
				//	fix_offset(new_tome->m_clusterPortals.m_offset);
				//	fix_offset(new_tome->m_cellStarts.m_offset);
				//	fix_offset(new_tome->m_slotPaths.m_offset);
				//	fix_offset(new_tome->m_tileLodLevels.m_offset);
				//	fix_offset(new_tome->m_tiles.m_offset);
				//	fix_offset(new_tome->m_tileMatchingData.m_offset);
				//	fix_offset(new_tome->m_matchingTrees.m_offset);
				//	fix_offset(new_tome->m_tomeClusterStarts.m_offset);
				//	fix_offset(new_tome->m_tomeClusterPortalStarts.m_offset);
				//	fix_offset(new_tome->m_objectDepthmaps.m_offset);
				//	fix_offset(new_tome->m_depthmapFaces.m_offset);
				//	fix_offset(new_tome->m_depthmapPalettes.m_offset);
				//	fix_offset(new_tome->m_tilePortalExpands.m_offset);
				//
				//	auto fix_tree = [&](auto&& self, std::uint32_t offset) -> void
				//	{
				//		auto* tree = reinterpret_cast<zonetool::iw7::Umbra::ImpTile*>(new_asset->umbraTomeData + offset);
				//
				//		fix_offset(tree->m_viewTree.m_treeData.m_offset);
				//		fix_offset(tree->m_viewTree.m_map.m_offset);
				//		fix_offset(tree->m_viewTree.m_splitValues.m_offset);
				//		fix_offset(tree->m_cells.m_offset);
				//		fix_offset(tree->m_portals.m_offset);
				//		fix_offset(tree->m_cellIndices.m_offset);
				//		fix_offset(tree->u_.bsp.m_planesOffset); // let's hope coord system isn't used...
				//
				//		if (tree->m_viewTree.m_treeData.m_offset)
				//			self(self, tree->m_viewTree.m_treeData.m_offset);
				//	};
				//	if (new_tome->m_tileTree.m_treeData.m_offset)
				//		fix_tree(fix_tree, new_tome->m_tileTree.m_treeData.m_offset);
				//
				//	// update data
				//	new_tome->m_size = new_asset->umbraTomeSize;
				//	new_tome->m_crc32 = crc32Hash(&new_tome->m_size, new_tome->m_size - 8);
				//	assert(old_tome->m_crc32 == crc32Hash(&old_tome->m_size, old_tome->m_size - 8));
				//}
				//else
				//{
				//	// Todo...
				//}

				// re-calculate values
				auto AlignUp = [](auto value, auto alignment)
				{
					return (value + (alignment - 1)) & ~(alignment - 1);
				};

				const auto lights = new_asset->primaryLightCount
					- new_asset->lastSunPrimaryLightIndex
					- new_asset->movingScriptablePrimaryLightCount
					- 1;

				new_asset->staticSpotOmniPrimaryLightCountAligned = AlignUp(lights, 32);

				new_asset->primaryLightMotionDetectBitsEntries = new_asset->staticSpotOmniPrimaryLightCountAligned >> 4;;
				new_asset->primaryLightMotionDetectBits = allocator.allocate_array<unsigned int>(new_asset->primaryLightMotionDetectBitsEntries); // runtime

				new_asset->entityMotionBitsEntries = 134; // idk (seems to always be 134)
				new_asset->entityMotionBits = allocator.allocate_array<unsigned int>(new_asset->entityMotionBitsEntries); // runtime

				new_asset->numPrimaryLightEntityShadowVisEntries = new_asset->staticSpotOmniPrimaryLightCountAligned * 0x86;
				new_asset->primaryLightEntityShadowVis = allocator.allocate_array<unsigned int>(new_asset->numPrimaryLightEntityShadowVisEntries); // runtime

				new_asset->dynEntMotionBitsEntries[0] =
					((new_asset->dpvsDyn.dynEntClientCount[0] + 31) >> 5) * 2;
				new_asset->dynEntMotionBits[0] = allocator.allocate_array<unsigned int>(new_asset->dynEntMotionBitsEntries[0]); // runtime
				new_asset->dynEntMotionBitsEntries[1] =
					((new_asset->dpvsDyn.dynEntClientCount[1] + 31) >> 5) * 2;
				new_asset->dynEntMotionBits[1] = allocator.allocate_array<unsigned int>(new_asset->dynEntMotionBitsEntries[1]); // runtime

				new_asset->numPrimaryLightDynEntShadowVisEntries[0] =
					(new_asset->staticSpotOmniPrimaryLightCountAligned * new_asset->dpvsDyn.dynEntClientCount[0]) >> 4;
				new_asset->primaryLightDynEntShadowVis[0] = allocator.allocate_array<unsigned int>(new_asset->numPrimaryLightDynEntShadowVisEntries[0]); // runtime
				new_asset->numPrimaryLightDynEntShadowVisEntries[1] =
					(new_asset->staticSpotOmniPrimaryLightCountAligned * new_asset->dpvsDyn.dynEntClientCount[1]) >> 4;
				new_asset->primaryLightDynEntShadowVis[1] = allocator.allocate_array<unsigned int>(new_asset->numPrimaryLightDynEntShadowVisEntries[1]); // runtime

				return new_asset;
			}

			void dump(GfxWorld* asset)
			{
				for (unsigned int i = 0; i < asset->dpvs.smodelCount && asset->dpvs.smodelDrawInsts; i++)
				{
					if (const auto* mdl = asset->dpvs.smodelDrawInsts[i].model; mdl && mdl->name)
					{
						particle_system::require_model(mdl->name);
					}
				}
				for (unsigned int i = 0; i < asset->surfaceCount && asset->dpvs.surfaces; i++)
				{
					if (const auto* mat = asset->dpvs.surfaces[i].material; mat && mat->name)
					{
						particle_system::require_material(mat->name);
					}
				}
				for (int i = 0; i < asset->materialMemoryCount && asset->materialMemory; i++)
				{
					if (const auto* mat = asset->materialMemory[i].material; mat && mat->name)
					{
						particle_system::require_material(mat->name);
					}
				}
				if (asset->sun.spriteMaterial && asset->sun.spriteMaterial->name)
				{
					particle_system::require_material(asset->sun.spriteMaterial->name);
				}
				if (asset->sun.flareMaterial && asset->sun.flareMaterial->name)
				{
					particle_system::require_material(asset->sun.flareMaterial->name);
				}
				for (int i = 0; i < asset->skyCount && asset->skies; i++)
				{
					if (asset->skies[i].skyImage && asset->skies[i].skyImage->name)
					{
						particle_system::require_image(asset->skies[i].skyImage->name);
					}
				}
				if (asset->outdoorImage && asset->outdoorImage->name)
				{
					particle_system::require_image(asset->outdoorImage->name);
				}

				utils::memory::allocator allocator;
				const auto converted_asset = convert(asset, allocator);
				zonetool::iw7::gfx_world::dump(converted_asset);

				if (converted_asset->draw.reflectionProbeData.reflectionProbeArrayImage)
				{
					zonetool::iw7::gfx_image::dump(converted_asset->draw.reflectionProbeData.reflectionProbeArrayImage);
				}
				zonetool::iw7::gfx_image::dump(converted_asset->draw.iesLookupTexture);

				for (int i = 0; i < asset->draw.lightmapCount; i++)
				{
					zonetool::iw7::gfx_light_map::dump(converted_asset->draw.lightMaps[i]);

					const auto& lightmap = asset->draw.lightmaps[i];
					if (auto* sec = convert_h1_lightmap_secondary(lightmap.secondary, utils::string::va("*lightmap%d_secondary", i), allocator))
					{
						zonetool::iw7::gfx_image::dump(sec);
					}
					if (auto* sec_unorm = convert_h1_lightmap_secondunorm(lightmap.secondary, utils::string::va("*lightmap%d_secondunorm", i), allocator))
					{
						zonetool::iw7::gfx_image::dump(sec_unorm);
					}
					else if (const auto size_source = lightmap.primary ? lightmap.primary : lightmap.secondary)
					{
						zonetool::iw7::gfx_image::dump(zonetool::iw7::level_builder::generate_lightmap_second_unorm(
							utils::string::va("*lightmap%d_secondunorm", i), size_source->width, size_source->height, allocator));
					}
				}

				{
					const int nolm_index = asset->draw.lightmapCount;
					zonetool::iw7::gfx_light_map::dump(converted_asset->draw.lightMaps[nolm_index]);

					constexpr unsigned short nolm_w = 64;
					constexpr unsigned short nolm_h = 64;

					// Primary: BC4_UNORM all 1.0 (full sun visibility)
					{
						const unsigned int bc4_size = (nolm_w / 4) * (nolm_h / 4) * 8;
						auto* pixels = allocator.allocate_array<unsigned char>(bc4_size);
						for (unsigned int b = 0; b < bc4_size; b += 8)
						{
							pixels[b + 0] = 0xFF;
							pixels[b + 1] = 0xFF;
						}
						auto* img = allocator.allocate<zonetool::iw7::GfxImage>();
						img->name = allocator.duplicate_string(utils::string::va("*lightmap%d_primary", nolm_index));
						img->imageFormat = DXGI_FORMAT_BC4_UNORM;
						img->flags = 0x3B;
						img->mapType = zonetool::iw7::MAPTYPE_2D;
						img->semantic = zonetool::iw7::TS_2D;
						img->category = zonetool::iw7::IMG_CATEGORY_LIGHTMAP;
						img->width = nolm_w;
						img->height = nolm_h;
						img->depth = 1;
						img->numElements = 1;
						img->levelCount = 1;
						img->streamed = false;
						img->dataLen1 = bc4_size;
						img->dataLen2 = bc4_size;
						img->pixelData = pixels;
						zonetool::iw7::gfx_image::dump(img);
					}

					// Secondary: BC6H_UF16 top half ambient (0.55, 0.55, 0.58), bottom half directional (1.8, 1.8, 1.9)
					{
						namespace builder = zonetool::iw7::level_builder;
						constexpr unsigned short sec_h = nolm_h * 2;
						const unsigned int bx = nolm_w / 4;
						const unsigned int by = sec_h / 4;
						const unsigned int bc6_size = bx * by * 16;
						auto* pixels = allocator.allocate_array<unsigned char>(bc6_size);
						float nolm_scale = 1.0f;
						if (asset->draw.lightmapCount > 0 && asset->draw.lightmaps && asset->draw.lightmaps[0].secondary
							&& asset->draw.lightmaps[0].secondary->pixelData
							&& asset->draw.lightmaps[0].secondary->imageFormat == DXGI_FORMAT_R16G16B16A16_FLOAT)
						{
							const auto* lm0 = asset->draw.lightmaps[0].secondary;
							const auto* src_h = reinterpret_cast<const std::uint16_t*>(lm0->pixelData);
							const std::size_t half_texels = static_cast<std::size_t>(lm0->width) * (lm0->height / 2);
							const std::size_t step = std::max<std::size_t>(1, half_texels / 8192);
							float max_top = 0.0f;
							double sum_top = 0.0;
							std::size_t nz_top = 0;
							for (std::size_t i = 0; i < half_texels; i += step)
							{
								const auto* p = src_h + i * 4;
								const float lum = (std::max(0.0f, half_float::half_to_float(p[0]))
									+ std::max(0.0f, half_float::half_to_float(p[1]))
									+ std::max(0.0f, half_float::half_to_float(p[2]))) / 3.0f;
								if (lum > 0.0f)
								{
									sum_top += lum;
									nz_top++;
									max_top = std::max(max_top, lum);
								}
							}
							if (nz_top > 0 && max_top < 0.05f)
							{
								const float mean_top = static_cast<float>(sum_top / static_cast<double>(nz_top));
								nolm_scale = std::clamp(mean_top / 0.55f, 0.0001f, 1.0f);
							}
						}
						std::uint16_t top_texels[16][3]{};
						std::uint16_t bot_texels[16][3]{};
						const std::uint16_t top_rgb[3] = {
							builder::bc6h_float_to_half(0.55f * nolm_scale),
							builder::bc6h_float_to_half(0.55f * nolm_scale),
							builder::bc6h_float_to_half(0.58f * nolm_scale)};
						const std::uint16_t bot_rgb[3] = {
							builder::bc6h_float_to_half(1.80f * nolm_scale),
							builder::bc6h_float_to_half(1.80f * nolm_scale),
							builder::bc6h_float_to_half(1.90f * nolm_scale)};
						for (int t = 0; t < 16; t++)
						{
							for (int c = 0; c < 3; c++)
							{
								top_texels[t][c] = top_rgb[c];
								bot_texels[t][c] = bot_rgb[c];
							}
						}
						unsigned char top_blk[16]{};
						unsigned char bot_blk[16]{};
						builder::bc6h_encode_block(top_texels, top_blk);
						builder::bc6h_encode_block(bot_texels, bot_blk);
						for (unsigned int y = 0; y < by; y++)
						{
							const auto* src_blk = (y < by / 2) ? top_blk : bot_blk;
							for (unsigned int x = 0; x < bx; x++)
							{
								std::memcpy(pixels + (y * bx + x) * 16, src_blk, 16);
							}
						}
						auto* img = allocator.allocate<zonetool::iw7::GfxImage>();
						img->name = allocator.duplicate_string(utils::string::va("*lightmap%d_secondary", nolm_index));
						img->imageFormat = DXGI_FORMAT_BC6H_UF16;
						img->flags = 0x3B;
						img->mapType = zonetool::iw7::MAPTYPE_2D;
						img->semantic = zonetool::iw7::TS_2D;
						img->category = zonetool::iw7::IMG_CATEGORY_LIGHTMAP;
						img->width = nolm_w;
						img->height = sec_h;
						img->depth = 1;
						img->numElements = 1;
						img->levelCount = 1;
						img->streamed = false;
						img->dataLen1 = bc6_size;
						img->dataLen2 = bc6_size;
						img->pixelData = pixels;
						zonetool::iw7::gfx_image::dump(img);
					}

					// Secondunorm: uniform up normal
					zonetool::iw7::gfx_image::dump(zonetool::iw7::level_builder::generate_lightmap_second_unorm(
						utils::string::va("*lightmap%d_secondunorm", nolm_index), nolm_w, nolm_h, allocator));
				}

				zonetool::iw7::gfx_world_tr::dump(converted_asset->draw.transientZones[0]);
			}
		}
	}
}
