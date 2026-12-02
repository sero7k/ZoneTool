#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"

namespace zonetool::iw9::converter::jup::clipmap
{
	namespace
	{
		namespace target = zonetool::jup;

		const ComPrimaryLight* find_sun_light(const clipMap_t* asset, const unsigned char index)
		{
			const auto* world = static_cast<ComWorld*>(db_find_asset(ASSET_TYPE_COMWORLD, xhash_name(asset->name)));
			if (!world || index >= world->primaryLightCount)
			{
				return nullptr;
			}

			return &world->primaryLights[index];
		}

		void convert_sun(const ComPrimaryLight* sun, target::ClipMapUnknown18* result)
		{
			if (!sun)
			{
				return;
			}

			const auto max = std::max({sun->colorLinearSrgb[0], sun->colorLinearSrgb[1], sun->colorLinearSrgb[2]});
			if (max <= 0.0f)
			{
				return;
			}

			result->unknown18[0] = sun->dir[0]; // TODO: survey of one map
			result->unknown18[1] = sun->dir[1];
			result->unknown18[2] = sun->dir[2];
			result->unknown18[3] = sun->colorLinearSrgb[0] / max;
			result->unknown18[4] = sun->colorLinearSrgb[1] / max;
			result->unknown18[5] = sun->colorLinearSrgb[2] / max;
			result->unknown18[6] = sun->intensity * max;
		}

		target::ClipMapUnknown18* convert_skies(const clipMap_t* asset, utils::memory::allocator& allocator)
		{
			if (!asset->unknown18 || !asset->unknown20)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ClipMapUnknown18>(asset->unknown20);
			for (auto i = 0u; i < asset->unknown20; i++)
			{
				const auto& sky = asset->unknown18[i];
				auto& converted = result[i];
				std::memcpy(&converted.bounds, &sky.bounds, sizeof(converted.bounds));
				converted.entryCount = sky.entryCount;
				converted.sunPrimaryLightIndex = sky.sunPrimaryLightIndex;
				converted.unknown37 = sky.unknown1B;
				std::memcpy(converted.skyRotationAngles, sky.skyRotationAngles, sizeof(converted.skyRotationAngles));
				converted.material = reinterpret_cast<target::Material*>(sky.material);
				converted.entries = reinterpret_cast<target::ClipMapUnknown18Entry*>(sky.entries);
				std::memcpy(converted.unknown58, sky.unknown38, sizeof(converted.unknown58)); // TODO: stock JUP values differ
				converted.unknown60 = sky.unknown40;
				convert_sun(find_sun_light(asset, sky.sunPrimaryLightIndex), &converted);
			}
			return result;
		}

		target::clipMap_t* convert(clipMap_t* asset, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::clipMap_t, unknown80) == offsetof(clipMap_t, broadphaseMin));

			const auto result = allocator.allocate<target::clipMap_t>();
			result->name.value = asset->name.value;
			std::memcpy(result->unknown8, asset->unknown8, sizeof(result->unknown8));
			result->mapEnts = reinterpret_cast<target::MapEnts*>(asset->mapEnts);
			result->unknown18 = convert_skies(asset, allocator);
			result->unknown20 = asset->unknown20;
			std::memcpy(&result->unknown28, &asset->unknown28, sizeof(result->unknown28));
			result->unknown80 = 800.0f; // TODO: survey of six stock maps
			std::memcpy(result->broadphaseMin, asset->broadphaseMin, sizeof(result->broadphaseMin));
			std::memcpy(result->broadphaseMax, asset->broadphaseMax, sizeof(result->broadphaseMax));
			std::memcpy(result->unknownA4, asset->unknown98, sizeof(result->unknownA4));
			result->havokWorldShapeDataSize = asset->havokWorldShapeDataSize;
			result->havokWorldShapeData = asset->havokWorldShapeData;
			std::memcpy(result->unknownD0, asset->unknownC8, sizeof(result->unknownD0));
			result->unknown21D0 = asset->unknown21C8;
			result->unknown21D8 = asset->unknown21D0;
			std::memcpy(result->unknown21E0, asset->unknown21D8, sizeof(result->unknown21E0)); // TODO: IW9 has 0x10 bytes
			result->unknown21E8 = asset->unknown21E8;
			result->unknown21F0 = asset->unknown21F0;
			result->unknown21F8 = reinterpret_cast<target::ClipMapUnknown21F8*>(asset->unknown21F8);
			result->visionSetName = asset->visionSetName;
			result->unknown2208 = asset->unknown2208;
			return result;
		}
	}

	void dump(clipMap_t* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::clip_map::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_CLIPMAP), target::xhash_name(converted->name));
	}
}
