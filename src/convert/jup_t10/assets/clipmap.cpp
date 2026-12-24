#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "havok.hpp"
#include "mapents.hpp"

namespace zonetool::jup::converter::t10::clipmap
{
	namespace
	{
		namespace target = zonetool::t10;

		template <typename T>
		T* copy_bytes(const void* source, const std::size_t size, utils::memory::allocator& allocator)
		{
			if (!source || !size)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<unsigned char>(size);
			std::memcpy(result, source, size);
			return reinterpret_cast<T*>(result);
		}

		const char* map_name(const std::string& name, utils::memory::allocator& allocator)
		{
			const auto world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFXWORLD, name));
			if (!world || !world->baseName)
			{
				ZONETOOL_WARNING("clipmap \"%s\": no gfxworld of the same name, map name is the asset name", name.data());
				return allocator.duplicate_string(name);
			}

			return allocator.duplicate_string(world->baseName);
		}

		const Material* find_sky_material(const clipMap_t* asset)
		{
			const auto* world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFXWORLD, xhash_name(asset->name)));
			if (!world)
			{
				return nullptr;
			}

			for (auto i = 0u; i < world->surfaces.materialCount; i++)
			{
				const auto* material = world->surfaces.materials[i];
				if (material && (material->surfaceFlags & SURFACE_FLAG_SKY))
				{
					return material;
				}
			}

			return nullptr;
		}

		const Material* sky_material(const clipMap_t* asset, const ClipMapUnknown18& record)
		{
			return record.material ? record.material : find_sky_material(asset);
		}

		target::LightState* make_light_state(const clipMap_t* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::LightState>();
			result->name.value = asset->name.value;
			result->sunColor[0] = 1.0f;
			result->sunColor[1] = 1.0f;
			result->sunColor[2] = 1.0f;

			const auto sun_color = asset->mapEnts ? mapents::worldspawn_vector(asset->mapEnts, "suncolor") : std::nullopt;
			if (sun_color)
			{
				std::memcpy(result->sunColor, sun_color->data(), sizeof(result->sunColor));
			}
			else
			{
				ZONETOOL_WARNING("clipmap \"%s\": worldspawn has no suncolor", xhash_name(asset->name).data());
			}

			const auto sun = asset->unknown18 && asset->unknown20 ? &asset->unknown18[0] : nullptr;
			if (sun)
			{
				const auto dir = &sun->unknown18[0];
				result->sunAngles[0] = std::asin(-std::clamp(dir[2], -1.0f, 1.0f)) * 180.0f / std::numbers::pi_v<float>;
				result->sunAngles[1] = std::atan2(dir[1], dir[0]) * 180.0f / std::numbers::pi_v<float>;
				result->unknown4C = sun->skyRotationAngles[1];

				if (const auto* material = sky_material(asset, *sun))
				{
					result->material0 = name_reference<target::Material>(material->name.value, allocator);
				}
			}

			result->unknown60 = 0;
			result->unknown64 = 1.0f;
			result->unknown78[0] = 1.0f;
			result->unknown78[1] = 1.0f;
			result->unknown84 = 8.0f;
			result->unknown88 = 5810.9277f;
			result->unknown8C = 55.5556f;
			result->unknownD0 = allocator.duplicate_string("day");
			return result;
		}

		target::ClipMapUnknown18* convert_sky_records(const clipMap_t* asset, target::LightState* light_state, utils::memory::allocator& allocator)
		{
			if (!asset->unknown18 || !asset->unknown20)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ClipMapUnknown18>(asset->unknown20);
			for (auto i = 0u; i < asset->unknown20; i++)
			{
				const auto& record = asset->unknown18[i];
				auto& converted = result[i];
				std::memcpy(&converted.bounds, &record.bounds, sizeof(converted.bounds));
				std::memcpy(converted.unknown18, record.unknown18, sizeof(converted.unknown18));
				converted.entryCount = record.entryCount;
				converted.sunPrimaryLightIndex = record.sunPrimaryLightIndex;
				converted.unknown37 = record.unknown37;
				std::memcpy(converted.skyRotationAngles, record.skyRotationAngles, sizeof(converted.skyRotationAngles));
				std::memcpy(converted.unknown44, record.unknown44, sizeof(converted.unknown44));
				std::memcpy(converted.unknown60, record.unknown58, sizeof(converted.unknown60));

				if (const auto* material = sky_material(asset, record))
				{
					converted.material = name_reference<target::Material>(material->name.value, allocator);
				}

				if (record.entries && record.entryCount)
				{
					converted.entries = allocator.allocate_array<target::ClipMapUnknown18Entry>(record.entryCount);
					for (auto j = 0u; j < record.entryCount; j++)
					{
						converted.entries[j].count = record.entries[j].count;
						converted.entries[j].data = copy_bytes<char>(record.entries[j].data, 0x10 * record.entries[j].count, allocator);
					}
				}

				converted.lightState = light_state;
			}

			return result;
		}

		target::clipMap_t* convert(const clipMap_t* asset, target::LightState* light_state, utils::memory::allocator& allocator)
		{
			const auto name = xhash_name(asset->name);
			const auto result = allocator.allocate<target::clipMap_t>();
			result->name.value = asset->name.value;

			if (asset->mapEnts)
			{
				result->mapEnts = name_reference<target::MapEnts>(asset->mapEnts->name.value, allocator);
			}

			result->unknown21A4 = asset->unknown20;
			result->unknown10 = convert_sky_records(asset, name_reference<target::LightState>(light_state->name.value, allocator), allocator);

			if (asset->havokWorldShapeData && asset->havokWorldShapeDataSize)
			{
				const auto converted = havok::convert_tagfile({asset->havokWorldShapeData, asset->havokWorldShapeDataSize}, name);
				result->havokWorldShapeDataSize = static_cast<unsigned int>(converted.size());
				result->havokWorldShapeData = copy_bytes<char>(converted.data(), converted.size(), allocator);
			}

			result->unknown2198 = asset->unknown21D0;
			result->unknown20 = copy_bytes<char>(asset->unknown21D8, 0x10 * asset->unknown21D0, allocator);
			result->unknown28 = copy_bytes<char>(asset->unknown21E8, 0x2018, allocator);

			if (asset->unknown21F0)
			{
				ZONETOOL_WARNING("clipmap \"%s\": %u records of unknown21F8 are not converted", name.data(), asset->unknown21F0);
			}

			if (asset->unknown28.unknown0 || asset->unknown28.unknown10 || asset->unknown28.unknown20 || asset->unknown28.unknown30 || asset->unknown28.unknown40)
			{
				ZONETOOL_WARNING("clipmap \"%s\": the map entity physics records are not converted", name.data());
			}

			result->mapName = map_name(name, allocator);
			result->gravity = asset->gravity;
			result->northYaw = asset->northYaw;
			result->unknown54 = asset->unknown88;
			std::memcpy(result->broadphaseMin, asset->broadphaseMin, sizeof(result->broadphaseMin));
			std::memcpy(result->broadphaseMax, asset->broadphaseMax, sizeof(result->broadphaseMax));
			std::memcpy(result->unknown74, asset->unknownA4, sizeof(result->unknown74));
			std::memcpy(result->unknown98, asset->unknownD0, sizeof(result->unknown98));
			std::memcpy(&result->unknown219C, asset->unknown21E0, sizeof(result->unknown219C));
			result->unknown21A0 = asset->unknown2208;

			return result;
		}
	}

	void dump(clipMap_t* asset)
	{
		utils::memory::allocator allocator;
		const auto light_state = make_light_state(asset, allocator);
		target::light_state::dump(light_state);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_LIGHTSTATE), target::get_asset_name(target::ASSET_TYPE_LIGHTSTATE, light_state));

		const auto converted = convert(asset, light_state, allocator);
		target::clip_map::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_CLIPMAP), target::get_asset_name(target::ASSET_TYPE_CLIPMAP, converted));
	}
}
