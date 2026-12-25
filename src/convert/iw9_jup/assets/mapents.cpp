#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"

namespace zonetool::iw9::converter::jup::mapents
{
	namespace
	{
		namespace target = zonetool::jup;

		constexpr std::uint64_t entity_key(const std::string_view name)
		{
			auto hash = 0x79D6530B0BB9B5D1ull;
			for (const auto character : name)
			{
				hash = (hash ^ static_cast<unsigned char>(character)) * 0x10000000233ull;
			}

			return hash;
		}

		void convert_spawn_keys(target::MapEntsSpawnRecord& record, utils::memory::allocator& allocator)
		{
			float values[6];
			static_assert(sizeof(values) == sizeof(record.unknown10));
			std::memcpy(values, record.unknown10, sizeof(values));

			const auto vector_string = [](const float* value)
			{
				return SL_GetString(utils::string::va("%g %g %g", value[0] + 0.0f, value[1] + 0.0f, value[2] + 0.0f));
			};

			record.unknown30 = allocator.allocate_array<target::MapEntsSpawnRecordEntry>(5);
			const auto add_key = [&record](const std::string_view name, const std::uint32_t value)
			{
				auto& entry = record.unknown30[record.unknown28++];
				const auto key = entity_key(name);
				std::memcpy(entry.unknown0, &key, sizeof(entry.unknown0));
				entry.unknown8 = static_cast<target::scr_string_t>(value);
			};

			add_key("angles", vector_string(&values[3]));
			add_key("classname", record.unknown4);
			add_key("origin", vector_string(&values[0]));

			const auto add_string = [&add_key](const std::string_view name, const target::scr_string_t value)
			{
				const auto* string = value ? SL_ConvertToString(value) : nullptr;
				if (string && *string)
				{
					add_key(name, value);
				}
			};

			add_string("target", record.unknown8);
			add_string("script_noteworthy", record.unknownC);
		}

		target::MapEntsSpawnRecord* convert_spawns(const MapEntsSpawnList& list, utils::memory::allocator& allocator)
		{
			if (!list.records || !list.count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::MapEntsSpawnRecord>(list.count);
			for (auto i = 0u; i < list.count; i++)
			{
				std::memcpy(&result[i], &list.records[i], sizeof(MapEntsSpawnRecord));
				convert_spawn_keys(result[i], allocator);
			}
			return result;
		}

		target::MapEntsUnknown5B0Record28* convert_unknown_5b0_records(const MapEntsUnknown5B0& data, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::MapEntsUnknown5B0Record28) == sizeof(MapEntsUnknown5B0Record28));

			const auto result = allocator.allocate_array<target::MapEntsUnknown5B0Record28>(data.unknown30);
			for (auto i = 0u; i < data.unknown30; i++)
			{
				const auto& record = data.unknown38[i];
				std::memcpy(&result[i], &record, sizeof(MapEntsUnknown5B0Record28));
				result[i].unknown8[2] = 0; // TODO: not proven
				result[i].unknownB = record.unknownA;
			}
			return result;
		}

		void convert_unknown_5b0(const MapEntsUnknown5B0& data, target::MapEntsUnknown5B0& result, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::MapEntsUnknown5B0, unknown38) == offsetof(MapEntsUnknown5B0, unknown38));
			std::memcpy(&result, &data, offsetof(MapEntsUnknown5B0, unknown38));
			std::memcpy(&result.unknown40, &data.unknown40, sizeof(result.unknown40));
			std::memcpy(result.unknown50, data.unknown70, sizeof(data.unknown70));

			if (!data.unknown38 || !data.unknown30)
			{
				result.unknown30 = 0;
				result.unknown38 = nullptr;
				return;
			}

			const auto group = allocator.allocate<target::MapEntsUnknown5B0Record48>(); // TODO: IW9 has one group
			group->unknown8 = data.unknown30;
			group->unknown10 = convert_unknown_5b0_records(data, allocator);
			group->unknown18 = data.unknown60.count;
			group->unknown20 = data.unknown60.unknown8;
			group->unknown28 = data.unknown50;
			group->unknown30 = reinterpret_cast<target::MapEntsUnknown5B0Record48Entry*>(data.unknown58);
			std::memcpy(&group->unknown38, &data.unknown78, sizeof(group->unknown38));

			result.unknown30 = 1;
			result.unknown38 = group;
		}

		target::MapEntsUnknown860Record* convert_unknown_860(const MapEntsUnknown860Record* records, const unsigned int count,
			utils::memory::allocator& allocator)
		{
			if (!records || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::MapEntsUnknown860Record>(count);
			for (auto i = 0u; i < count; i++)
			{
				std::memcpy(result[i].unknown8, records[i].unknown0, sizeof(result[i].unknown8));
				result[i].unknown20 = records[i].unknown18;
				result[i].unknown28 = records[i].unknown20;
			}
			return result;
		}

		void set_water_grid_size(const MapEnts& asset, target::MapEnts& result)
		{
			std::uint32_t tile_size{};
			std::memcpy(&tile_size, asset.unknown8B4 + 4, sizeof(tile_size));
			const std::uint32_t grid_size = tile_size == 64 ? 384 : tile_size * 8; // TODO: survey of 6 maps
			std::memcpy(result.unknown8AC + 8, &grid_size, sizeof(grid_size));
		}

		void convert_wave_layers(const MapEntsUnknown218& source, target::MapEntsUnknown218& result, utils::memory::allocator& allocator)
		{
			const auto count = source.waveLayers ? source.waveLayerCount : 0;
			const auto layers = allocator.allocate_array<target::WaterWaveLayer>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& layer = source.waveLayers[i];
				auto& converted = layers[i];
				converted.enabled = true;
				converted.layerIndex = static_cast<unsigned char>(i);
				std::memcpy(converted.unknown4, layer.unknown0, sizeof(converted.unknown4));
				converted.angle = layer.angle;
				converted.unknown10 = layer.unknown14;
				std::memcpy(converted.unknown18, layer.unknown18, sizeof(converted.unknown18));
				converted.remapMin = layer.remapScale ? -layer.remapBias / layer.remapScale : 0.0f;
				converted.remapMax = converted.remapMin + (layer.remapScale ? 1.0f / layer.remapScale : 1.0f);
				converted.remapOutput = layer.remapScale ? 1.0f : 0.0f;
				std::memcpy(converted.unknown34, layer.unknown30, sizeof(converted.unknown34));
				converted.angleDegrees = layer.angleDegrees;
			}

			result.unknown70 = count;
			result.unknown74 = 0;
			result.unknown78 = count ? reinterpret_cast<char*>(layers) : nullptr;
		}

		void convert_water_dynamics(const GfxWaterDynamics& source, target::GfxWaterDynamics& result)
		{
			static_assert(offsetof(target::GfxWaterDynamics, particleLayers) == offsetof(GfxWaterDynamics, waveLayers));
			static_assert(sizeof(target::GfxWaterDynamics::unknown318) + sizeof(target::GfxWaterDynamics) - offsetof(target::GfxWaterDynamics, unknown320) == sizeof(source.unknown304));

			std::memcpy(&result, &source, offsetof(GfxWaterDynamics, waveLayers));
			std::memset(result.unknown8, 0, sizeof(result.unknown8));

			for (auto i = 0u; i < std::size(source.waveLayers); i++)
			{
				const auto& layer = source.waveLayers[i];
				auto& converted = result.particleLayers[i];
				const float header[]{0.0f, layer.amplitude, layer.scale[0] ? layer.scale[0] : 1.0f, layer.scale[1] ? layer.scale[1] : 1.0f};
				std::memcpy(converted.unknown0, header, sizeof(converted.unknown0));
				std::memcpy(converted.unknown10 + 8, layer.rotation, 8);
				std::memcpy(converted.unknown20, layer.rotation + 2, sizeof(converted.unknown20));
				std::memcpy(converted.unknown28, layer.unknown24, sizeof(layer.unknown24));
				std::memcpy(converted.unknown28 + 0x10, layer.unknown38, sizeof(layer.unknown38));
			}

			const float defaults[]{0.0f, 0.001f, -0.0f, 0.0f, 1.0f};
			auto* const output = reinterpret_cast<char*>(&result);
			std::memcpy(result.unknown204, defaults, sizeof(defaults));
			std::memcpy(output + offsetof(target::GfxWaterDynamics, unknown204) + sizeof(defaults), source.unknown204, sizeof(source.unknown204));
			std::memcpy(output + 0x308, source.unknown2F0, sizeof(source.unknown2F0));
			std::memcpy(output + offsetof(target::GfxWaterDynamics, unknown318), source.unknown304, sizeof(source.unknown304));
		}

		void convert_water_bodies(const MapEnts& asset, target::MapEnts& result, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::MapEntsUnknown218) == sizeof(MapEntsUnknown218));

			convert_wave_layers(asset.unknown920, result.unknown918, allocator);
			if (!asset.unknown810 || !asset.unknown808)
			{
				return;
			}

			result.unknown808 = allocator.allocate_array<target::MapEntsUnknown218>(asset.unknown808);
			for (auto i = 0u; i < asset.unknown808; i++)
			{
				std::memcpy(&result.unknown808[i], &asset.unknown810[i], sizeof(MapEntsUnknown218));
				convert_wave_layers(asset.unknown810[i], result.unknown808[i], allocator);
			}

			if (!asset.waterDynamics)
			{
				return;
			}

			result.waterDynamics = allocator.allocate_array<target::GfxWaterDynamics>(asset.unknown898);
			for (auto i = 0u; i < asset.unknown898; i++)
			{
				convert_water_dynamics(asset.waterDynamics[i], result.waterDynamics[i]);
			}
		}

		target::MapEnts* convert(MapEnts* asset, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::MapEnts, unknown5B0) == offsetof(MapEnts, unknown5B0));
			static_assert(offsetof(target::MapEnts, unknown8AC) - offsetof(target::MapEnts, unknown630) == offsetof(MapEnts, unknown8B4) - offsetof(MapEnts, unknown638));
			static_assert(offsetof(target::MapEnts, waterDynamics) - offsetof(target::MapEnts, unknown8B8) == offsetof(MapEnts, unknown8DC) - offsetof(MapEnts, unknown8BC));
			static_assert(sizeof(target::MapEnts) - offsetof(target::MapEnts, waterDynamics) == sizeof(MapEnts) - offsetof(MapEnts, waterDynamics));

			const auto result = allocator.allocate<target::MapEnts>();
			std::memcpy(result, asset, offsetof(MapEnts, unknown5B0));
			std::memcpy(&result->unknown630, &asset->unknown638, offsetof(MapEnts, unknown8BC) - offsetof(MapEnts, unknown638));
			std::memcpy(&result->unknown8B8, &asset->unknown8BC, offsetof(MapEnts, unknown8DC) - offsetof(MapEnts, unknown8BC));
			std::memcpy(&result->waterDynamics, &asset->waterDynamics, sizeof(MapEnts) - offsetof(MapEnts, waterDynamics));
			set_water_grid_size(*asset, *result);
			convert_water_bodies(*asset, *result, allocator);

			result->spawnList.records = convert_spawns(asset->spawnList, allocator);
			convert_unknown_5b0(asset->unknown5B0, result->unknown5B0, allocator);
			result->unknown858 = convert_unknown_860(asset->unknown860, asset->unknown858, allocator);

			if (!result->transientZoneCount || !result->transientZones)
			{
				const auto trzone = allocator.allocate<target::MapEntsTrZone>();
				trzone->name.value = result->name.value;
				target::map_ents_tr_zone::dump(trzone);
				add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_ENTS_TRZONE), target::xhash_name(trzone->name));

				result->transientZoneCount = 1;
				result->transientZones = allocator.allocate_array<target::MapEntsTrZone*>(1);
				result->transientZones[0] = trzone;
			}
			return result;
		}

		target::MapEntsTrZone* convert(MapEntsTrZone* asset, utils::memory::allocator& allocator)
		{
			const auto& source = asset->clientTrigger;
			const auto count = source.trigger.count;

			const auto result = allocator.allocate<target::MapEntsTrZone>();
			result->name.value = asset->name.value;
			std::memcpy(result->unknown8, asset->unknown8, sizeof(result->unknown8));
			std::memcpy(result->unknown120, asset->unknown108, sizeof(result->unknown120));

			auto& triggers = result->clientTrigger;
			static_assert(offsetof(target::TrZoneClientTriggers, unknownD0) == offsetof(TrZoneClientTriggers, unknownD0));
			std::memcpy(&triggers, &source, offsetof(TrZoneClientTriggers, parent) + sizeof(source.parent));

			if (source.triggerType && count)
			{
				triggers.triggerType = allocator.allocate_array<unsigned int>(count);
				for (auto i = 0u; i < count; i++)
				{
					triggers.triggerType[i] = source.triggerType[i];
				}
			}

			triggers.detailSoundBank = reinterpret_cast<target::SndBankTransient**>(source.detailSoundBank);

			if (count)
			{
				triggers.unknownF0 = allocator.allocate_array<unsigned short>(count);
				std::fill_n(triggers.unknownF0, count, static_cast<unsigned short>(0xFFFF));
			}

			triggers.linkTo = reinterpret_cast<target::ClientEntityLinkToDef**>(source.linkTo);
			triggers.spatialTree = reinterpret_cast<target::SpatialPartition_Tree*>(source.spatialTree);
			triggers.unknown108 = source.unknownF0;
			return result;
		}
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::map_ents::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_ENTS), target::get_asset_name(target::ASSET_TYPE_MAP_ENTS, converted));
	}

	void dump(MapEntsTrZone* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::map_ents_tr_zone::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_ENTS_TRZONE), target::get_asset_name(target::ASSET_TYPE_MAP_ENTS_TRZONE, converted));
	}
}
