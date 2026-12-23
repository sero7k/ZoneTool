#include <std_include.hpp>
#include "mapents.hpp"
#include "havok.hpp"
#include "name_hash.hpp"

namespace zonetool::t10::converter::sat::mapents
{
	namespace
	{
		unsigned int count_parts(const MapEntsScriptables& source)
		{
			std::unordered_map<std::uint64_t, unsigned int> missing;
			auto count = source.serverFixedPartCount;
			for (auto i = 0u; i < source.instanceCount; i++)
			{
				if (const auto* def = source.instances[i].def)
				{
					count += def->numParts - def->numServerParts;
					if (!def->numParts)
					{
						missing[def->name.value]++;
					}
				}
			}

			for (const auto& [name, instances] : missing)
			{
				ZONETOOL_WARNING("mapents: scriptable %016llX of %u instances is not loaded, only its server parts are counted", name, instances);
			}
			return count;
		}

		target::MapEntsSpawnList convert_spawn_list(const MapEntsSpawnList& source, utils::memory::allocator& allocator)
		{
			target::MapEntsSpawnList result{};
			result.count = source.count;
			result.records = convert_array<target::MapEntsSpawnRecord>(source.records, source.count, allocator, [&](const MapEntsSpawnRecord& from, target::MapEntsSpawnRecord& to)
			{
				copy_field(to, from);
				const std::uint64_t filter_key = 0x0C336D5742B24DCC;
				const std::span entries(from.entries, from.entryCount);
				if (std::ranges::contains(entries, filter_key, &MapEntsSpawnRecordEntry::key))
				{
					return;
				}

				to.entries = allocator.allocate_array<target::MapEntsSpawnRecordEntry>(from.entryCount + 1);
				std::memcpy(to.entries, from.entries, sizeof(*to.entries) * from.entryCount);
				to.entries[from.entryCount].key = filter_key;
				to.entries[from.entryCount].unknown8 = SL_GetString("none");
				to.entryCount++;
			});
			return result;
		}

		target::MapEntsUnknown4A0Record38 convert_layer(const MapEntsUnknown4A0Record38& source, utils::memory::allocator& allocator)
		{
			target::MapEntsUnknown4A0Record38 result{};
			result.nameHash = name_hash::compute(source.name);
			copy_field(result.unknown8, source.unknown8);
			result.unknownB = source.unknownB;
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown20 = convert_array<target::MapEntsUnknown5B0Record20>(source.unknown20, source.unknown18, allocator, [&](const MapEntsUnknown5B0Record20& from, target::MapEntsUnknown5B0Record20& to)
			{
				std::memcpy(to.unknown0, from.unknown0, sizeof(from.unknown0));
				to.unknown4 = from.unknown2;
				to.unknown8 = convert_array<unsigned int>(from.unknown8, from.unknown2, allocator, [](const unsigned short index, unsigned int& wide)
				{
					wide = index;
				});
				to.unknown10 = from.unknown10;
				to.unknown18 = from.unknown18;
			});
			result.unknown28 = source.unknown28;
			result.unknown30 = source.unknown30;
			return result;
		}
	}

	void convert_scriptables(const MapEntsScriptables& source, target::MapEntsScriptables& result, utils::memory::allocator& allocator)
	{
		result.instanceCount = source.instanceCount;
		result.unknown8 = source.instanceCount;
		result.partCount = count_parts(source);
		result.unknown10 = result.partCount;
		result.serverInstanceCount = source.serverInstanceCount;
		result.serverFixedPartCount = source.serverFixedPartCount;
		result.unknown1C = source.unknown10;
		copy_field(result.physicsLimits, source.physicsLimits);
		result.instances = convert_array<target::MapEntsScriptableInstance>(source.instances, source.instanceCount, allocator, [](const MapEntsScriptableInstance& from, target::MapEntsScriptableInstance& to)
		{
			copy_field(to, from);
			to.unknown54 = from.unknown54 >> 8 | 0x07800006;
		});
		result.unknown78 = source.unknown40;
		result.unknown80 = source.unknown48;
		result.unknown88 = source.unknown50;
		result.unknown90 = source.unknown58;
		copy_field(result.unknown98, source.unknown60);
		copy_field(result.unknownA8, source.unknown70);
		copy_field(result.names, source.names);
		copy_field(result.partition, source.partition);
		result.unknown130 = convert_array<target::MapEntsScriptableLimits>(source.unknownF8, source.unknown100, allocator, [&](const MapEntsScriptableLimits& from, target::MapEntsScriptableLimits& to)
		{
			std::fill(std::begin(to.unknown0), std::end(to.unknown0), from.unknown0);
			to.unknown24 = from.unknown4;
			to.unknown28 = from.unknown8;
		});
		result.unknown138 = source.unknown100;
		result.unknown140 = same_layout<target::MapEntsWordList>(source.unknown110);
		copy_field(result.unknown148, source.unknown118);
	}

	void convert_unknown_4a0(const MapEntsUnknown4A0& source, target::MapEntsUnknown4A0& result, utils::memory::allocator& allocator)
	{
		result.unknown0 = source.unknown0;
		result.unknown8 = convert_array<target::MapEntsUnknown4A0Record40>(source.unknown8, source.unknown0, allocator, [](const MapEntsNamedRecord38& from, target::MapEntsUnknown4A0Record40& to)
		{
			to.nameHash = name_hash::compute(from.name);
			to.unknown8 = from.unknown8;
			to.unknown10 = from.unknownC;
			to.unknown14 = from.unknown10;
			copy_field(to.unknown18, from.unknown14);
			to.unknown38 = from.unknown34;
		});
		result.unknown10 = source.unknown10;
		result.unknown18 = source.unknown18;
		result.unknown20 = source.unknown20;
		result.unknown28 = convert_array<target::MapEntsWordPair>(source.unknown28, source.unknown20, allocator, [&](const MapEntsWordPair& from, target::MapEntsWordPair& to)
		{
			to.unknown0 = from.unknown0;
			to.unknown8 = convert_array<unsigned int>(from.unknown8, from.unknown0, allocator, [](const unsigned short index, unsigned int& wide)
			{
				wide = index;
			});
		});
		result.unknown30 = source.unknown30;
		result.unknown38 = convert_array<target::MapEntsUnknown5B0Record48>(source.unknown38, source.unknown30, allocator, [&](const MapEntsUnknown5B0Record48& from, target::MapEntsUnknown5B0Record48& to)
		{
			copy_field(to, from);
			to.unknown10 = convert_array<target::MapEntsUnknown4A0Record38>(from.unknown10, from.unknown8, allocator, [&](const auto& layer, auto& converted)
			{
				converted = convert_layer(layer, allocator);
			});
		});
		copy_field(result.unknown40, source.unknown40);
		std::memcpy(result.unknown50, source.unknown50, sizeof(source.unknown50));
		result.unknownA0 = same_layout<target::MapEntsWordListForest>(source.unknown98);
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;
		target::MapEnts result{};
		copy_field(result.name, asset->name);
		result.unknown8 = asset->unknown8;
		copy_field(result.unknownC, asset->unknownC);
		result.unknown10 = asset->unknown10;
		result.unknown18 = asset->unknown18;
		copy_field(result.unknown20, asset->unknown20);
		result.unknown28 = asset->unknown28;
		result.unknown30 = same_layout<target::MapEntsUnknown30Record>(asset->unknown30);
		result.spawnList = convert_spawn_list(asset->spawnList, allocator);
		copy_field(result.splineList, asset->splineList);
		const auto shapes = havok::convert_tagfile(asset->havokEntsShapeData, asset->havokEntsShapeDataSize, allocator);
		result.havokEntsShapeDataSize = static_cast<unsigned int>(shapes.size);
		result.havokEntsShapeData = shapes.data;
		result.transientZoneCount = asset->transientZoneCount;
		result.transientZones = reference<target::MapEntsTrZone>(asset->transientZones);
		result.unknown78 = asset->unknown78;
		copy_field(result.unknown80, asset->unknown80);
		result.numEdgeLists = asset->numEdgeLists;
		result.edgeLists = reference<target::MapEdgeList>(asset->edgeLists);
		result.edgeListSpatialTree = same_layout<target::SpatialPartition_Tree>(asset->edgeListSpatialTree);
		result.unknown98 = same_layout<target::MapEntsUnknown18>(asset->unknown98);
		result.numClientModels = asset->numClientModels;
		result.clientModels = same_layout<target::CM_ClientModel>(asset->clientModels);
		copy_field(result.dynEnts, asset->dynEnts);
		result.unknown308 = asset->unknown308;
		result.unknown310 = same_layout<target::MapEntsScriptStringRecord>(asset->unknown310);
		convert_scriptables(asset->scriptables, result.scriptables, allocator);
		copy_field(result.unknown468, asset->unknown438);
		copy_field(result.unknown4B8, asset->unknown488);
		convert_unknown_4a0(asset->unknown4A0, result.unknown4D0, allocator);
		result.mayhemCount = asset->mayhemCount;
		result.mayhems = same_layout<target::MapEntsMayhemRecord>(asset->mayhems);
		result.decalListCount = asset->decalListCount;
		result.decalLists = same_layout<target::MapEntsDecalList>(asset->decalLists);
		result.unknown598 = asset->unknown560;
		result.unknown5A0 = asset->unknown568;
		result.unknown5A8 = asset->unknown570;
		result.unknown5B0 = asset->unknown578;
		result.unknown5B8 = asset->unknown580;
		result.unknown5C0 = asset->unknown588;
		result.unknown5C8 = asset->unknown590;
		result.unknown5D0 = asset->unknown598;
		result.unknown5D8 = asset->unknown5A0;
		result.unknown5E0 = same_layout<target::MapEntsUnknown220>(asset->unknown5A8);
		result.unknown5E8 = asset->unknown5B0;
		result.unknown5F0 = asset->unknown5B8;
		result.unknown5F8 = asset->unknown5C0;
		result.unknown600 = same_layout<target::MapEntsUnknown830Record>(asset->unknown5C8);
		result.unknown608 = asset->unknown5D0;
		result.unknown610 = same_layout<target::MapEntsUnknown840Record>(asset->unknown5D8);
		result.unknown618 = asset->unknown5E0;
		result.unknown620 = asset->unknown5E8;
		result.unknown628 = asset->unknown5F0;
		result.unknown630 = same_layout<target::MapEntsUnknown860Record>(asset->unknown5F8);
		copy_field(result.unknown638, asset->unknown600);
		result.unknown650 = same_layout<target::SpatialPartition_Tree>(asset->unknown618);
		copy_field(result.unknown658, asset->unknown620);
		result.vectorFieldCount = asset->vectorFieldCount;
		result.vectorFields = reference<target::VectorField>(asset->vectorFields);
		result.unknown668 = asset->unknown630;
		result.waterVisCount = asset->waterVisCount;
		result.waterVis = reference<target::WaterVis>(asset->waterVis);
		result.unknown678 = asset->unknown640;
		result.unknown680 = asset->unknown648;
		copy_field(result.unknown684, asset->unknown64C);
		result.unknown690 = asset->unknown658;
		result.unknown694 = asset->unknown65C;
		result.unknown698 = asset->unknown660;
		result.unknown69C = asset->unknown664;
		copy_field(result.unknown6A0, asset->unknown668);
		result.waterRawMeshCount = asset->waterRawMeshCount;
		result.unknown6A8 = asset->unknown670;
		result.unknown6AC = asset->unknown674;
		result.waterDynamics = same_layout<target::GfxWaterDynamics>(asset->waterDynamics);
		result.unknown6B8 = asset->unknown680;
		result.unknown6C0 = asset->unknown690;
		result.unknown6C8 = asset->unknown698;
		result.unknown6D0 = asset->unknown6A0;
		result.unknown6D8 = asset->unknown6A8;
		result.unknown6E0 = asset->unknown6B0;
		copy_field(result.unknown6E8, asset->unknown6B8);
		result.waterRawMeshes = same_layout<target::GfxWaterRawMesh>(asset->waterRawMeshes);
		result.unknown910 = asset->unknown8E0;
		result.unknown918 = asset->unknown8E8;
		result.unknown920 = asset->unknown8F0;
		copy_field(result.unknown928, asset->unknown8F8);
		result.unknown940 = same_layout<target::MapEntsUnknownB70>(asset->unknown910);
		dump_target<target::map_ents>(target::ASSET_TYPE_MAP_ENTS, &result);
	}

	void dump(MapEntsTrZone* asset)
	{
		target::MapEntsTrZone result{};
		copy_field(result, *asset);
		dump_target<target::map_ents_tr_zone>(target::ASSET_TYPE_MAP_ENTS_TRZONE, &result);
	}
}
