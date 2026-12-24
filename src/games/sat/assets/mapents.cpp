#include <std_include.hpp>
#include "mapents.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_unknown_18(Walk& walk, MapEntsUnknown18& data)
		{
			walk_bytes(walk, data.unknown0, 8 * data.unknown10, 3);
			auto& bytes = reinterpret_cast<std::uint8_t*&>(data.unknown8);
			walk.shared_array(bytes, 0x18 * data.unknown10, 3);
		}

		template <typename Walk>
		void walk_word_lists(Walk& walk, MapEntsWordList*& field, const unsigned int count)
		{
			if (const auto lists = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(lists[i].words, lists[i].unknown8, 3);
				}
			}
		}

		template <typename Walk>
		void walk_word_list_forest(Walk& walk, MapEntsWordListForest& forest)
		{
			if (const auto trees = walk.array(forest.trees, forest.count, 7))
			{
				for (auto i = 0u; i < forest.count; i++)
				{
					walk_word_lists(walk, trees[i].lists, trees[i].count);
				}
			}
		}

		template <typename Walk, typename T>
		void walk_script_string_records(Walk& walk, T*& field, const std::size_t count)
		{
			if (const auto records = walk.array(field, count, 3))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk.script_string(records[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_spawn_list(Walk& walk, MapEntsSpawnList& list)
		{
			if (const auto records = walk.array(list.records, list.count, 7))
			{
				for (auto i = 0u; i < list.count; i++)
				{
					auto& record = records[i];
					walk.script_string(record.unknown4);
					walk.script_string(record.unknown8);
					walk.script_string(record.unknownC);

					if (const auto entries = walk.array(record.entries, record.entryCount, 7))
					{
						for (auto j = 0u; j < record.entryCount; j++)
						{
							walk.script_string(entries[j].unknown8);
						}
					}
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
		void walk_dyn_ents(Walk& walk, MapEntsDynEnts& dyn_ents)
		{
			walk.array(dyn_ents.dynEntListIds, dyn_ents.dynEntityListsCount, 1);

			for (auto& field : dyn_ents.unknown220)
			{
				if (const auto data = walk.shared_array(field, 1, 7))
				{
					if (const auto unknown = walk.shared_array(data->unknown0, 1, 7))
					{
						walk_unknown_18(walk, *unknown);
					}

					walk.array(data->unknown8, data->unknown28, 3);
				}
			}

			for (auto& field : dyn_ents.unknown230)
			{
				if (const auto data = walk.array(field, 1, 7))
				{
					walk_word_lists(walk, data->lists, data->count);
				}
			}

			walk_word_list_forest(walk, dyn_ents.unknown248);
		}

		template <typename Walk>
		void walk_scriptables(Walk& walk, MapEntsScriptables& data)
		{
			if (const auto instances = walk.array(data.instances, data.instanceCount, 7))
			{
				for (auto i = 0u; i < data.instanceCount; i++)
				{
					auto& instance = instances[i];
					walk.asset(ASSET_TYPE_SCRIPTABLE, instance.def);
					walk.script_string(instance.classname);
					walk.script_string(instance.target);
					walk.script_string(instance.targetname);
					walk.script_string(instance.script_linkname);
					walk.script_string(instance.script_linkto);
					walk.script_string(instance.script_noteworthy);
					walk.script_string(instance.unknown48);

					if (const auto list = walk.shared_array(instance.unknown58, 1, 7))
					{
						walk.shared_array(list->records, 0x28 * list->count, 7);
					}
				}
			}

			walk_bytes(walk, data.unknown80, 8 * data.unknown78, 3);
			walk_bytes(walk, data.unknown90, 8 * data.unknown88, 3);
			walk_word_list_forest(walk, data.unknown98);

			auto& names = data.names;
			walk_bytes(walk, names.unknown8, 0x10 * names.unknown0, 3);
			walk_bytes(walk, names.unknown18, 8 * names.unknown10, 3);
			walk_script_string_records(walk, names.unknown28, names.unknown20);
			walk_script_string_records(walk, names.unknown38, names.unknown30);
			walk_script_string_records(walk, names.unknown48, names.unknown40);
			walk_script_string_records(walk, names.unknown58, names.unknown50);

			auto& partition = data.partition;
			if (const auto records = walk.array(partition.records, partition.count, 7))
			{
				for (auto i = 0u; i < partition.count; i++)
				{
					walk_bytes(walk, records[i].unknown10, 8 * records[i].unknown20, 3);
					walk.array(records[i].unknown18, records[i].unknown20, 1);
				}
			}

			walk_spatial_tree(walk, partition.tree);
			walk_bytes(walk, data.unknown130, 0x2C * data.unknown138, 3);
			walk_word_lists(walk, data.unknown140, 4);
		}

		template <typename Walk>
		void walk_unknown_4a0(Walk& walk, MapEntsUnknown4A0& data)
		{
			walk_bytes(walk, data.unknown8, 0x40 * data.unknown0, 7);
			walk_bytes(walk, data.unknown18, 0x14 * data.unknown10, 3);

			if (const auto pairs = walk.array(data.unknown28, data.unknown20, 7))
			{
				for (auto i = 0u; i < data.unknown20; i++)
				{
					walk.array(pairs[i].unknown8, pairs[i].unknown0, 3);
				}
			}

			if (const auto groups = walk.array(data.unknown38, data.unknown30, 7))
			{
				for (auto i = 0u; i < data.unknown30; i++)
				{
					auto& group = groups[i];
					if (const auto records = walk.array(group.unknown10, group.unknown8, 7))
					{
						for (auto j = 0u; j < group.unknown8; j++)
						{
							auto& record = records[j];
							walk_bytes(walk, record.unknown10, 0x20 * record.unknownB, 3);

							if (const auto entries = walk.array(record.unknown20, record.unknown18, 7))
							{
								for (auto k = 0u; k < record.unknown18; k++)
								{
									walk.array(entries[k].unknown8, entries[k].unknown4, 3);
									walk.array(entries[k].unknown18, entries[k].unknown10, 1);
								}
							}

							walk.array(record.unknown30, record.unknown28, 1);
						}
					}

					walk.array(group.unknown20, group.unknown18, 1);

					if (const auto entries = walk.array(group.unknown30, group.unknown28, 7))
					{
						for (auto j = 0u; j < group.unknown28; j++)
						{
							walk.string(entries[j].name);
							walk.array(entries[j].unknown10, data.unknown0, 0);
						}
					}

					walk_word_list_forest(walk, group.unknown38);
				}
			}

			walk.array(data.unknown40.unknown8, data.unknown40.count, 3);

			if (const auto forest = walk.array(data.unknownA0, 1, 7))
			{
				walk_word_list_forest(walk, *forest);
			}
		}

		template <typename Walk>
		void walk_unknown_438(Walk& walk, MapEntsUnknown438& data)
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
			walk_bytes(walk, data.unknown48, 0x18 * data.unknown40, 7);
		}

		template <typename Walk>
		void walk_unknown_488(Walk& walk, MapEntsUnknown488& data)
		{
			if (const auto records = walk.array(data.records, data.recordCount, 7))
			{
				for (auto i = 0u; i < data.recordCount; i++)
				{
					walk.script_string(records[i].name);
				}
			}

			walk_bytes(walk, data.unknown0, 8 * data.unknown12, 7);
		}

		template <typename Walk>
		void walk_unknown_220(Walk& walk, MapEntsUnknown220& data)
		{
			walk.string(data.unknown0);
			walk.string(data.unknown18);
			walk.string(data.unknown20);
			walk.array(data.unknown38, data.unknown34, 3);
			walk.array(data.unknown48, data.unknown40, 3);
			walk.array(data.unknown58, data.unknown50, 3);

			if (const auto unknown = walk.array(data.unknown68, 1, 7))
			{
				auto& bytes = reinterpret_cast<std::uint8_t*&>(unknown->unknown60);
				walk.shared_array(bytes, 0x34 * unknown->unknown58, 3);
			}

			walk_bytes(walk, data.unknown78, 0x40 * data.unknown70, 3);
			walk_bytes(walk, data.unknown88, 0xC * data.unknown80, 3);
			walk.array(data.unknown90, data.unknown84, 1);
			walk.array(data.unknownF8, data.unknownEC, 3);
			walk_bytes(walk, data.unknown108, 1 * data.unknown100, 0);

			if (const auto records = walk.array(data.unknown110, data.unknownF0, 7))
			{
				for (auto i = 0u; i < data.unknownF0; i++)
				{
					auto& record = records[i];
					walk_bytes(walk, record.unknown0, 1 * record.unknown2C, 0);
					walk_bytes(walk, record.unknown8, 1 * record.unknown30, 0);
					walk.array(record.unknown10, record.unknown34, 3);
					walk_bytes(walk, record.unknown18, 1 * record.unknown38, 0);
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
					walk_bytes(walk, record.unknown0, 1 * record.unknown4C, 0);
					walk_bytes(walk, record.unknown8, 1 * record.unknown50, 0);
					walk_bytes(walk, record.unknown10, 1 * record.unknown48, 0);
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

		template <typename Walk, typename T>
		void walk_keyed_bytes(Walk& walk, T*& field, const std::size_t size, const std::uint32_t alignment)
		{
			auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
			walk.shared_array(bytes, size, alignment);
		}

		template <typename Walk, typename T>
		void walk_keyed_asset_array(Walk& walk, const XAssetType type, T**& field, const std::size_t count)
		{
			if (const auto assets = walk.shared_array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk.asset(type, assets[i]);
				}
			}
		}

		template <typename Walk, typename T>
		void walk_block_bytes(Walk& walk, const XFileBlock block, T*& field, const std::size_t size, const std::uint32_t alignment)
		{
			auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
			walk.push_stream(block);
			walk.array(bytes, size, alignment);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_game_entities(Walk& walk, MapGameEntities& entities)
		{
			auto& table = entities.entityTable;
			walk.array(table.items, table.itemCount, 3);
			walk.array(table.keys, table.keyCount, 7);
			walk.array(table.guids, table.guidCount, 3);
			walk.array(table.vectors, table.vectorCount, 3);
			walk.array(table.stringPool, table.stringPoolSize, 0);

			if (const auto spawners = walk.array(entities.spawners, entities.spawnerCount, 7))
			{
				for (auto i = 0u; i < entities.spawnerCount; i++)
				{
					auto& spawner = spawners[i];
					if (const auto entries = walk.array(spawner.entries, spawner.entryCount, 7))
					{
						for (auto j = 0u; j < spawner.entryCount; j++)
						{
							walk.script_string(entries[j].unknown8);
						}
					}

					walk.script_string(spawner.unknown2C);
					walk.script_string(spawner.unknown30);
					walk.asset(ASSET_TYPE_AITYPE, spawner.aiType);
				}
			}

			walk_keyed_asset_array(walk, ASSET_TYPE_SCRIPTBRUSHMODEL, entities.scriptBrushModels, entities.scriptBrushModelCount);
		}

		template <typename Walk>
		void walk_game_physics(Walk& walk, MapGamePhysics& physics)
		{
			if (const auto records = walk.shared_array(physics.records, physics.recordCount, 7))
			{
				for (auto i = 0u; i < physics.recordCount; i++)
				{
					walk.asset(ASSET_TYPE_PHYSICSASSET, records[i].physicsAsset);
				}
			}

			walk_keyed_bytes(walk, physics.unknown8, 0x20 * physics.unknown34, 3);
			walk_keyed_bytes(walk, physics.unknown10, 0x14 * physics.unknown38, 3);
			walk_keyed_bytes(walk, physics.unknown18, 0x14 * physics.unknown3C, 3);
			walk_keyed_bytes(walk, physics.unknown20, 0xC * physics.unknown40, 3);
			walk_keyed_bytes(walk, physics.unknown28, 2 * physics.recordCount, 0);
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
						walk.asset(ASSET_TYPE_SOUNDSUBMIX, data->submix);
						walk.asset(ASSET_TYPE_SOUNDSPEAKERMAP, data->speakerMap);
						walk.asset(ASSET_TYPE_SNDFUTZ, data->futz);
						walk.asset(ASSET_TYPE_SOUNDCONE, data->cone);
						walk.asset(ASSET_TYPE_SNDOCCLUSIONSETTING, data->occlusion);
						if (const auto modifiers = walk.array(data->modifiers, 1, 7))
						{
							walk_asset_array(walk, ASSET_TYPE_SNDMODIFIER, modifiers->modifiers, modifiers->count);
						}
					}

					walk_bytes(walk, records[i].unknown10, 0x20, 7);
					walk.asset(ASSET_TYPE_SNDASSET, records[i].asset);
				}
			}

			walk_bytes(walk, list->unknown20, 0xC * list->unknown41, 1);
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
		void walk_effects(Walk& walk, MapFxObjectsData& effects)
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

			walk_bytes(walk, effects.unknownB0, 0x28 * effects.unknownA8, 7);
			walk_spatial_tree(walk, effects.unknownB8);
			if (const auto zones = walk.array(effects.unknownC8, effects.unknownC0, 7))
			{
				for (auto i = 0u; i < effects.unknownC0; i++)
				{
					walk.asset(ASSET_TYPE_WEAPONSNDREFLECTIONZONE, zones[i].zone);
				}
			}

			walk_spatial_tree(walk, effects.unknownD0);
			walk.array(effects.unknownE0, effects.unknownD8, 1);
			walk_bytes(walk, effects.unknownF8, 0x1C * effects.unknownF0, 3);

			if (const auto records = walk.array(effects.unknown100, effects.unknown108, 7))
			{
				for (auto i = 0u; i < effects.unknown108; i++)
				{
					if (const auto entries = walk.array(records[i].entries, records[i].entryCount, 7))
					{
						for (auto j = 0u; j < records[i].entryCount; j++)
						{
							walk.array(entries[j].unknown0, 0x20 * entries[j].unknown0Count, 3);
							walk.array(entries[j].unknown8, entries[j].unknown8Count, 1);
							walk.array(entries[j].unknown10, 0x14 * entries[j].unknown10Count, 3);
						}
					}

					walk.asset(ASSET_TYPE_MATERIAL, records[i].material);
				}
			}
		}
	}

	template <typename Walk>
	void map_fx_objects::walk(Walk walk, MapFxObjects& asset)
	{
		walk_effects(walk, asset.effects);

		if (const auto pairs = walk.array(asset.unknown120.records, asset.unknown120.count, 3))
		{
			for (auto i = 0u; i < asset.unknown120.count; i++)
			{
				walk.script_string(pairs[i].unknown0);
				walk.script_string(pairs[i].unknown4);
			}
		}

		walk.script_strings(asset.unknown138, asset.unknown130);

		if (const auto records = walk.array(asset.unknown140.records, asset.unknown140.count, 3))
		{
			for (auto i = 0u; i < asset.unknown140.count; i++)
			{
				walk.script_string(records[i].unknown18);
				walk.script_string(records[i].unknown1C);
				walk.script_string(records[i].unknown20);
			}
		}
	}

	template class walked_asset<map_fx_objects, MapFxObjects, ASSET_TYPE_MAP_FX_OBJECTS>;

	template <typename Walk>
	void map_game_objects::walk(Walk walk, MapGameObjects& asset)
	{
		if (const auto entities = walk.array(asset.entities, 1, 7))
		{
			walk_game_entities(walk, *entities);
		}

		walk_game_physics(walk, asset.physics);

		if (const auto scriptables = walk.array(asset.scriptables, 1, 7))
		{
			walk_scriptables(walk, *scriptables);
		}

		if (const auto dyn_ents = walk.array(asset.dynEnts, 1, 7))
		{
			walk_dyn_ents(walk, *dyn_ents);
		}

		if (const auto unknown = walk.array(asset.unknown20, 1, 7))
		{
			walk_unknown_4a0(walk, *unknown);
		}

		if (const auto unknown = walk.array(asset.unknown28, 1, 7))
		{
			walk_unknown_438(walk, *unknown);
		}

		if (const auto unknown = walk.array(asset.unknown30, 1, 7))
		{
			walk_unknown_488(walk, *unknown);
		}
	}

	template class walked_asset<map_game_objects, MapGameObjects, ASSET_TYPE_MAP_GAME_OBJECTS>;

	template <typename Walk>
	void map_ents::walk(Walk walk, MapEnts& asset)
	{
		walk_bytes(walk, asset.unknown18, 0x20 * asset.unknown10, 3);

		if (const auto records = walk.array(asset.unknown30, asset.unknown28, 7))
		{
			for (auto i = 0u; i < asset.unknown28; i++)
			{
				walk_bytes(walk, records[i].unknown28, 0x1C, 3);
			}
		}

		walk_spawn_list(walk, asset.spawnList);
		walk_spline_list(walk, asset.splineList);
		walk.array(asset.havokEntsShapeData, asset.havokEntsShapeDataSize, 15);
		walk_asset_array(walk, ASSET_TYPE_MAP_ENTS_TRZONE, asset.transientZones, asset.transientZoneCount);
		walk_bytes(walk, asset.unknown78, 8 * asset.unknown8, 3);
		walk_asset_array(walk, ASSET_TYPE_EDGE_LIST, asset.edgeLists, asset.numEdgeLists);
		walk_spatial_tree(walk, asset.edgeListSpatialTree);

		if (const auto unknown = walk.array(asset.unknown98, 1, 7))
		{
			walk_unknown_18(walk, *unknown);
		}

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

		walk_dyn_ents(walk, asset.dynEnts);
		walk_script_string_records(walk, asset.unknown310, asset.unknown308);
		walk_scriptables(walk, asset.scriptables);
		walk_unknown_4a0(walk, asset.unknown4D0);
		walk_unknown_438(walk, asset.unknown468);
		walk_unknown_488(walk, asset.unknown4B8);

		if (const auto mayhems = walk.shared_array(asset.mayhems, asset.mayhemCount, 7))
		{
			for (auto i = 0u; i < asset.mayhemCount; i++)
			{
				walk.asset(ASSET_TYPE_MAYHEM, mayhems[i].mayhem);
				auto& bytes = reinterpret_cast<std::uint8_t*&>(mayhems[i].unknown8);
				walk.array(bytes, 0x1C, 3);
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

		walk_bytes(walk, asset.unknown5A0, 0x28 * asset.unknown598, 7);
		walk_bytes(walk, asset.unknown5B0, 0x14 * asset.unknown5A8, 3);
		walk_bytes(walk, asset.unknown5C0, 8 * asset.unknown5B8, 3);
		walk_bytes(walk, asset.unknown5D0, 0x10 * asset.unknown5C8, 3);

		if (const auto records = walk.array(asset.unknown5E0, asset.unknown5D8, 7))
		{
			for (auto i = 0u; i < asset.unknown5D8; i++)
			{
				walk_unknown_220(walk, records[i]);
			}
		}

		walk.array(asset.unknown5F0, asset.unknown5E8, 3);

		if (const auto records = walk.array(asset.unknown600, asset.unknown5F8, 7))
		{
			for (auto i = 0u; i < asset.unknown5F8; i++)
			{
				auto& bytes = reinterpret_cast<std::uint8_t*&>(records[i].unknown18);
				walk.array(bytes, 0x18 * records[i].unknown14, 3);
			}
		}

		if (const auto records = walk.array(asset.unknown610, asset.unknown608, 7))
		{
			for (auto i = 0u; i < asset.unknown608; i++)
			{
				auto& first = reinterpret_cast<std::uint8_t*&>(records[i].unknown0);
				walk.shared_array(first, 3 * records[i].unknown38, 0);
				auto& second = reinterpret_cast<std::uint8_t*&>(records[i].unknown8);
				walk.shared_array(second, records[i].unknown3C, 0);
			}
		}

		walk_bytes(walk, asset.unknown620, 8 * asset.unknown618, 3);

		if (const auto records = walk.shared_array(asset.unknown630, asset.unknown628, 7))
		{
			for (auto i = 0u; i < asset.unknown628; i++)
			{
				walk.string(records[i].name);
				walk_bytes(walk, records[i].unknown28, 0x24 * records[i].unknown20, 3);
			}
		}

		walk_spatial_tree(walk, asset.unknown650);
		walk_keyed_asset_array(walk, ASSET_TYPE_VECTORFIELD, asset.vectorFields, asset.vectorFieldCount);
		walk_keyed_asset_array(walk, ASSET_TYPE_WATERVIS, asset.waterVis, asset.waterVisCount);
		walk.shared_array(asset.unknown678, asset.unknown668, 3);
		walk_block_bytes(walk, XFILE_BLOCK_UNKNOWN_14, asset.waterDynamics, sizeof(GfxWaterDynamics) * asset.unknown668, 3);
		walk_bytes(walk, asset.unknown6B8, 8 * asset.unknown668, 3);
		walk_bytes(walk, asset.unknown6C0, 0x10 * asset.unknown690, 3);
		walk.array(asset.unknown6C8, asset.unknown698 + asset.unknown694, 1);
		walk.array(asset.unknown6D0, asset.unknown69C, 1);
		walk_block_bytes(walk, XFILE_BLOCK_UNKNOWN_14, asset.unknown6D8, 0x18 * asset.unknown680, 3);
		walk_block_bytes(walk, XFILE_BLOCK_UNKNOWN_14, asset.unknown6E0, 0x24 * asset.unknown628, 3);
		walk_unknown_220(walk, asset.unknown6E8);
		walk_bytes(walk, asset.waterRawMeshes, sizeof(GfxWaterRawMesh) * asset.waterRawMeshCount, 3);
		walk_bytes(walk, asset.unknown910, 0x1C * asset.unknown668, 3);
		walk_block_bytes(walk, XFILE_BLOCK_UNKNOWN_3, asset.unknown918, 0x10 * asset.unknown6A8, 3);
		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(asset.unknown920, asset.unknown6AC, 3);
		walk.pop_stream();
		walk_unknown_b70(walk, asset.unknown940);
	}

	template class walked_asset<map_ents, MapEnts, ASSET_TYPE_MAP_ENTS>;

	template <typename Walk>
	void map_ents_tr_zone::walk(Walk walk, MapEntsTrZone& asset)
	{
		auto& triggers = asset.clientTrigger;
		auto& map_triggers = triggers.trigger;
		walk.shared_array(map_triggers.models, map_triggers.count, 3);
		walk.shared_array(map_triggers.hulls, map_triggers.hullCount, 3);
		walk.shared_array(map_triggers.slabs, map_triggers.slabCount, 3);

		const auto count = map_triggers.count;
		walk.array(triggers.triggerString, triggers.triggerStringLength, 0);
		walk.array(triggers.visionSetTriggers, count, 1);
		walk.array(triggers.triggerType, count, 3);
		walk.array(triggers.origins, count, 3);
		walk.array(triggers.scriptDelay, count, 3);
		walk.array(triggers.priority, count, 3);
		walk.array(triggers.unknown60, (count + 7) >> 3, 0);
		walk.array(triggers.audioTriggers, count, 1);
		walk.array(triggers.unknown70, count, 3);
		walk.array(triggers.blendLookup, count, 1);
		walk.array(triggers.npcTriggers, count, 1);
		walk_asset_array(walk, ASSET_TYPE_SOUND_BANK_TRANSIENT, triggers.detailSoundBank, count);
		walk.array(triggers.audioRvbPanInfo, count, 3);
		walk.array(triggers.unknownA0, triggers.unknownA0Count, 7);
		walk_asset_array(walk, ASSET_TYPE_FOOTSTEPSFXOVERRIDE, triggers.footstepSfxOverrides, count);
		walk.array(triggers.unknownB0, count, 0);
		walk_asset_array(walk, ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE, triggers.weatherSfxPackages, triggers.weatherSfxPackageCount);
		walk.array(triggers.unknownC8, count, 1);
		walk.array(triggers.unknownD8, triggers.unknownD8Count, 7);
		walk.array(triggers.parent, count, 1);

		if (const auto links = walk.array(triggers.linkTo, count, 7))
		{
			for (auto i = 0u; i < count; i++)
			{
				walk.shared_array(links[i], 1, 3);
			}
		}

		walk_spatial_tree(walk, triggers.spatialTree);
		walk.array(triggers.unknownF8, count, 0);
		walk.array(triggers.unknown100, count, 3);
	}

	template class walked_asset<map_ents_tr_zone, MapEntsTrZone, ASSET_TYPE_MAP_ENTS_TRZONE>;
}
