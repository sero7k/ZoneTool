#include <std_include.hpp>

#include "../include.hpp"
#include "decalvolume.hpp"
#include "material.hpp"
#include "xsurface.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::iw8::converter::iw7::decalvolume
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		vec3 normalize(const vec3& value)
		{
			const auto length = std::sqrt(dot(value, value));
			return length > 0.0f ? vec3{value[0] / length, value[1] / length, value[2] / length} : value;
		}

		template <std::size_t N>
		std::array<float, N> mix(const std::array<float, N>& a, const std::array<float, N>& b, const float fraction)
		{
			std::array<float, N> result{};
			for (auto i = 0u; i < N; i++)
			{
				result[i] = a[i] + (b[i] - a[i]) * fraction;
			}

			return result;
		}

		float unpack_half(const unsigned int value)
		{
			return DirectX::PackedVector::XMConvertHalfToFloat(static_cast<DirectX::PackedVector::HALF>(value));
		}

		std::array<vec3, 3> unpack_axes(const unsigned int packed)
		{
			const std::array<float, 3> stored
			{
				((packed & 0x3FF) / 511.5f - 1.0f) * 0.707107f,
				((packed >> 10 & 0x3FF) / 511.5f - 1.0f) * 0.707107f,
				((packed >> 20 & 0x1FF) / 255.5f - 1.0f) * 0.707107f,
			};

			std::array<float, 4> q{};
			const auto largest = packed >> 30;
			for (auto i = 0u, j = 0u; i < q.size(); i++)
			{
				q[i] = i == largest ? std::sqrt(1.0f - std::min(dot(stored, stored), 1.0f)) : stored[j++];
			}

			const auto [x, y, z, w] = q;
			return
			{{
				{1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + w * z), 2.0f * (x * z - w * y)},
				{2.0f * (x * y - w * z), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z + w * x)},
				{2.0f * (x * z + w * y), 2.0f * (y * z - w * x), 1.0f - 2.0f * (x * x + y * y)},
			}};
		}

		decal_volume unpack(const GfxStaticDecalVolumePacked& packed)
		{
			decal_volume volume{};
			volume.center = {packed.obbCenter[0], packed.obbCenter[1], packed.obbCenter[2]};
			volume.axes = unpack_axes(packed.obbQuat);
			volume.half_size = {unpack_half((packed.obbHalfSize & 0x7FF) << 4), unpack_half((packed.obbHalfSize >> 11 & 0x7FF) << 4),
				unpack_half((packed.obbHalfSize >> 22) << 5)};
			for (auto i = 0u; i < 3; i++)
			{
				volume.uv_transform[i * 2] = unpack_half(packed.uvMatrixAndOffset[i] & 0xFFFF);
				volume.uv_transform[i * 2 + 1] = unpack_half(packed.uvMatrixAndOffset[i] >> 16);
			}

			const auto get_byte = [&](const unsigned int index) { return (packed.opacityParams >> (index * 8) & 0xFF) / 255.0f; };
			const auto has_range = get_byte(0) < get_byte(1) && get_byte(2) > 0.0f;
			volume.mask_range = has_range ? std::array<float, 3>{get_byte(0), get_byte(1), get_byte(2)} : std::array<float, 3>{0.0f, 1.0f, 1.0f};
			volume.depth_fade = get_byte(3);
			volume.material = packed.packedMaterialInfo & 0x7FF;
			volume.mask = packed.packedMaterialInfo >> 11 & 0x7FF;
			volume.sort = packed.packedMaterialInfo >> 22;
			return volume;
		}

		vec3 to_local(const decal_volume& volume, const vec3& point)
		{
			const vec3 offset{point[0] - volume.center[0], point[1] - volume.center[1], point[2] - volume.center[2]};
			return
			{
				0.5f - 0.5f * dot(offset, volume.axes[1]) / volume.half_size[1],
				0.5f + 0.5f * dot(offset, volume.axes[2]) / volume.half_size[2],
				-dot(offset, volume.axes[0]) / volume.half_size[0],
			};
		}

		std::vector<projected_point> clip(const std::vector<projected_point>& polygon, const unsigned int axis, const float limit, const float sign)
		{
			std::vector<projected_point> result;
			for (auto i = 0u; i < polygon.size(); i++)
			{
				const auto& a = polygon[i];
				const auto& b = polygon[(i + 1) % polygon.size()];
				const auto distance_a = (a.local[axis] - limit) * sign;
				const auto distance_b = (b.local[axis] - limit) * sign;
				if (distance_a >= 0.0f)
				{
					result.emplace_back(a);
				}

				if ((distance_a < 0.0f) != (distance_b < 0.0f))
				{
					const auto fraction = distance_a / (distance_a - distance_b);
					result.push_back({mix(a.position, b.position, fraction), mix(a.normal, b.normal, fraction), mix(a.lightmap, b.lightmap, fraction),
						mix(a.local, b.local, fraction)});
				}
			}

			return result;
		}

		std::vector<float> get_depth_splits(const decal_volume& volume)
		{
			if (volume.depth_fade <= 0.0f)
			{
				return {-1.0f, 1.0f};
			}

			const auto start = 1.0f - volume.depth_fade;
			return start > 0.0f ? std::vector{-1.0f, -start, start, 1.0f} : std::vector{-1.0f, 0.0f, 1.0f};
		}

		float get_opacity(const decal_volume& volume, const projected_point& point)
		{
			const auto facing = -dot(normalize(point.normal), volume.axes[0]);
			const auto angle_fade = std::clamp((std::clamp(facing, 0.0f, 1.0f) - 0.0697564706f) * 2.40932989f, 0.0f, 1.0f); // cos 86 degrees (0x1883525)
			const auto depth_fade = volume.depth_fade > 0.0f ? std::clamp((1.0f - std::abs(point.local[2])) / volume.depth_fade, 0.0f, 1.0f) : 1.0f;
			const auto mask_scale = volume.mask_range[2] / (volume.mask_range[1] - volume.mask_range[0]);
			return angle_fade * depth_fade * std::min(mask_scale, 1.0f);
		}

		zonetool::iw7::GfxWorldVertex make_vertex(const decal_volume& volume, const projected_point& point)
		{
			const auto normal = normalize(point.normal);
			const auto along = dot(volume.axes[1], normal);
			const auto tangent = normalize({volume.axes[1][0] - normal[0] * along, volume.axes[1][1] - normal[1] * along, volume.axes[1][2] - normal[2] * along});
			const auto pack_byte = [](const float value) { return static_cast<unsigned int>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f); };

			zonetool::iw7::GfxWorldVertex vertex{};
			std::ranges::copy(point.position, vertex.xyz);
			vertex.binormalSign = dot(cross(normal, tangent), volume.axes[2]) < 0.0f ? -1.0f : 1.0f;
			vertex.normal.packed = xsurface::pack_unit_vec(normal, 3);
			vertex.tangent.packed = xsurface::pack_unit_vec(tangent, vertex.binormalSign < 0.0f ? 3 : 0);
			vertex.color.packed = pack_byte(point.local[0]) | pack_byte(point.local[1]) << 8 | 0xFF0000 | pack_byte(get_opacity(volume, point)) << 24;
			const auto& uv = volume.uv_transform;
			vertex.texCoord[0] = uv[0] * point.local[0] + uv[1] * point.local[1] + uv[4];
			vertex.texCoord[1] = uv[2] * point.local[0] + uv[3] * point.local[1] + uv[5];
			std::ranges::copy(point.lightmap, vertex.lmapCoord);
			return vertex;
		}

		bool overlaps(const decal_volume& volume, const Bounds& bounds)
		{
			for (auto i = 0u; i < 3; i++)
			{
				const auto extent = std::abs(volume.axes[0][i]) * volume.half_size[0] + std::abs(volume.axes[1][i]) * volume.half_size[1]
					+ std::abs(volume.axes[2][i]) * volume.half_size[2];
				if (std::abs(bounds.midPoint[i] - volume.center[i]) > extent + bounds.halfSize[i])
				{
					return false;
				}
			}

			return true;
		}

		bool receives_decals(const GfxSurface& surface)
		{
			const auto* material = surface.material ? static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, surface.material->name)) : nullptr;
			return material && !(material->contents & PHYSICS_CONTENTS_SKY) && !(material->surfaceFlags & SURFACE_FLAG_NODRAW);
		}

		void project_triangle(const decal_volume& volume, const std::array<const zonetool::iw7::GfxWorldVertex*, 3>& vertices, pending_surface& result)
		{
			std::vector<projected_point> triangle;
			for (const auto* vertex : vertices)
			{
				const vec3 position{vertex->xyz[0], vertex->xyz[1], vertex->xyz[2]};
				triangle.push_back({position, xsurface::unpack_unit_vec(vertex->normal.packed), {vertex->lmapCoord[0], vertex->lmapCoord[1]}, to_local(volume, position)});
			}

			for (auto axis = 0u; axis < 2 && !triangle.empty(); axis++)
			{
				triangle = clip(clip(triangle, axis, 0.0f, 1.0f), axis, 1.0f, -1.0f);
			}

			if (std::ranges::none_of(triangle, [&](const projected_point& point) { return -dot(normalize(point.normal), volume.axes[0]) > 0.0697564706f; }))
			{
				return;
			}

			const auto splits = get_depth_splits(volume);
			for (auto i = 0u; i + 1 < splits.size(); i++)
			{
				const auto polygon = clip(clip(triangle, 2, splits[i], 1.0f), 2, splits[i + 1], -1.0f);
				for (auto j = 2u; j < polygon.size(); j++)
				{
					const auto edge = [&](const unsigned int index) { return vec3{polygon[index].position[0] - polygon[0].position[0],
						polygon[index].position[1] - polygon[0].position[1], polygon[index].position[2] - polygon[0].position[2]}; };
					const auto normal = cross(edge(j - 1), edge(j));
					if (dot(normal, normal) < 1e-4f)
					{
						continue;
					}

					for (const auto index : {0u, j - 1, j})
					{
						result.vertices.emplace_back(make_vertex(volume, polygon[index]));
					}
				}
			}
		}

		std::map<unsigned int, pending_surface> project_volume(const GfxWorld* asset, const gfxworld::world_geometry& geometry, const std::vector<unsigned int>& receivers,
			const decal_volume& volume)
		{
			std::map<unsigned int, pending_surface> result;
			for (const auto i : receivers)
			{
				const auto& surface = asset->surfaces.surfaces[i];
				if (!overlaps(volume, asset->surfaces.surfaceBounds[i].bounds))
				{
					continue;
				}

				auto& pending = result.try_emplace(surface.lightmapIndex, pending_surface{{}, i}).first->second;
				const auto* vertices = &geometry.vertices[geometry.blocks[surface.surfDataIndex].first_vertex];
				const auto* indices = &geometry.indices[geometry.zone_index_base[surface.transientZone] + surface.tris.baseIndex];
				for (auto j = 0u; j < surface.tris.triCount * 3u; j += 3)
				{
					project_triangle(volume, {&vertices[indices[j]], &vertices[indices[j + 1]], &vertices[indices[j + 2]]}, pending);
				}
			}

			return result;
		}

		const std::array<std::uint32_t, 4> get_words(const vec4_t& literal)
		{
			return std::bit_cast<std::array<std::uint32_t, 4>>(literal);
		}

		const MaterialConstantDef* find_constant(const Material* asset, const unsigned char index)
		{
			const auto* end = asset->constantTable + asset->constantCount;
			const auto* constant = std::find_if<const MaterialConstantDef*>(asset->constantTable, end, [&](const MaterialConstantDef& entry) { return entry.index == index; });
			return constant != end ? constant : nullptr;
		}

		bool is_template(const Material* asset)
		{
			if (asset->materialType != MTL_TYPE_WORLD_VERTCOL || asset->cameraRegion != CAMERA_REGION_LIT_DECAL || asset->layerCount > 1 || asset->surfaceFlags & SURFACE_FLAG_NODRAW)
			{
				return false;
			}

			const auto has_texture = [&](const unsigned char index)
			{
				return std::any_of(asset->textureTable, asset->textureTable + asset->textureCount, [&](const MaterialTextureDef& texture) { return texture.index == index; });
			};

			const auto* layer = find_constant(asset, constant_layer);
			return asset->textureCount == 4 && has_texture(texture_color) && has_texture(texture_normal) && has_texture(texture_opacity) && has_texture(texture_mask)
				&& layer && get_words(layer->literal)[0] == 0xF && find_constant(asset, constant_tint) && find_constant(asset, constant_ranges);
		}

		const Material* find_shading_material(const GfxWorld* asset) // an IW8 world decal with the same layer as a decal volume
		{
			for (auto i = asset->surfaces.litDecalSurfsBegin; i < asset->surfaces.litDecalSurfsEnd; i++)
			{
				const auto* handle = asset->surfaces.surfaces[i].material;
				const auto* material = handle ? static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, handle->name)) : nullptr;
				if (material && is_template(material))
				{
					return material;
				}
			}

			const Material* result{};
			db_enum_assets(ASSET_TYPE_MATERIAL, [&](void* data)
			{
				const auto* material = static_cast<const Material*>(data);
				if (is_template(material) && (!result || std::string_view(material->name) < result->name))
				{
					result = material;
				}
			});
			return result;
		}

		void replace_constant(Material* asset, const unsigned char index, const std::array<std::uint32_t, 4>& words)
		{
			auto* constant = const_cast<MaterialConstantDef*>(find_constant(asset, index));
			const auto previous = get_words(constant->literal);
			std::memcpy(constant->literal, words.data(), sizeof(words));
			for (auto i = 0; i < asset->constantBufferCount; i++)
			{
				const auto& buffer = asset->constantBufferTable[i];
				for (const auto& [data, size] : {std::pair{buffer.vsData, buffer.vsDataSize}, std::pair{buffer.psData, buffer.psDataSize}})
				{
					for (auto row = 0u; data && row + sizeof(words) <= size; row += sizeof(words))
					{
						if (!std::memcmp(data + row, previous.data(), sizeof(previous)))
						{
							std::memcpy(data + row, words.data(), sizeof(words));
						}
					}
				}
			}
		}

		Material* clone(const Material* source, utils::memory::allocator& allocator)
		{
			const auto copy = [&]<typename T>(const T* data, const std::size_t count) -> T*
			{
				if (!data || !count)
				{
					return nullptr;
				}

				auto* result = allocator.allocate_array<T>(count);
				std::memcpy(result, data, sizeof(T) * count);
				return result;
			};

			auto* result = copy(source, 1);
			result->textureTable = copy(source->textureTable, source->textureCount);
			result->constantTable = copy(source->constantTable, source->constantCount);
			result->constantBufferTable = copy(source->constantBufferTable, source->constantBufferCount);
			for (auto i = 0; i < source->constantBufferCount; i++)
			{
				auto& buffer = result->constantBufferTable[i];
				buffer.vsData = copy(buffer.vsData, buffer.vsDataSize);
				buffer.psData = copy(buffer.psData, buffer.psDataSize);
			}

			return result;
		}

		std::string make_material(const Material* shading, const GfxDecalVolumeMaterial* decal, const GfxDecalVolumeMask* mask, const unsigned char sort_key,
			utils::memory::allocator& allocator)
		{
			auto* white = allocator.allocate<GfxImage>();
			white->name = "$white";
			const auto get_image = [&](GfxImage* image)
			{
				if (!image)
				{
					add_csv_row("image", ",$white");
				}

				return image ? image : white;
			};

			auto* material = clone(shading, allocator);
			const std::string_view decal_name(decal->name);
			const auto mask_name = mask ? "_" + utils::cryptography::sha1::compute(mask->name, true).substr(0, 8) : "";
			material->name = allocator.duplicate_string(std::format("tw/iw8_volume_{}{}_{}", decal_name.substr(decal_name.find('/') + 1), mask_name, sort_key));
			material->sortKey = sort_key;
			for (auto i = 0; i < material->textureCount; i++)
			{
				auto& texture = material->textureTable[i];
				texture.image = get_image(texture.index == texture_color ? decal->channels[DECAL_VOLUME_CHANNEL_COLOR_SPECULAR]
					: texture.index == texture_normal ? decal->channels[DECAL_VOLUME_CHANNEL_NORMAL_GLOSS]
					: texture.index == texture_opacity ? decal->channels[DECAL_VOLUME_CHANNEL_OPACITY] : mask ? mask->blendMap : nullptr);
			}

			auto tint = 0xFF000000u;
			for (auto i = 0; i < 3; i++)
			{
				tint |= static_cast<unsigned int>(std::clamp(decal->colorTint[i], 0.0f, 1.0f) * 255.0f + 0.5f) << (i * 8);
			}

			const auto has_normal = decal->channels[DECAL_VOLUME_CHANNEL_NORMAL_GLOSS] != nullptr;
			const auto tint_words = get_words(find_constant(shading, constant_tint)->literal);
			const auto range_words = get_words(find_constant(shading, constant_ranges)->literal);
			replace_constant(material, constant_layer, {0xF, 0x00003C00, 0x3C003C00, 0});
			replace_constant(material, constant_tint, {tint, tint_words[1], tint_words[2], tint_words[3]});
			replace_constant(material, constant_ranges, {0xFF, has_normal ? 0x00FF00FFu : 0x00004000u, range_words[2], range_words[3]}); // full image ranges
			return material::dump_decal_volume(material) ? material->name : std::string();
		}

		void append_surfaces(gfxworld::world_geometry& geometry, const pending_surface& pending, const std::string& material)
		{
			const auto max_vertices = 128u * 3; // stock surfaces have at most 128 triangles
			for (auto first = 0u; first < pending.vertices.size(); first += max_vertices)
			{
				const auto count = std::min(max_vertices, static_cast<unsigned int>(pending.vertices.size()) - first);
				gfxworld::decal_surface surface{material, pending.source_surface, static_cast<unsigned int>(geometry.vertices.size()), count,
					static_cast<unsigned int>(geometry.indices.size())};
				geometry.vertices.insert(geometry.vertices.end(), pending.vertices.begin() + first, pending.vertices.begin() + first + count);
				for (auto i = 0u; i < count; i++)
				{
					geometry.indices.emplace_back(static_cast<unsigned short>(i));
				}

				geometry.decals.emplace_back(std::move(surface));
			}
		}
	}

	void project(const GfxWorld* asset, gfxworld::world_geometry& geometry, utils::memory::allocator& allocator)
	{
		const auto& draw = asset->draw;
		std::vector<decal_volume> volumes;
		for (auto i = 0u; i < draw.transientZoneCount; i++)
		{
			const auto* data = draw.transientZones[i]->decalVolumes;
			for (auto j = 0u; data && data->decalVolumes && j < data->decalVolumeCount; j++)
			{
				volumes.emplace_back(unpack(data->decalVolumes[j]));
			}
		}

		if (volumes.empty())
		{
			return;
		}

		const auto* shading = find_shading_material(asset);
		if (!shading)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": no loaded IW8 world decal can draw the %zu decal volumes", asset->name, volumes.size());
			return;
		}

		std::vector<unsigned int> receivers;
		for (auto i = asset->surfaces.litOpaqueSurfsBegin; i < asset->surfaces.litOpaqueSurfsEnd; i++)
		{
			if (receives_decals(asset->surfaces.surfaces[i]))
			{
				receivers.emplace_back(i);
			}
		}

		std::ranges::stable_sort(volumes, {}, &decal_volume::sort);
		std::map<std::tuple<unsigned int, unsigned int, unsigned char>, std::string> materials;
		auto projected = 0u;
		for (auto i = 0u; i < volumes.size(); i++)
		{
			const auto& volume = volumes[i];
			if (volume.material >= draw.decalVolumeMaterialCount || !draw.decalVolumeMaterials[volume.material].material)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": decal volume material %u does not exist", asset->name, volume.material);
				continue;
			}

			auto surfaces = project_volume(asset, geometry, receivers, volume);
			std::erase_if(surfaces, [](const auto& entry) { return entry.second.vertices.empty(); });
			if (surfaces.empty())
			{
				continue;
			}

			const auto sort_key = static_cast<unsigned char>(7 + i * 3 / volumes.size());
			const auto [entry, inserted] = materials.try_emplace({volume.material, volume.mask, sort_key});
			if (inserted)
			{
				const auto* handle = draw.decalVolumeMaterials[volume.material].material;
				const auto* material = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, handle->name));
				const auto* mask = volume.mask < draw.decalVolumeMaskCount ? draw.decalVolumeMasks[volume.mask].blendMapOverride : nullptr;
				if (material && material->decalVolumeMaterial && material->decalVolumeMaterial->channels[DECAL_VOLUME_CHANNEL_COLOR_SPECULAR])
				{
					entry->second = make_material(shading, material->decalVolumeMaterial, mask, sort_key, allocator);
				}

				if (entry->second.empty())
				{
					ZONETOOL_WARNING("Decal volume material \"%s\" is not converted", handle->name);
				}
			}

			if (entry->second.empty())
			{
				continue;
			}

			projected++;
			for (const auto& [lightmap, pending] : surfaces)
			{
				append_surfaces(geometry, pending, entry->second);
			}
		}

		ZONETOOL_INFO("Projected %u of %zu decal volumes to %zu world surfaces with %zu materials", projected, volumes.size(), geometry.decals.size(), materials.size());
	}
}
