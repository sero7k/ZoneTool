#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"
#include "streamed_data.hpp"

#include <formats/xpak.hpp>

namespace zonetool::iw9::converter::jup::comworld
{
	namespace
	{
		namespace target = zonetool::jup;

		void convert_light(const ComPrimaryLight& light, target::ComPrimaryLight& result)
		{
			static_assert(offsetof(target::ComPrimaryLight, unknown8) == offsetof(ComPrimaryLight, unknown8));
			static_assert(offsetof(target::ComPrimaryLight, lightStateIndex) - offsetof(target::ComPrimaryLight, intensity)
				== offsetof(ComPrimaryLight, rotationLimit) - offsetof(ComPrimaryLight, intensity));

			std::memcpy(&result, &light, offsetof(ComPrimaryLight, intensity));
			std::memcpy(&result.intensity, &light.intensity, offsetof(ComPrimaryLight, rotationLimit) - offsetof(ComPrimaryLight, intensity));
			result.lightStateIndex = 0xFFFF;
			result.filterStateIndex = light.filterStateIndex;
			result.filterStateValue = light.filterStateValue;
			result.rotationLimit = light.rotationLimit;
			result.translationLimit = light.translationLimit;
			result.def = reinterpret_cast<target::GfxLightDef*>(light.def);

			if (light.type == 0) // no light
			{
				std::memset(result.unknown70, 0xFF, sizeof(target::ComEntry10));
			}

			if (light.type <= 1)
			{
				result.unknown7 = 0;
				result.unknown70[0x10] = 1;
				result.filterStateIndex = 0;
			}
		}

		target::ComPrimaryLight* convert_lights(const ComPrimaryLight* lights, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!lights || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ComPrimaryLight>(count);
			for (auto i = 0u; i < count; i++)
			{
				convert_light(lights[i], result[i]);
			}
			return result;
		}

		bool is_resident(const SndAssetData& data)
		{
			return (data.flags & 0x80000000) != 0;
		}

		std::optional<std::string> read_light_set(const SndAssetData& data, const std::string& world_name)
		{
			if (is_resident(data))
			{
				return std::string(reinterpret_cast<const char*>(data.data), data.size);
			}

			const auto key = data.size | (static_cast<std::uint64_t>(data.flags) << 32);
			if (!key)
			{
				return {};
			}

			auto blob = streamed_data::read(key);
			if (!blob)
			{
				ZONETOOL_WARNING("comworld \"%s\": the light set %016llX is not found", world_name.data(), key);
			}
			return blob;
		}

		std::vector<ComPrimaryLight> get_blob_lights(const std::string& blob, const std::size_t header_size, const std::size_t count)
		{
			if (blob.size() < header_size + count * sizeof(ComPrimaryLight))
			{
				return {};
			}

			std::vector<ComPrimaryLight> lights(count);
			std::memcpy(lights.data(), blob.data() + header_size, count * sizeof(ComPrimaryLight));
			return lights;
		}

		std::string convert_light_set(const std::string& blob, const std::size_t header_size, const std::vector<ComPrimaryLight>& lights)
		{
			std::string result = blob.substr(0, header_size);
			for (const auto& light : lights)
			{
				target::ComPrimaryLight converted{};
				convert_light(light, converted);
				result.append(reinterpret_cast<const char*>(&converted), sizeof(converted));
			}

			const auto data_end = header_size + lights.size() * sizeof(ComPrimaryLight);
			result.append(blob, data_end);
			result.resize((result.size() + 15) & ~std::size_t{15});
			return result;
		}

		void store_light_set(const SndAssetData& source, const std::string& blob, target::SndAssetData& result, utils::memory::allocator& allocator)
		{
			if (is_resident(source))
			{
				result.data = allocator.allocate_array<std::uint8_t>(blob.size());
				std::memcpy(result.data, blob.data(), blob.size());
				result.size = static_cast<unsigned int>(blob.size());
				result.flags = source.flags;
				return;
			}

			const auto key = zonetool::xpak::make_key(blob);
			streamed_data::dump(key, blob);
			result.size = static_cast<unsigned int>(key);
			result.flags = static_cast<unsigned int>(key >> 32);
		}

		void convert_stream_light_sets(const ComWorld* asset, target::ComWorld* result, utils::memory::allocator& allocator)
		{
			const auto count = asset->unknown40.assetCount;
			if (!asset->unknown40.assets || !count)
			{
				return;
			}

			result->unknown40.assets = allocator.allocate_array<target::SndAssetData>(count);
			const auto name = xhash_name(asset->name);
			for (auto i = 0u; i < count; i++)
			{
				const auto& source = asset->unknown40.assets[i];
				const auto blob = read_light_set(source, name);
				if (!blob || blob->size() < sizeof(target::StreamedPrimaryLightSet))
				{
					continue;
				}

				target::StreamedPrimaryLightSet set{};
				std::memcpy(&set, blob->data(), sizeof(set));
				const auto lights = get_blob_lights(*blob, sizeof(set), set.lightCount);
				store_light_set(source, convert_light_set(*blob, sizeof(set), lights), result->unknown40.assets[i], allocator);
			}
		}

		void convert_light_guids(const std::vector<ComPrimaryLight>& lights, target::ComWorldUnknown18& result, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(lights.size());
			const auto guids = allocator.allocate_array<target::ComEntry10>(count);
			const auto sorted_lights = allocator.allocate_array<unsigned short>(count);
			for (auto i = 0u; i < count; i++)
			{
				target::ComPrimaryLight converted{};
				convert_light(lights[i], converted);
				std::memcpy(&guids[i], converted.unknown70, sizeof(guids[i]));
				sorted_lights[i] = static_cast<unsigned short>(i);
			}

			std::stable_sort(sorted_lights, sorted_lights + count, [&](const unsigned short a, const unsigned short b)
			{
				const auto left = std::bit_cast<std::array<unsigned int, 4>>(guids[a]);
				const auto right = std::bit_cast<std::array<unsigned int, 4>>(guids[b]);
				return left < right;
			});

			result.count = count;
			result.unknown8 = guids;
			result.unknown10 = sorted_lights;
		}

		void convert_world_light_set(const ComWorld* asset, target::ComWorld* result, utils::memory::allocator& allocator)
		{
			const auto name = xhash_name(asset->name);
			const auto blob = read_light_set(asset->unknown30, name);
			std::vector<ComPrimaryLight> lights;
			if (blob && blob->size() >= sizeof(target::PrimaryLightSet))
			{
				target::PrimaryLightSet set{};
				std::memcpy(&set, blob->data(), sizeof(set));
				lights = get_blob_lights(*blob, sizeof(set), set.lightCount);
				store_light_set(asset->unknown30, convert_light_set(*blob, sizeof(set), lights), result->unknown30, allocator);
			}

			if (lights.empty() && asset->totalPrimaryLightCount == asset->primaryLightCount)
			{
				lights.assign(asset->primaryLights, asset->primaryLights + asset->primaryLightCount);
			}

			if (lights.size() != asset->totalPrimaryLightCount)
			{
				ZONETOOL_WARNING("comworld \"%s\": the light guid table is empty, %zu of %u lights are known", name.data(), lights.size(), asset->totalPrimaryLightCount);
				return;
			}

			convert_light_guids(lights, result->unknown168, allocator);
		}

		unsigned short pack_oct_inward_normal(const float nx, const float ny, const float nz)
		{
			const auto l1 = std::fabs(nx) + std::fabs(ny) + std::fabs(nz);
			if (l1 < 1e-12f)
			{
				return 0x8080;
			}

			auto ox = nx / l1;
			auto oy = ny / l1;
			if (nz <= 0.0f)
			{
				const auto tx = (1.0f - std::fabs(oy)) * (ox >= 0.0f ? 1.0f : -1.0f);
				const auto ty = (1.0f - std::fabs(ox)) * (oy >= 0.0f ? 1.0f : -1.0f);
				ox = tx;
				oy = ty;
			}

			const auto u = static_cast<unsigned int>(std::clamp(static_cast<int>(std::lround((ox + 1.0f) * 127.5f)), 0, 255));
			const auto v = static_cast<unsigned int>(std::clamp(static_cast<int>(std::lround((oy + 1.0f) * 127.5f)), 0, 255));
			return static_cast<unsigned short>((v << 8) | u);
		}

		void rebuild_spot_volumes(const ComWorld* asset, target::ComWorld* result, utils::memory::allocator& allocator)
		{
			auto& meshes = result->lightMeshes;
			if (!asset->primaryLights || !meshes.vertices || !meshes.indices || !meshes.lightCount
				|| !meshes.volumeIndexOffsets || !meshes.volumeVertexOffsets
				|| !meshes.volumeIndexCounts || !meshes.volumeVertexCounts || !meshes.volumeBounds
				|| !meshes.frustumIndexOffsets || !meshes.frustumVertexOffsets
				|| !meshes.frustumIndexCounts || !meshes.frustumVertexCounts || !meshes.frustumBounds)
			{
				return;
			}

			constexpr float pi = 3.14159265358979323846f;
			constexpr std::uint16_t cone_indices[156] = {
				1, 2, 3, 1, 3, 4, 1, 4, 5, 2, 7, 3, 2, 6, 7, 3, 8, 4,
				3, 7, 8, 4, 9, 5, 4, 8, 9, 6, 11, 7, 6, 10, 11, 7, 12, 8,
				7, 11, 12, 8, 13, 9, 8, 12, 13, 0, 11, 10, 0, 12, 11, 0, 13, 12,
				15, 17, 16, 15, 18, 17, 15, 19, 18, 16, 17, 21, 16, 21, 20, 17, 18, 22,
				17, 22, 21, 18, 19, 23, 18, 23, 22, 20, 21, 25, 20, 25, 24, 21, 22, 26,
				21, 26, 25, 22, 23, 27, 22, 27, 26, 14, 24, 25, 14, 25, 26, 14, 26, 27,
				1, 15, 16, 1, 16, 2, 2, 16, 20, 2, 20, 6, 6, 20, 24, 6, 24, 10,
				14, 0, 10, 14, 10, 24, 15, 1, 5, 15, 5, 19, 19, 5, 9, 19, 9, 23,
				23, 9, 13, 23, 13, 27, 0, 14, 27, 0, 27, 13,
			};

			auto normalize3 = [](const float x, const float y, const float z) -> std::array<float, 3>
			{
				const auto len = std::sqrt(x * x + y * y + z * z);
				if (len < 1e-8f)
				{
					return {0.0f, 0.0f, 1.0f};
				}
				const auto inv = 1.0f / len;
				return {x * inv, y * inv, z * inv};
			};

			std::vector<target::ComLightMeshVertex> vertices(meshes.vertices, meshes.vertices + meshes.vertexCount);
			std::vector<unsigned short> indices(meshes.indices, meshes.indices + meshes.indexCount);

			const auto vio = allocator.allocate_array<unsigned int>(meshes.lightCount);
			const auto vvo = allocator.allocate_array<unsigned int>(meshes.lightCount);
			const auto vic = allocator.allocate_array<unsigned short>(meshes.lightCount);
			const auto vvc = allocator.allocate_array<unsigned short>(meshes.lightCount);
			const auto vbounds = allocator.allocate_array<target::Bounds>(meshes.lightCount);
			std::memcpy(vio, meshes.volumeIndexOffsets, sizeof(unsigned int) * meshes.lightCount);
			std::memcpy(vvo, meshes.volumeVertexOffsets, sizeof(unsigned int) * meshes.lightCount);
			std::memcpy(vic, meshes.volumeIndexCounts, sizeof(unsigned short) * meshes.lightCount);
			std::memcpy(vvc, meshes.volumeVertexCounts, sizeof(unsigned short) * meshes.lightCount);
			std::memcpy(vbounds, meshes.volumeBounds, sizeof(target::Bounds) * meshes.lightCount);

			const auto fio = allocator.allocate_array<unsigned int>(meshes.lightCount);
			const auto fvo = allocator.allocate_array<unsigned int>(meshes.lightCount);
			const auto fic = allocator.allocate_array<unsigned short>(meshes.lightCount);
			const auto fvc = allocator.allocate_array<unsigned short>(meshes.lightCount);
			const auto fbounds = allocator.allocate_array<target::Bounds>(meshes.lightCount);
			std::memcpy(fio, meshes.frustumIndexOffsets, sizeof(unsigned int) * meshes.lightCount);
			std::memcpy(fvo, meshes.frustumVertexOffsets, sizeof(unsigned int) * meshes.lightCount);
			std::memcpy(fic, meshes.frustumIndexCounts, sizeof(unsigned short) * meshes.lightCount);
			std::memcpy(fvc, meshes.frustumVertexCounts, sizeof(unsigned short) * meshes.lightCount);
			std::memcpy(fbounds, meshes.frustumBounds, sizeof(target::Bounds) * meshes.lightCount);

			for (auto i = 0u; i < meshes.lightCount && i < asset->primaryLightCount; i++)
			{
				const auto& light = asset->primaryLights[i];
				if (light.type != 2 || light.radius <= 0.0f || (vvc[i] == 28 && vic[i] == 156))
				{
					continue;
				}

				const auto dir = normalize3(light.dir[0], light.dir[1], light.dir[2]);
				auto up_hint = light.up;
				if (std::fabs(up_hint[0] * dir[0] + up_hint[1] * dir[1] + up_hint[2] * dir[2]) > 0.99f)
				{
					static constexpr float alt_z[3] = {0.0f, 0.0f, 1.0f};
					static constexpr float alt_x[3] = {1.0f, 0.0f, 0.0f};
					up_hint = std::fabs(dir[2]) < 0.9f ? alt_z : alt_x;
				}
				const auto side = normalize3(
					up_hint[1] * dir[2] - up_hint[2] * dir[1],
					up_hint[2] * dir[0] - up_hint[0] * dir[2],
					up_hint[0] * dir[1] - up_hint[1] * dir[0]);
				const auto up = normalize3(
					dir[1] * side[2] - dir[2] * side[1],
					dir[2] * side[0] - dir[0] * side[2],
					dir[0] * side[1] - dir[1] * side[0]);

				const auto cos_outer = std::clamp(light.cosHalfFovOuter, 0.01f, 0.9999f);
				const auto half_fov = std::acos(cos_outer);
				const auto step_theta = half_fov / 3.0f;
				const auto r_cap = (light.radius + light.bulbRadius) / std::cos(step_theta * 0.5f);
				const auto bulb_proj = light.bulbLength[0] * side[0] + light.bulbLength[1] * side[1] + light.bulbLength[2] * side[2];
				const auto half_bulb = std::fabs(bulb_proj);
				const auto inv_cos_30 = 1.0f / std::cos(pi / 6.0f);

				std::array<std::array<float, 3>, 28> world_pts{};
				for (int h = 0; h < 2; h++)
				{
					const float side_sign = (h == 0) ? -1.0f : 1.0f;
					const float cx = light.origin[0] + side_sign * half_bulb * side[0];
					const float cy = light.origin[1] + side_sign * half_bulb * side[1];
					const float cz = light.origin[2] + side_sign * half_bulb * side[2];
					const int base = h * 14;

					world_pts[base + 0] = {cx, cy, cz};
					world_pts[base + 1] = {cx - r_cap * dir[0], cy - r_cap * dir[1], cz - r_cap * dir[2]};

					for (int ring = 1; ring <= 3; ring++)
					{
						const float theta = step_theta * static_cast<float>(ring);
						const float d_fwd = -r_cap * std::cos(theta);
						const float r_ring = r_cap * std::sin(theta) * inv_cos_30;
						for (int seg = 0; seg < 4; seg++)
						{
							const float phi = (pi / 3.0f) * static_cast<float>(seg);
							const float d_side = side_sign * r_ring * std::sin(phi);
							const float d_up = r_ring * std::cos(phi);
							world_pts[base + 2 + (ring - 1) * 4 + seg] = {
								cx + d_fwd * dir[0] + d_side * side[0] + d_up * up[0],
								cy + d_fwd * dir[1] + d_side * side[1] + d_up * up[1],
								cz + d_fwd * dir[2] + d_side * side[2] + d_up * up[2],
							};
						}
					}
				}

				float mins[3] = {world_pts[0][0], world_pts[0][1], world_pts[0][2]};
				float maxs[3] = {world_pts[0][0], world_pts[0][1], world_pts[0][2]};
				for (const auto& pt : world_pts)
				{
					for (int a = 0; a < 3; a++)
					{
						mins[a] = std::min(mins[a], pt[a]);
						maxs[a] = std::max(maxs[a], pt[a]);
					}
				}

				target::Bounds bounds{};
				for (int a = 0; a < 3; a++)
				{
					bounds.midPoint[a] = 0.5f * (mins[a] + maxs[a]);
					bounds.halfSize[a] = std::max(0.5f * (maxs[a] - mins[a]), 1e-3f);
				}

				vvo[i] = static_cast<unsigned int>(vertices.size());
				vvc[i] = 28;
				vio[i] = static_cast<unsigned int>(indices.size());
				vic[i] = 156;
				vbounds[i] = bounds;

				fvo[i] = vvo[i]; // jup has no per-pixel cut plane test (cs_spotvis)
				fvc[i] = vvc[i];
				fio[i] = vio[i];
				fic[i] = vic[i];
				fbounds[i] = bounds;

				for (const auto& pt : world_pts)
				{
					target::ComLightMeshVertex v{};
					for (int a = 0; a < 3; a++)
					{
						const float norm_u = (pt[a] - bounds.midPoint[a]) / bounds.halfSize[a] * 0.5f + 0.5f;
						v.xyz[a] = static_cast<unsigned short>(std::clamp(static_cast<int>(std::lround(norm_u * 65535.0f)), 0, 65535));
					}
					v.unknown6 = 0;
					vertices.push_back(v);
				}

				indices.insert(indices.end(), std::begin(cone_indices), std::end(cone_indices));
			}

			meshes.vertexCount = static_cast<unsigned int>(vertices.size());
			meshes.indexCount = static_cast<unsigned int>(indices.size());
			meshes.vertices = allocator.allocate_array<target::ComLightMeshVertex>(vertices.size());
			meshes.indices = allocator.allocate_array<unsigned short>(indices.size());
			std::memcpy(meshes.vertices, vertices.data(), sizeof(target::ComLightMeshVertex) * vertices.size());
			std::memcpy(meshes.indices, indices.data(), sizeof(unsigned short) * indices.size());
			meshes.volumeIndexOffsets = vio;
			meshes.volumeVertexOffsets = vvo;
			meshes.volumeIndexCounts = vic;
			meshes.volumeVertexCounts = vvc;
			meshes.volumeBounds = vbounds;
			meshes.frustumIndexOffsets = fio;
			meshes.frustumVertexOffsets = fvo;
			meshes.frustumIndexCounts = fic;
			meshes.frustumVertexCounts = fvc;
			meshes.frustumBounds = fbounds;
		}

		void fill_light_mesh_normals(target::ComLightMeshes& meshes, utils::memory::allocator& allocator)
		{
			if (!meshes.vertices || !meshes.indices || !meshes.vertexCount || !meshes.lightCount)
			{
				return;
			}

			const auto out_verts = allocator.allocate_array<target::ComLightMeshVertex>(meshes.vertexCount);
			std::memcpy(out_verts, meshes.vertices, sizeof(target::ComLightMeshVertex) * meshes.vertexCount);

			auto process_set = [&](const unsigned int* index_offsets, const unsigned int* vertex_offsets,
				const unsigned short* index_counts, const unsigned short* vertex_counts, const target::Bounds* bounds)
			{
				if (!index_offsets || !vertex_offsets || !index_counts || !vertex_counts || !bounds)
				{
					return;
				}

				std::vector<std::array<float, 3>> positions;
				std::vector<std::array<float, 3>> normals;
				for (auto i = 0u; i < meshes.lightCount; i++)
				{
					const auto ic = index_counts[i];
					const auto vc = vertex_counts[i];
					const auto io = index_offsets[i];
					const auto vo = vertex_offsets[i];
					if (!ic || !vc || io + ic > meshes.indexCount || vo + vc > meshes.vertexCount)
					{
						continue;
					}

					bool all_zero = true;
					for (auto k = 0u; k < vc; k++)
					{
						if (out_verts[vo + k].unknown6 != 0)
						{
							all_zero = false;
							break;
						}
					}
					if (!all_zero)
					{
						continue;
					}

					positions.resize(vc);
					normals.assign(vc, {0.0f, 0.0f, 0.0f});
					const auto& b = bounds[i];
					for (auto k = 0u; k < vc; k++)
					{
						const auto& v = out_verts[vo + k];
						for (auto a = 0; a < 3; a++)
						{
							positions[k][a] = b.midPoint[a] + (static_cast<float>(v.xyz[a]) / 65535.0f * 2.0f - 1.0f) * b.halfSize[a];
						}
					}

					for (auto t = 0u; t + 2 < ic; t += 3)
					{
						const auto i0 = meshes.indices[io + t];
						const auto i1 = meshes.indices[io + t + 1];
						const auto i2 = meshes.indices[io + t + 2];
						if (i0 >= vc || i1 >= vc || i2 >= vc)
						{
							continue;
						}

						const float e1[3] = {
							positions[i1][0] - positions[i0][0],
							positions[i1][1] - positions[i0][1],
							positions[i1][2] - positions[i0][2],
						};
						const float e2[3] = {
							positions[i2][0] - positions[i0][0],
							positions[i2][1] - positions[i0][1],
							positions[i2][2] - positions[i0][2],
						};

						const float nx = e1[1] * e2[2] - e1[2] * e2[1];
						const float ny = e1[2] * e2[0] - e1[0] * e2[2];
						const float nz = e1[0] * e2[1] - e1[1] * e2[0];
						const auto len = std::sqrt(nx * nx + ny * ny + nz * nz);
						if (len < 1e-8f)
						{
							continue;
						}

						const float inv = 1.0f / len;
						for (const auto vi : {i0, i1, i2})
						{
							normals[vi][0] += nx * inv;
							normals[vi][1] += ny * inv;
							normals[vi][2] += nz * inv;
						}
					}

					for (auto k = 0u; k < vc; k++)
					{
						out_verts[vo + k].unknown6 = pack_oct_inward_normal(normals[k][0], normals[k][1], normals[k][2]);
					}
				}
			};

			process_set(meshes.frustumIndexOffsets, meshes.frustumVertexOffsets,
				meshes.frustumIndexCounts, meshes.frustumVertexCounts, meshes.frustumBounds);
			process_set(meshes.volumeIndexOffsets, meshes.volumeVertexOffsets,
				meshes.volumeIndexCounts, meshes.volumeVertexCounts, meshes.volumeBounds);
			meshes.vertices = out_verts;
		}

		target::ComWorld* convert(ComWorld* asset, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::ComWorld, unknown168) == offsetof(ComWorld, numUmbraGates));

			const auto result = allocator.allocate<target::ComWorld>();
			std::memcpy(result, asset, offsetof(ComWorld, numUmbraGates));
			result->primaryLights = convert_lights(asset->primaryLights, asset->primaryLightCount, allocator);
			result->unknownF0 = convert_lights(asset->unknownF0, asset->primaryLightCount, allocator);
			for (auto i = 0u; result->unknownF0 && i < asset->primaryLightCount; i++)
			{
				result->unknownF0[i].unknown70[0x10] = 0;
			}
			convert_world_light_set(asset, result, allocator);
			convert_stream_light_sets(asset, result, allocator);
			rebuild_spot_volumes(asset, result, allocator);
			fill_light_mesh_normals(result->lightMeshes, allocator);
			result->numUmbraGates = asset->numUmbraGates;
			result->unknown1A4 = asset->unknown16C;
			result->umbraGateNames = asset->umbraGateNames;
			std::memcpy(result->umbraGateInitialStates, asset->umbraGateInitialStates, sizeof(result->umbraGateInitialStates));
			return result;
		}
	}

	void dump(ComWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::com_world::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_COMWORLD), target::get_asset_name(target::ASSET_TYPE_COMWORLD, converted));
	}
}
