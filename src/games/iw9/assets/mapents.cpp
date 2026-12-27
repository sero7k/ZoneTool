#include <std_include.hpp>
#include "mapents.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_block_stream(Walk& walk, const XFileBlock block, T*& field, const std::uint32_t alignment, const std::size_t element_size, const std::size_t count)
		{
			walk.push_stream(block);
			walk_bytes(walk, field, element_size * count, alignment);
			if (block == XFILE_BLOCK_TEMP || block == XFILE_BLOCK_TEMP_PRELOAD)
			{
				auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
				walk.keep_temp(bytes, element_size * count);
			}
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_unknown_18(Walk& walk, MapEntsUnknown18& data)
		{
			walk_bytes(walk, data.unknown0, 8 * data.unknown10, 3);
			walk_bytes(walk, data.unknown8, 0x18 * data.unknown10, 3);
		}

		template <typename Walk>
		void walk_word_list_forest(Walk& walk, MapEntsWordListForest& forest)
		{
			const auto trees = walk.array(forest.trees, forest.count, 7);
			if (!trees)
			{
				return;
			}

			for (auto i = 0u; i < forest.count; i++)
			{
				if (const auto lists = walk.array(trees[i].lists, trees[i].count, 7))
				{
					for (auto j = 0u; j < trees[i].count; j++)
					{
						walk.array(lists[j].words, lists[j].unknown8, 3);
					}
				}
			}
		}

		template <typename Walk>
		void walk_sound_list(Walk& walk, MapEntsSoundList*& field)
		{
			const auto list = walk.array(field, 1, 7);
			if (!list)
			{
				return;
			}

			if (const auto records = walk.array(list->records, list->count, 7))
			{
				for (auto i = 0u; i < list->count; i++)
				{
					if (const auto data = walk.array(records[i].data, 1, 7))
					{
						walk.asset(ASSET_TYPE_SNDMODIFIER, data->modifier);
					}

					walk.asset(ASSET_TYPE_SNDASSET, records[i].asset);
				}
			}
		}

		template <typename Walk, typename T>
		void walk_sound_users(Walk& walk, T*& field, const unsigned int count)
		{
			if (const auto records = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_sound_list(walk, records[i].sounds);
				}
			}
		}

		template <typename Walk>
		void walk_entity_table(Walk& walk, MapEntsEntityTable& table)
		{
			walk_bytes(walk, table.items, 4 * table.itemCount, 3);
			walk_bytes(walk, table.keys, 8 * table.keyCount, 7);
			walk_bytes(walk, table.guids, 0x10 * table.guidCount, 3);
			walk_bytes(walk, table.vectors, 0xC * table.vectorCount, 3);
			walk_bytes(walk, table.stringPool, 1 * table.stringPoolSize, 0);
		}

		template <typename Walk>
		void walk_spawn_list(Walk& walk, MapEntsSpawnList& list)
		{
			if (const auto records = walk.array(list.records, list.count, 3))
			{
				for (auto i = 0u; i < list.count; i++)
				{
					walk.script_string(records[i].unknown4);
					walk.script_string(records[i].unknown8);
					walk.script_string(records[i].unknownC);
				}
			}
		}

		template <typename Walk>
		void walk_spline_list(Walk& walk, MapEntsSplineList& list)
		{
			const auto splines = walk.array(list.splines, list.count, 7);
			if (!splines)
			{
				return;
			}

			for (auto i = 0u; i < list.count; i++)
			{
				if (const auto points = walk.array(splines[i].points, splines[i].pointCount, 3))
				{
					for (auto j = 0u; j < splines[i].pointCount; j++)
					{
						walk.script_string(points[j].unknown8);
						walk.script_string(points[j].unknownC);
						walk.script_string(points[j].unknown10);
						walk.script_string(points[j].unknown14);
					}
				}
			}
		}

		template <typename Walk>
		void walk_unknown_3c0(Walk& walk, MapEntsUnknown3C0& data)
		{
			if (const auto instances = walk.array(data.instances, data.instanceCount, 7))
			{
				for (auto i = 0u; i < data.instanceCount; i++)
				{
					walk.asset(ASSET_TYPE_SCRIPTABLE, instances[i].def);
					walk.script_string(instances[i].classname);
					walk.script_string(instances[i].target);
					walk.script_string(instances[i].targetname);
					walk.script_string(instances[i].script_linkname);
					walk.script_string(instances[i].script_linkto);
					walk.script_string(instances[i].script_noteworthy);
					walk.script_string(instances[i].unknown38);
				}
			}

			walk_word_list_forest(walk, data.unknown50);
			walk_bytes(walk, data.unknownE0.unknown8, 8 * data.unknownE0.unknown4, 3);
			walk_bytes(walk, data.unknownF0.unknown8, 8 * data.unknownF0.unknown4, 3);

			if (const auto unknown = walk.array(data.unknown100, 1, 7))
			{
				walk_unknown_18(walk, *unknown);
			}

			walk_bytes(walk, data.unknown110, 0x10 * data.unknown108, 3);
			walk_bytes(walk, data.unknown120, 0x10 * data.unknown118, 3);
			walk_bytes(walk, data.unknown130, 8 * data.unknown128, 3);
			walk_bytes(walk, data.unknown140, 8 * data.unknown138, 3);

			if (const auto records = walk.array(data.unknown150, data.unknown160, 7))
			{
				for (auto i = 0u; i < data.unknown160; i++)
				{
					walk_bytes(walk, records[i].unknown10, 8 * records[i].unknown20, 3);
					walk.array(records[i].unknown18, records[i].unknown20, 1);
				}
			}

			walk_spatial_tree(walk, data.unknown158);
			walk_bytes(walk, data.unknown168, 0xC * data.unknown170, 3);
		}

		template <typename Walk>
		void walk_unknown_548(Walk& walk, MapEntsUnknown548& data)
		{
			walk_bytes(walk, data.unknown8, 0x10 * data.unknown0, 7);

			if (const auto records = walk.array(data.unknown18, data.unknown10, 7))
			{
				for (auto i = 0u; i < data.unknown10; i++)
				{
					walk.asset(ASSET_TYPE_SCRIPTABLE, records[i].def);
				}
			}

			walk_bytes(walk, data.unknown28, 0x10 * data.unknown20, 7);
			walk_bytes(walk, data.unknown38, 0x20 * data.unknown30, 7);
		}

		template <typename Walk>
		void walk_unknown_590(Walk& walk, MapEntsUnknown590& data)
		{
			if (const auto records = walk.array(data.unknown8, data.unknown0, 7))
			{
				for (auto i = 0u; i < data.unknown0; i++)
				{
					walk.script_string(records[i].name);
				}
			}

			walk_bytes(walk, data.unknown18, 8 * data.unknown10, 7);
		}

		template <typename Walk>
		void walk_unknown_5b0(Walk& walk, MapEntsUnknown5B0& data)
		{
			if (const auto records = walk.array(data.unknown8, data.unknown0, 7))
			{
				for (auto i = 0u; i < data.unknown0; i++)
				{
					walk.string(records[i].name);
				}
			}

			walk_bytes(walk, data.unknown18, 0x14 * data.unknown10, 3);

			if (const auto pairs = walk.array(data.unknown28, data.unknown20, 7))
			{
				for (auto i = 0u; i < data.unknown20; i++)
				{
					walk.array(pairs[i].unknown8, pairs[i].unknown0, 1);
				}
			}

			if (const auto records = walk.array(data.unknown38, data.unknown30, 7))
			{
				for (auto i = 0u; i < data.unknown30; i++)
				{
					auto& record = records[i];
					walk.string(record.name);
					walk_bytes(walk, record.unknown10, 0x20 * record.unknownA, 3);

					if (const auto entries = walk.array(record.unknown20, record.unknown18, 7))
					{
						for (auto j = 0u; j < record.unknown18; j++)
						{
							walk.array(entries[j].unknown8, entries[j].unknown2, 1);
							walk.array(entries[j].unknown18, entries[j].unknown10, 1);
						}
					}
				}
			}

			walk.array(data.unknown40.unknown8, data.unknown40.count, 3);

			if (const auto records = walk.array(data.unknown58, data.unknown50, 7))
			{
				for (auto i = 0u; i < data.unknown50; i++)
				{
					walk.string(records[i].name);
					walk_bytes(walk, records[i].unknown10, 1 * data.unknown0, 0);
				}
			}

			walk.array(data.unknown60.unknown8, data.unknown60.count, 1);
			walk_word_list_forest(walk, data.unknown78);
		}

		template <typename Walk>
		void walk_asset_lists(Walk& walk, MapEntsAssetLists& lists)
		{
			walk_asset_array(walk, ASSET_TYPE_SCRIPTABLE, lists.scriptables, lists.scriptableCount);
			walk_asset_array(walk, ASSET_TYPE_XANIM_DYNAMICBONES, lists.dynamicBones, lists.dynamicBonesCount);
			walk_asset_array(walk, ASSET_TYPE_XANIM_PROCEDURALBONES, lists.proceduralBones, lists.proceduralBonesCount);
		}

		template <typename Walk>
		void walk_effects(Walk& walk, MapEntsEffects& effects)
		{
			if (const auto records = walk.array(effects.oneshotEffects, effects.oneshotEffectCount, 7))
			{
				for (auto i = 0u; i < effects.oneshotEffectCount; i++)
				{
					walk_sound_list(walk, records[i].sounds);
					walk.asset(ASSET_TYPE_VFX, records[i].vfx);
				}
			}

			walk_spatial_tree(walk, effects.oneshotEffectsTree);
			walk.array(effects.unknown20, effects.unknown18, 3);

			if (const auto records = walk.array(effects.unknown30, effects.unknown28, 7))
			{
				for (auto i = 0u; i < effects.unknown28; i++)
				{
					walk_sound_list(walk, records[i].sounds);
					walk.asset(ASSET_TYPE_VFX, records[i].vfx);
					walk.script_string(records[i].unknown38);
				}
			}

			walk_sound_users(walk, effects.unknown40, effects.unknown38);
			walk_sound_users(walk, effects.unknown50, effects.unknown48);
			walk_sound_users(walk, effects.unknown60, effects.unknown58);
			walk_sound_users(walk, effects.unknown70, effects.unknown68);
			walk_spatial_tree(walk, effects.unknown78);

			if (const auto records = walk.array(effects.unknown88, effects.unknown80, 7))
			{
				for (auto i = 0u; i < effects.unknown80; i++)
				{
					walk_sound_list(walk, records[i].sounds);
					walk.asset(ASSET_TYPE_VFX, records[i].vfx);
				}
			}

			walk_spatial_tree(walk, effects.unknown90);

			if (const auto pairs = walk.array(effects.unknownA0, effects.unknown98, 3))
			{
				for (auto i = 0u; i < effects.unknown98; i++)
				{
					walk.script_string(pairs[i].unknown0);
					walk.script_string(pairs[i].unknown4);
				}
			}

			walk.array(effects.unknownB0, effects.unknownA8, 1);
		}

		template <typename Walk>
		void walk_unknown_218(Walk& walk, MapEntsUnknown218& data)
		{
			walk.string(data.unknown0);
			walk.string(data.unknown18);
			walk.string(data.unknown20);
			walk.array(data.unknown38, data.unknown34, 3);
			walk.array(data.unknown48, data.unknown40, 3);
			walk.array(data.unknown58, data.unknown50, 3);

			if (const auto unknown = walk.array(data.unknown68, 1, 7))
			{
				walk_bytes(walk, unknown->unknown60, 0x34 * unknown->unknown58, 3);
			}

			walk_bytes(walk, data.waveLayers, 0x3C * data.waveLayerCount, 3);
			walk_bytes(walk, data.unknown88, 0xC * data.unknown80, 3);
			walk.array(data.unknown90, data.unknown84, 1);
			walk.array(data.unknownF8, data.unknownEC, 3);
			walk_bytes(walk, data.unknown108, 1 * data.unknown100, 0);

			if (const auto records = walk.array(data.unknown110, data.unknownF0, 7))
			{
				for (auto i = 0u; i < data.unknownF0; i++)
				{
					auto& record = records[i];
					walk_bytes(walk, record.unknown10, 1 * record.unknownC, 0);
					walk_bytes(walk, record.unknown20, 1 * record.unknown18, 0);
					walk.array(record.unknown30, record.unknown28, 3);
					walk_bytes(walk, record.unknown40, 1 * record.unknown38, 0);
				}
			}

			walk.array(data.unknown180, data.unknown174, 3);
			walk_bytes(walk, data.unknown190, 1 * data.unknown188, 0);

			if (const auto records = walk.array(data.unknown198, data.unknown178, 7))
			{
				for (auto i = 0u; i < data.unknown178; i++)
				{
					walk.array(records[i].unknown10, records[i].unknown8, 0);
				}
			}

			walk.array(data.unknown1F0, data.unknown1E4, 3);
			walk_bytes(walk, data.unknown200, 1 * data.unknown1F8, 0);

			if (const auto records = walk.array(data.unknown208, data.unknown1E8, 7))
			{
				for (auto i = 0u; i < data.unknown1E8; i++)
				{
					auto& record = records[i];
					walk_bytes(walk, record.unknown38, 1 * record.unknown34, 0);
					walk_bytes(walk, record.unknown48, 1 * record.unknown40, 0);
					walk_bytes(walk, record.unknown58, 1 * record.unknown30, 0);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_b70(Walk& walk, MapEntsUnknownB70*& field)
		{
			const auto data = walk.array(field, 1, 7);
			if (!data)
			{
				return;
			}

			walk_bytes(walk, data->unknown10, 0x10 * data->unknown0, 0);
			walk_bytes(walk, data->unknown18, 0x10 * data->unknown4, 0);
			walk_bytes(walk, data->unknown20, 0x22 * data->unknown8, 1);
			walk.array(data->unknown28, data->unknownC, 3);
			walk.array(data->unknown30, data->unknown0, 3);
		}

		template <typename Walk>
		void walk_map_ents(Walk walk, MapEnts& asset)
		{
			walk_entity_table(walk, asset.entityTable);
			walk_map_ents_unknown_48(walk, asset.unknown48);
			walk_bytes(walk, asset.unknownA8.unknown8, 0x20 * asset.unknownA8.unknown0, 3);
			walk_spawn_list(walk, asset.spawnList);
			walk_spline_list(walk, asset.splineList);
			walk.array(asset.havokEntsShapeData, asset.havokEntsShapeDataSize, 15);

			if (const auto cmodels = walk.array(asset.cmodels, asset.numSubModels, 7))
			{
				for (auto i = 0u; i < asset.numSubModels; i++)
				{
					walk.asset(ASSET_TYPE_PHYSICSASSET, cmodels[i].physicsAsset);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MAP_ENTS_TRZONE, asset.transientZones, asset.transientZoneCount);
			walk_bytes(walk, asset.unknown108, 8 * asset.unknownA0, 3);
			walk_asset_array(walk, ASSET_TYPE_EDGE_LIST, asset.edgeLists, asset.numEdgeLists);
			walk_spatial_tree(walk, asset.edgeListSpatialTree);

			if (const auto models = walk.array(asset.clientModels, asset.numClientModels, 7))
			{
				for (auto i = 0u; i < asset.numClientModels; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, models[i].model);
					walk.script_string(models[i].animationTreeName);
					walk.asset(ASSET_TYPE_XANIMPARTS, models[i].animation);
					walk.script_string(models[i].name);
				}
			}

			walk.array(asset.dynEntListIds, asset.dynEntityListsCount, 1);

			for (auto& field : asset.unknown368)
			{
				if (const auto data = walk.array(field, 1, 7))
				{
					if (const auto unknown = walk.array(data->unknown0, 1, 7))
					{
						walk_unknown_18(walk, *unknown);
					}

					walk.array(data->unknown8, data->unknown28, 3);
				}
			}

			for (auto& field : asset.unknown378)
			{
				if (const auto data = walk.array(field, 1, 7))
				{
					if (const auto lists = walk.array(data->lists, data->count, 7))
					{
						for (auto i = 0u; i < data->count; i++)
						{
							walk.array(lists[i].words, lists[i].unknown8, 3);
						}
					}
				}
			}

			walk_word_list_forest(walk, asset.unknown390);
			walk_word_list_forest(walk, asset.unknown3A0);

			if (const auto records = walk.array(asset.unknown3B8, asset.unknown3B0, 3))
			{
				for (auto i = 0u; i < asset.unknown3B0; i++)
				{
					walk.script_string(records[i].name);
				}
			}

			walk_unknown_3c0(walk, asset.unknown3C0);
			walk_unknown_5b0(walk, asset.unknown5B0);
			walk_unknown_548(walk, asset.unknown548);
			walk_unknown_590(walk, asset.unknown590);
			walk_asset_lists(walk, asset.unknown638);
			walk_asset_lists(walk, asset.unknown668);
			walk_effects(walk, asset.effects);

			if (const auto pairs = walk.array(asset.unknown758.records, asset.unknown758.count, 3))
			{
				for (auto i = 0u; i < asset.unknown758.count; i++)
				{
					walk.script_string(pairs[i].unknown0);
					walk.script_string(pairs[i].unknown4);
				}
			}

			walk.script_strings(asset.unknown770, asset.unknown768);

			if (const auto records = walk.array(asset.unknown778.records, asset.unknown778.count, 3))
			{
				for (auto i = 0u; i < asset.unknown778.count; i++)
				{
					walk.script_string(records[i].unknown18);
					walk.script_string(records[i].unknown1C);
					walk.script_string(records[i].unknown20);
				}
			}

			if (const auto mayhems = walk.array(asset.mayhems, asset.mayhemCount, 7))
			{
				for (auto i = 0u; i < asset.mayhemCount; i++)
				{
					walk.asset(ASSET_TYPE_MAYHEM, mayhems[i].mayhem);
					walk_bytes(walk, mayhems[i].unknown28, 0x1C * 1, 3);
					walk.script_string(mayhems[i].unknown30);
				}
			}

			if (const auto lists = walk.array(asset.decalLists, asset.decalListCount, 7))
			{
				for (auto i = 0u; i < asset.decalListCount; i++)
				{
					if (const auto records = walk.array(lists[i].records, lists[i].count, 7))
					{
						for (auto j = 0u; j < lists[i].count; j++)
						{
							walk.asset(ASSET_TYPE_MATERIAL, records[j].material);
							walk.asset(ASSET_TYPE_DECAL_VOLUME_MASK, records[j].mask);
						}
					}
				}
			}

			if (const auto records = walk.array(asset.unknown7A8.records, asset.unknown7A8.count, 7))
			{
				for (auto i = 0u; i < asset.unknown7A8.count; i++)
				{
					if (const auto points = walk.array(records[i].points, records[i].pointCount, 7))
					{
						for (auto j = 0u; j < records[i].pointCount; j++)
						{
							walk.script_string(points[j].unknown8);
						}
					}

					walk.script_string(records[i].unknown2C);
					walk.script_string(records[i].unknown30);
				}
			}

			walk_bytes(walk, asset.unknown7C0, 0x20 * asset.unknown7B8, 7);
			walk_bytes(walk, asset.unknown7D0, 0x14 * asset.unknown7C8, 3);
			walk_bytes(walk, asset.unknown7E0, 8 * asset.unknown7D8, 3);
			walk_bytes(walk, asset.unknown7F0, 0x10 * asset.unknown7E8, 3);

			if (const auto records = walk.array(asset.unknown800, asset.unknown7F8, 7))
			{
				for (auto i = 0u; i < asset.unknown7F8; i++)
				{
					walk.string(records[i].name);
				}
			}

			if (const auto records = walk.array(asset.unknown810, asset.unknown808, 7))
			{
				for (auto i = 0u; i < asset.unknown808; i++)
				{
					walk_unknown_218(walk, records[i]);
				}
			}

			walk.array(asset.unknown820, asset.unknown818, 3);

			if (const auto records = walk.array(asset.unknown830, asset.unknown828, 7))
			{
				for (auto i = 0u; i < asset.unknown828; i++)
				{
					walk_bytes(walk, records[i].unknown18, 0x18 * records[i].unknown14, 3);
				}
			}

			if (const auto records = walk.array(asset.unknown840, asset.unknown838, 7))
			{
				for (auto i = 0u; i < asset.unknown838; i++)
				{
					walk_bytes(walk, records[i].unknown30, 3 * records[i].unknown28, 0);
					walk_bytes(walk, records[i].unknown40, 1 * records[i].unknown38, 0);
				}
			}

			walk_bytes(walk, asset.unknown850, 8 * asset.unknown848, 3);

			if (const auto records = walk.array(asset.unknown860, asset.unknown858, 7))
			{
				for (auto i = 0u; i < asset.unknown858; i++)
				{
					walk_bytes(walk, records[i].unknown20, 0x24 * records[i].unknown18, 3);
				}
			}

			walk_spatial_tree(walk, asset.unknown880);
			walk_asset_array(walk, ASSET_TYPE_VECTORFIELD, asset.vectorFields, asset.vectorFieldCount);
			walk_asset_array(walk, ASSET_TYPE_WATERVIS, asset.waterVis, asset.waterVisCount);
			walk.array(asset.unknown8A8, asset.unknown898, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, asset.waterDynamics, 3, sizeof(GfxWaterDynamics), asset.unknown898);
			walk_bytes(walk, asset.unknown8E8, 8 * asset.unknown898, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, asset.unknown8F0, 3, 0x24, asset.unknown8BC);
			walk_bytes(walk, asset.unknown8F8, 0x10 * asset.unknown8BC, 3);
			walk.array(asset.unknown900, asset.unknown8C4 + asset.unknown8C0, 1);
			walk.array(asset.unknown908, asset.unknown8C8, 1);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, asset.unknown910, 3, 0x18, asset.unknown8B0);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, asset.unknown918, 3, 0x24, asset.unknown858);
			walk_unknown_218(walk, asset.unknown920);
			walk_bytes(walk, asset.unknownB38, 0x24 * asset.unknown8D0, 3);
			walk_bytes(walk, asset.unknownB40, 0x1C * asset.unknown898, 3);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, asset.unknownB48, 3, 0x10, asset.unknown8D4);
			walk.push_stream(XFILE_BLOCK_TEMP_PRELOAD);
			walk.array(asset.unknownB50, asset.unknown8D8, 3);
			walk.keep_temp(asset.unknownB50, asset.unknown8D8);
			walk.pop_stream();
			walk_unknown_b70(walk, asset.unknownB70);
		}

		template <typename Walk>
		void walk_map_ents_tr_zone(Walk walk, MapEntsTrZone& asset)
		{
			auto& triggers = asset.clientTrigger;
			auto& map_triggers = triggers.trigger;
			walk.array(map_triggers.models, map_triggers.count, 3);
			walk.array(map_triggers.hulls, map_triggers.hullCount, 3);
			walk.array(map_triggers.slabs, map_triggers.slabCount, 3);

			const auto count = map_triggers.count;
			walk.array(triggers.triggerString, triggers.triggerStringLength, 0);
			walk.array(triggers.visionSetTriggers, count, 1);
			walk.array(triggers.triggerType, count, 1);
			walk.array(triggers.origins, count, 3);
			walk.array(triggers.scriptDelay, count, 3);
			walk.array(triggers.priority, count, 3);
			walk.array(triggers.unknown68, (count + 7) >> 3, 0);
			walk.array(triggers.audioTriggers, count, 1);
			walk.array(triggers.unknown78, count, 3);
			walk.array(triggers.blendLookup, count, 1);
			walk.array(triggers.npcTriggers, count, 1);
			walk_asset_array(walk, ASSET_TYPE_SOUND_BANK_TRANSIENT, triggers.detailSoundBank, count);
			walk.array(triggers.audioRvbPanInfo, count, 3);
			walk.array(triggers.unknownA8, triggers.unknownA8Count, 7);
			walk.array(triggers.unknownB0, count, 1);
			walk.array(triggers.unknownC0, triggers.unknownC0Count * 0x34, 3);
			walk.array(triggers.unknownD0, triggers.unknownD0Count, 3);
			walk.array(triggers.parent, count, 1);

			if (const auto links = walk.array(triggers.linkTo, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(links[i], 1, 3);
				}
			}

			if (const auto tree = walk.array(triggers.spatialTree, 1, 7))
			{
				walk.array(tree->tree, tree->treeSize, 0);
				walk.array(tree->alwaysList, tree->alwaysListLength, 3);
			}

			walk.array(triggers.unknownF0, count, 0);
		}
	}

	void map_ents::read(zone_reader& reader, MapEnts* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_ents(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void map_ents::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_ents(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void map_ents::dump(MapEnts* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("mapents\\"s + asset_file_name(xhash_name(asset->name)) + ".mapentsb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_map_ents(dump_walk{dump}, *asset);
		dump.close();
	}

	MapEnts* map_ents::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("mapents\\"s + asset_file_name(name) + ".mapentsb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing mapents \"%s\"...", name.data());

		auto* asset = read.read_single<MapEnts>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_map_ents(parse_script_walk{{read, mem}, this->script_strings_}, *asset);
		read.close();
		return asset;
	}

	void map_ents::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MapEnts>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void map_ents::prepare(zone_buffer* buf, zone_memory*)
	{
		if (!this->referenced())
		{
			walk_map_ents(prepare_walk{buf, this->script_strings_}, *this->asset_);
		}
	}

	void map_ents::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_map_ents(depend_walk{zone}, *this->asset_);
		}
	}

	std::string map_ents::name()
	{
		return this->name_;
	}

	std::int32_t map_ents::type()
	{
		return ASSET_TYPE_MAP_ENTS;
	}

	void map_ents_tr_zone::read(zone_reader& reader, MapEntsTrZone* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_ents_tr_zone(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void map_ents_tr_zone::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_ents_tr_zone(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void map_ents_tr_zone::dump(MapEntsTrZone* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("mapentstrzone\\"s + asset_file_name(xhash_name(asset->name)) + ".mapentstrzoneb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_map_ents_tr_zone(dump_walk{dump}, *asset);
		dump.close();
	}

	MapEntsTrZone* map_ents_tr_zone::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("mapentstrzone\\"s + asset_file_name(name) + ".mapentstrzoneb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing mapentstrzone \"%s\"...", name.data());

		auto* asset = read.read_single<MapEntsTrZone>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_map_ents_tr_zone(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void map_ents_tr_zone::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MapEntsTrZone>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void map_ents_tr_zone::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_map_ents_tr_zone(depend_walk{zone}, *this->asset_);
		}
	}

	std::string map_ents_tr_zone::name()
	{
		return this->name_;
	}

	std::int32_t map_ents_tr_zone::type()
	{
		return ASSET_TYPE_MAP_ENTS_TRZONE;
	}
}
