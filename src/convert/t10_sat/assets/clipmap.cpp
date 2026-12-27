#include <std_include.hpp>
#include "clipmap.hpp"

#include "havok.hpp"

namespace zonetool::t10::converter::sat::clipmap
{
	namespace
	{
		void convert_sky_record(const ClipMapUnknown18& source, target::ClipMapUnknown18& result)
		{
			copy_field(result.bounds, source.bounds);

			std::copy_n(source.unknown18, 3, result.sunDirection);
			result.unknown24 = source.unknown18[3];
			std::copy_n(source.unknown18 + 4, 3, result.sunColor);
			result.unknown34 = 1.0f;
			result.unknown38 = 1.0f;
			result.entryCount = source.entryCount;
			result.sunPrimaryLightIndex = source.sunPrimaryLightIndex;
			copy_field(result.skyRotationAngles, source.skyRotationAngles);
			result.material = reference<target::Material>(source.material);
			result.unknown58 = reference<target::Material>(source.unknown50);
			result.entries = same_layout<target::ClipMapUnknown18Entry>(source.entries);
			copy_field(result.unknown68, source.unknown60);
			result.timeLapseSky = source.timeLapseSky;
			result.lightState = reference<target::LightState>(source.lightState);
		}

		void convert_bounds(const clipMap_t* asset, target::clipMap_t& result)
		{
			copy_field(result.broadphaseMin, asset->broadphaseMin);
			copy_field(result.broadphaseMax, asset->broadphaseMax);
			std::copy_n(asset->broadphaseMin, 2, result.unknown90);
			std::copy_n(asset->broadphaseMax, 2, result.unknown98);
			copy_field(result.playableBounds.mins, asset->broadphaseMin);
			copy_field(result.playableBounds.maxs, asset->broadphaseMax);
			db_enum_assets(ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, [&](void* header)
			{
				const auto* format = static_cast<const MapVoxelizedStateFormat*>(header);
				if (format->playableBounds)
				{
					copy_field(result.playableBounds, *format->playableBounds);
				}
			});
		}
	}

	void dump(clipMap_t* asset)
	{
		if (asset->northYaw != 0.0f || asset->unknown28)
		{
			ZONETOOL_WARNING("clipmap \"%016llX\": unknown50 and the playable area grid are not converted", asset->name.value);
		}

		utils::memory::allocator allocator;
		target::clipMap_t converted{};
		copy_field(converted.name, asset->name);
		converted.mapEnts = reference<target::MapEnts>(asset->mapEnts);
		converted.unknown10 = convert_array<target::ClipMapUnknown18>(asset->unknown10, asset->unknown21A4 + asset->unknown21A5, allocator, convert_sky_record);
		if (asset->havokWorldShapeData && asset->havokWorldShapeDataSize)
		{
			const auto shapes = havok::convert_tagfile(asset->havokWorldShapeData, asset->havokWorldShapeDataSize, allocator);
			converted.havokWorldShapeData = shapes.data;
			converted.havokWorldShapeDataSize = static_cast<unsigned int>(shapes.size);
		}

		converted.unknown20 = asset->unknown20;
		converted.unknown30 = asset->unknown30;
		converted.mapName = asset->mapName;
		converted.weatherMap = reference<target::WeatherMapDef>(asset->weatherMap);
		converted.lightStates = reference<target::LightState>(asset->lightStates);
		converted.acoustics = reference<target::SndAcoustics>(asset->acoustics);
		converted.unknown60 = same_layout<target::ClipMapUnknown40>(asset->unknown40);
		converted.unknown68 = asset->unknown48;
		converted.gravity = asset->gravity;
		copy_field(converted.northYaw, asset->unknown54);
		converted.unknown74 = asset->unknown58;
		convert_bounds(asset, converted);

		copy_field(converted.unknownDC, asset->unknown98);
		converted.unknown21DC = asset->unknown219C;
		converted.unknown21E0 = asset->unknown21A0;
		std::ranges::copy(std::to_array({12.0f, 10000.0f, 30.0f, 30.0f, 60.0f, -60.0f}), converted.unknown21E4);
		converted.unknown21FC = static_cast<unsigned char>(asset->unknown2198);
		converted.unknown21FD = asset->unknown21A4;
		converted.unknown21FE = asset->unknown21A5;
		converted.lightStateCount = asset->lightStateCount;
		converted.unknown2203 = 1;
		converted.unknown2204 = 1;
		dump_target<target::clip_map>(target::ASSET_TYPE_CLIPMAP, &converted);
	}
}
