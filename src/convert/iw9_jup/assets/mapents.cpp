#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"

namespace zonetool::iw9::converter::jup::mapents
{
	namespace
	{
		namespace target = zonetool::jup;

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

		target::MapEnts* convert(MapEnts* asset, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::MapEnts, unknown5B0) == offsetof(MapEnts, unknown5B0));
			static_assert(sizeof(MapEnts) - offsetof(MapEnts, unknown638) == sizeof(target::MapEnts) - offsetof(target::MapEnts, unknown630));
			static_assert(offsetof(target::MapEnts, unknown858) - offsetof(target::MapEnts, unknown630) == offsetof(MapEnts, unknown860) - offsetof(MapEnts, unknown638));

			const auto result = allocator.allocate<target::MapEnts>();
			std::memcpy(result, asset, offsetof(MapEnts, unknown5B0));
			std::memcpy(&result->unknown630, &asset->unknown638, sizeof(MapEnts) - offsetof(MapEnts, unknown638));

			result->spawnList.records = convert_spawns(asset->spawnList, allocator);
			convert_unknown_5b0(asset->unknown5B0, result->unknown5B0, allocator);
			result->unknown858 = convert_unknown_860(asset->unknown860, asset->unknown858, allocator);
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

			if (source.detailSoundBank && count)
			{
				const auto dropped = std::count_if(source.detailSoundBank, source.detailSoundBank + count, [](const auto* bank) { return bank != nullptr; });
				triggers.detailSoundBank = allocator.allocate_array<target::SndBankTransient*>(count);
				if (dropped)
				{
					ZONETOOL_WARNING("map_ents_trzone: %zu detail sound bank references are dropped", static_cast<std::size_t>(dropped)); // TODO: convert iw9 transient banks
				}
			}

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
