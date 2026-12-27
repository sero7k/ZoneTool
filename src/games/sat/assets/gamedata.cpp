#include <std_include.hpp>
#include "gamedata.hpp"
#include "rawfile.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_objective_group(Walk& walk, ObjectiveDataGroup& group)
		{
			if (const auto icons = walk.array(group.icons, group.numIcons, 7))
			{
				for (auto i = 0u; i < group.numIcons; i++)
				{
					walk.string(icons[i].unknown0);
					walk.asset(ASSET_TYPE_IMAGE, icons[i].image);
				}
			}
			walk.array(group.unknown8, group.numUnknown8, 7);
		}

		template <typename Walk>
		void walk_equipment_sfx_group(Walk& walk, EquipmentSfxGroup& group, const unsigned int num_records)
		{
			if (const auto sounds = walk.shared_array(group.sounds, group.numSounds, 7))
			{
				for (auto i = 0u; i < group.numSounds; i++)
				{
					walk.string(sounds[i].name);
					walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds[i].unknown8);
					walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds[i].unknown10);
				}
			}

			if (const auto pairs = walk.shared_array(group.pairs, group.numSounds, 7))
			{
				for (auto i = 0u; i < group.numSounds; i++)
				{
					walk.shared_array(pairs[i].unknown0, num_records, 7);
					walk.shared_array(pairs[i].unknown8, num_records, 7);
				}
			}

			walk.shared_array(group.unknown8, group.numSounds, 7);
			walk.shared_array(group.unknown10, group.numSounds, 7);
			walk.shared_array(group.unknown18, group.numSounds, 7);
			walk.shared_array(group.unknown20, group.numSounds, 7);
			walk.shared_array(group.unknown28, group.numSounds, 7);
			walk.shared_array(group.unknown30, group.numSounds, 7);
			walk.shared_array(group.unknown38, group.numSounds, 7);
			walk.shared_array(group.unknown40, group.numSounds, 7);
			walk.shared_array(group.unknown48, group.numSounds, 7);
			if (const auto lists = walk.shared_array(group.unknown58, group.numUnknown58, 7))
			{
				for (auto i = 0u; i < group.numUnknown58; i++)
				{
					walk.shared_array(lists[i].records, lists[i].count, 7);
				}
			}
		}

		template <typename Walk>
		void walk_storage_file_entries(Walk& walk, StorageFileEntry**& field, const int count)
		{
			if (const auto entries = walk.shared_array(field, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					if (const auto entry = walk.shared_array(entries[i], 1, 7))
					{
						walk.string(entry->unknown8);
						walk.string(entry->unknown10);
					}
				}
			}
		}

		template <typename Walk>
		void walk_map_spawn_settings(Walk& walk, MapInfoSpawnSettingsList& list)
		{
			if (const auto settings = walk.array(list.settings, list.count, 7))
			{
				for (auto i = 0ull; i < list.count; i++)
				{
					walk.asset(ASSET_TYPE_PLAYERSPAWNSETTINGS, settings[i].settings);
				}
			}
		}

		template <typename Walk>
		void walk_water_buoyancy_entries(Walk& walk, WaterBuoyancyEntry*& field, const unsigned int count)
		{
			if (const auto entries = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(entries[i].unknown8);
					walk.asset(ASSET_TYPE_VFX, entries[i].vfx);
				}
			}
		}
	}

	template <typename Walk>
	void weapon_accuracy::walk(Walk walk, WeaponAccuracy& asset)
	{
		walk.shared_array(asset.entries, asset.numEntries, 3);
	}

	template class walked_asset<weapon_accuracy, WeaponAccuracy, ASSET_TYPE_WEAPONACCURACY>;

	template <typename Walk>
	void weapon_trigger::walk(Walk walk, WeaponTrigger& asset)
	{
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown8);
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown10);
	}

	template class walked_asset<weapon_trigger, WeaponTrigger, ASSET_TYPE_WEAPONTRIGGER>;

	template <typename Walk>
	void codcaster_data::walk(Walk walk, CodcasterData& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				walk.string(entries[i].unknown0);
				walk.string(entries[i].unknown8);
			}
		}
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.unknown38);
	}

	template class walked_asset<codcaster_data, CodcasterData, ASSET_TYPE_CODCASTERDATA>;

	template <typename Walk>
	void light_state::walk(Walk walk, LightState& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk.asset(ASSET_TYPE_VFX, asset.vfx);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material0);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material1);
		walk.asset(ASSET_TYPE_IMAGE, asset.image0);
		walk.asset(ASSET_TYPE_IMAGE, asset.image1);
		walk.shared_array(asset.unknownD0, asset.unknownD0Count, 7);
		walk.array(asset.unknownD8, asset.unknownD8Count, 7);
		walk.string(asset.unknownE0);
	}

	template class walked_asset<light_state, LightState, ASSET_TYPE_LIGHTSTATE>;

	template <typename Walk>
	void ai_interaction::walk(Walk walk, AIInteraction& asset)
	{
		walk.script_string(asset.unknown10);
		for (auto& list : asset.unknown28)
		{
			walk.script_strings(list.strings, list.count);
		}

		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0; i < asset.numEntries; i++)
			{
				auto& anims = entries[i].anims;
				walk.script_string(entries[i].unknown0);
				walk.script_string(entries[i].unknown4);
				walk.script_string(entries[i].unknown8);
				walk.asset(ASSET_TYPE_AI_ASM, anims.unknown0);
				walk_asset_array(walk, ASSET_TYPE_XANIMSET, anims.animsets, anims.numAnimsets);
				for (auto& string : anims.unknown14)
				{
					walk.script_string(string);
				}
			}
		}

		if (const auto entries = walk.array(asset.unknown80, asset.numUnknown80, 7))
		{
			for (auto i = 0; i < asset.numUnknown80; i++)
			{
				for (auto& string : entries[i].unknown0)
				{
					walk.script_string(string);
				}

				if (const auto pairs = walk.array(entries[i].pairs, entries[i].numPairs, 3))
				{
					for (auto j = 0; j < entries[i].numPairs; j++)
					{
						walk.script_string(pairs[j].unknown0);
						walk.script_string(pairs[j].unknown4);
					}
				}
			}
		}

		walk.asset(ASSET_TYPE_BEHAVIORSEQUENCER, asset.behaviorSequencer);
		walk_bundle_data(walk, asset.bundleData);
	}

	template class walked_asset<ai_interaction, AIInteraction, ASSET_TYPE_AI_INTERACTION>;

	template <typename Walk>
	void objective_data::walk(Walk walk, ObjectiveData& asset)
	{
		walk_bundle_data(walk, asset.data);
		walk.string(asset.unknown28);
		if (const auto groups = walk.array(asset.groups, asset.numGroups, 7))
		{
			for (auto i = 0u; i < asset.numGroups; i++)
			{
				walk_objective_group(walk, groups[i]);
			}
		}
		walk_objective_group(walk, asset.group);
	}

	template class walked_asset<objective_data, ObjectiveData, ASSET_TYPE_OBJECTIVEDATA>;

	template <typename Walk>
	void font::walk(Walk walk, Font& asset)
	{
		walk.array(asset.unknown28, asset.numUnknown28, 1);
		walk.shared_array(asset.unknown48, asset.numUnknown48 + 1, 0);
		walk.array(asset.unknown40, asset.numUnknown40 + 1, 0);
	}

	template class walked_asset<font, Font, ASSET_TYPE_FONT>;

	template <typename Walk>
	void motion_matching_features::walk(Walk walk, MotionMatchingFeatures& asset)
	{
		walk.array(asset.features, asset.numFeatures, 3);
	}

	template class walked_asset<motion_matching_features, MotionMatchingFeatures, ASSET_TYPE_MOTIONMATCHINGFEATURES>;

	template <typename Walk>
	void motion_matching_set::walk(Walk walk, MotionMatchingSet& asset)
	{
		walk.asset(ASSET_TYPE_MOTIONMATCHINGFEATURES, asset.features);
		walk.array(asset.unknown20, asset.unknown20Size, 0);
		walk_asset_array(walk, ASSET_TYPE_XANIMPARTS, asset.anims, asset.numAnims);
	}

	template class walked_asset<motion_matching_set, MotionMatchingSet, ASSET_TYPE_MOTIONMATCHINGSET>;

	template <typename Walk>
	void game_type_stat_data::walk(Walk walk, GameTypeStatData& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				walk.string(entries[i].unknown10);
				walk.string(entries[i].unknown18);
			}
		}
	}

	template class walked_asset<game_type_stat_data, GameTypeStatData, ASSET_TYPE_GAMETYPESTATDATA>;

	template <typename Walk>
	void font_icon::walk(Walk walk, FontIcon& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown18);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown28);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown30);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown40);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown48);
	}

	template class walked_asset<font_icon, FontIcon, ASSET_TYPE_FONTICON>;

	template <typename Walk>
	void callout_marker_ping_wheel::walk(Walk walk, CalloutMarkerPingWheel& asset)
	{
		for (auto& ping : asset.pings)
		{
			walk.asset(ASSET_TYPE_CALLOUTMARKERPING, ping);
		}
	}

	template class walked_asset<callout_marker_ping_wheel, CalloutMarkerPingWheel, ASSET_TYPE_CALLOUTMARKERPINGWHEEL>;

	template <typename Walk>
	void ziv_art::walk(Walk walk, ZivArt& asset)
	{
		walk.array(asset.unknown8, asset.unknown8Size, 31);
		walk.array(asset.unknown10, asset.numUnknown10, 3);
		walk.array(asset.unknown18, asset.numUnknown18, 3);
		walk.asset(ASSET_TYPE_XMODEL, asset.model);
	}

	template class walked_asset<ziv_art, ZivArt, ASSET_TYPE_ZIVART>;

	template <typename Walk>
	void achievement::walk(Walk walk, Achievement& asset)
	{
		walk.string(asset.unknown18);
		walk.string(asset.unknown28);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<achievement, Achievement, ASSET_TYPE_ACHIEVEMENT>;

	template <typename Walk>
	void achievement_list::walk(Walk walk, AchievementList& asset)
	{
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk_shared_asset_array(walk, ASSET_TYPE_ACHIEVEMENT, asset.achievements, asset.numAchievements);
	}

	template class walked_asset<achievement_list, AchievementList, ASSET_TYPE_ACHIEVEMENTLIST>;

	template <typename Walk>
	void league_play_seasons::walk(Walk walk, LeaguePlaySeasons& asset)
	{
		if (const auto seasons = walk.shared_array(asset.seasons, asset.numSeasons, 7))
		{
			for (auto i = 0; i < asset.numSeasons; i++)
			{
				walk.shared_array(seasons[i].unknown8, seasons[i].numUnknown8, 7);
				walk.array(seasons[i].unknown10, seasons[i].numUnknown10, 7);
			}
		}
		walk.array(asset.unknown10, asset.numUnknown10, 3);
		walk.shared_array(asset.unknown28, asset.numUnknown28, 7);
	}

	template class walked_asset<league_play_seasons, LeaguePlaySeasons, ASSET_TYPE_LEAGUEPLAYSEASONS>;

	template <typename Walk>
	void callout_marker_ping_metadata::walk(Walk walk, CalloutMarkerPingMetadata& asset)
	{
		walk_shared_asset_array(walk, ASSET_TYPE_CALLOUTMARKERPING, asset.pings, asset.numPings);
	}

	template class walked_asset<callout_marker_ping_metadata, CalloutMarkerPingMetadata, ASSET_TYPE_CALLOUTMARKERPINGMETADATA>;

	template <typename Walk>
	void game_mode_def::walk(Walk walk, GameMode& asset)
	{
		walk.asset(ASSET_TYPE_BULLET_PENETRATION, asset.bulletPenetration);
		walk.asset(ASSET_TYPE_SNDBREATHSTATE, asset.breathState);
		walk.asset(ASSET_TYPE_CODCASTERTEAMCUSTOMIZATION, asset.codcasterTeamCustomization);
		walk.asset(ASSET_TYPE_GAMETYPETABLE, asset.gameTypeTable);
		walk.asset(ASSET_TYPE_MAPTABLE, asset.mapTable);
		for (auto& string : asset.unknown48)
		{
			walk.string(string);
		}
		walk.asset(ASSET_TYPE_CURVE, asset.unknown90);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown98);
		walk.asset(ASSET_TYPE_CURVE, asset.unknownA8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknownB8);
		walk.string(asset.unknown118);
		walk.asset(ASSET_TYPE_VFX, asset.unknown160);
	}

	template class walked_asset<game_mode_def, GameMode, ASSET_TYPE_GAMEMODE>;

	template <typename Walk>
	void project::walk(Walk, Project&)
	{
	}

	template class walked_asset<project, Project, ASSET_TYPE_PROJECT>;

	template <typename Walk>
	void project_table::walk(Walk walk, ProjectTable& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_PROJECT, asset.projects, asset.numProjects);
	}

	template class walked_asset<project_table, ProjectTable, ASSET_TYPE_PROJECTTABLE>;

	template <typename Walk>
	void audio_visualizer::walk(Walk walk, AudioVisualizer& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0; i < asset.numEntries; i++)
			{
				walk.asset(ASSET_TYPE_IMAGE, entries[i].image);
			}
		}
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<audio_visualizer, AudioVisualizer, ASSET_TYPE_AUDIOVISUALIZER>;

	template <typename Walk>
	void name_plate_settings::walk(Walk walk, NamePlateSettings& asset)
	{
		walk.string(asset.unknown228);
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<name_plate_settings, NamePlateSettings, ASSET_TYPE_NAMEPLATESETTINGS>;

	template <typename Walk>
	void reactive_audio_params::walk(Walk walk, ReactiveAudioParams& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template class walked_asset<reactive_audio_params, ReactiveAudioParams, ASSET_TYPE_REACTIVEAUDIOPARAMS>;

	template <typename Walk>
	void impact_sfx_table::walk(Walk walk, ImpactSfxTable& asset)
	{
		for (auto& row : asset.tables)
		{
			for (auto& table : row)
			{
				walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
			}
		}
	}

	template class walked_asset<impact_sfx_table, ImpactSfxTable, ASSET_TYPE_IMPACTSFXTABLE>;

	template <typename Walk>
	void snd_table::walk(Walk walk, SndTable& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				auto& entry = entries[i];
				for (auto& ambient : entry.ambients)
				{
					walk.asset(ASSET_TYPE_SNDAMBIENT, ambient);
				}

				walk.asset(ASSET_TYPE_SNDREVERB, entry.reverb);
				walk.asset(ASSET_TYPE_SNDOCCLUSION, entry.occlusion);
				walk.asset(ASSET_TYPE_SNDFILTER, entry.filter);
				walk.asset(ASSET_TYPE_SNDBREATHSTATE, entry.breathState);
				walk.asset(ASSET_TYPE_SNDFULLOCCLUSION, entry.fullOcclusion);
				walk.asset(ASSET_TYPE_SNDZONEWEATHER, entry.zoneWeather);
				walk.asset(ASSET_TYPE_WEAPONSNDREFLECTIONZONE, entry.weaponReflectionZone);
			}
		}
	}

	template class walked_asset<snd_table, SndTable, ASSET_TYPE_SNDTABLE>;

	template <typename Walk>
	void equipment_sfx::walk(Walk walk, EquipmentSfx& asset)
	{
		const auto groups = walk.shared_array(asset.groups, 5, 7);
		if (groups)
		{
			for (auto i = 0; i < 5; i++)
			{
				walk_equipment_sfx_group(walk, groups[i], asset.numRecords18);
			}
		}

		if (const auto names = walk.shared_array(asset.names, asset.numNames, 7))
		{
			for (auto i = 0u; i < asset.numNames; i++)
			{
				walk.string(names[i].name);
			}
		}

		const auto num_indexed = groups ? groups[0].numSounds : 0;
		for (auto& indexed : asset.unknown1D0)
		{
			if (const auto entries = walk.shared_array(indexed, num_indexed, 7))
			{
				for (auto i = 0u; i < num_indexed; i++)
				{
					walk.shared_array(entries[i].unknown0, asset.numNames, 3);
				}
			}
		}

		if (const auto records = walk.shared_array(asset.unknown1C8, asset.numNames, 7))
		{
			for (auto i = 0u; i < asset.numNames; i++)
			{
				walk.shared_array(records[i], asset.numRecords18, 7);
			}
		}

		walk.shared_array(asset.unknown1E8, asset.numRecords18, 7);
		for (auto& list : asset.unknown1F0)
		{
			walk.shared_array(list.records, list.count, 7);
		}
	}

	template class walked_asset<equipment_sfx, EquipmentSfx, ASSET_TYPE_EQUIPMENTSFX>;

	template <typename Walk>
	void shock::walk(Walk, Shock&)
	{
	}

	template class walked_asset<shock, Shock, ASSET_TYPE_SHOCK>;

	template <typename Walk>
	void storage_file::walk(Walk walk, StorageFile& asset)
	{
		for (auto& string : asset.unknown8)
		{
			walk.string(string);
		}
		walk_asset_array(walk, ASSET_TYPE_OBJECTSTOREDDLCONFIG, asset.ddlConfigs, asset.numDdlConfigs);
		walk_storage_file_entries(walk, asset.unknown48, asset.numUnknown48);
		walk_storage_file_entries(walk, asset.unknown58, asset.numUnknown58);
		walk.shared_array(asset.unknown68, asset.numUnknown68, 7);
		walk.string(asset.unknown90);
	}

	template class walked_asset<storage_file, StorageFile, ASSET_TYPE_STORAGEFILE>;

	template <typename Walk>
	void tracker_footstep_fx::walk(Walk walk, TrackerFootstepFx& asset)
	{
		for (auto& vfx : asset.unknown8)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
	}

	template class walked_asset<tracker_footstep_fx, TrackerFootstepFx, ASSET_TYPE_TRACKERFOOTSTEPFX>;

	template <typename Walk>
	void player_spawn_influencer::walk(Walk walk, PlayerSpawnInfluencer& asset)
	{
		walk_keyed_curve(walk, asset.curve);
	}

	template class walked_asset<player_spawn_influencer, PlayerSpawnInfluencer, ASSET_TYPE_PLAYERSPAWNINFLUENCER>;

	template <typename Walk>
	void map_info::walk(Walk walk, MapInfo& asset)
	{
		for (auto& string : asset.unknown8)
		{
			walk.string(string);
		}
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk.string(asset.unknown40);
		walk.string(asset.unknown48);
		walk_map_spawn_settings(walk, asset.spawnSettings);
		if (const auto lists = walk.array(asset.unknownC0, asset.numUnknownC0, 7))
		{
			for (auto i = 0ull; i < asset.numUnknownC0; i++)
			{
				walk_map_spawn_settings(walk, lists[i]);
			}
		}
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<map_info, MapInfo, ASSET_TYPE_MAPINFO>;

	template <typename Walk>
	void map_table::walk(Walk walk, MapTable& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_MAPINFO, asset.maps, asset.numMaps);
	}

	template class walked_asset<map_table, MapTable, ASSET_TYPE_MAPTABLE>;

	template <typename Walk>
	void game_type::walk(Walk walk, GameType& asset)
	{
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk.string(asset.unknown18);
		walk.string(asset.unknown20);
		walk.asset(ASSET_TYPE_FASTFILEMODULE, asset.fastFileModule);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk.string(asset.unknown38);
		walk.string(asset.unknown40);
		walk.string(asset.unknown48);
		walk.string(asset.unknown50);
		walk.asset(ASSET_TYPE_PLAYERSPAWNSETTINGS, asset.spawnSettings);
		if (const auto entries = walk.array(asset.unknown78, asset.numUnknown78, 7))
		{
			for (auto i = 0ull; i < asset.numUnknown78; i++)
			{
				walk.asset(ASSET_TYPE_PLAYERSPAWNSETTINGS, entries[i].settings);
			}
		}
		walk.array(asset.unknown88, asset.unknown88Size, 3);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<game_type, GameType, ASSET_TYPE_GAMETYPE>;

	template <typename Walk>
	void game_type_table::walk(Walk walk, GameTypeTable& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_GAMETYPE, asset.gameTypes, asset.numGameTypes);
		walk.array(asset.unknown18, asset.numGameTypes, 3);
	}

	template class walked_asset<game_type_table, GameTypeTable, ASSET_TYPE_GAMETYPETABLE>;

	template <typename Walk>
	void sound_speaker_map::walk(Walk, SoundSpeakerMap&)
	{
	}

	template class walked_asset<sound_speaker_map, SoundSpeakerMap, ASSET_TYPE_SOUNDSPEAKERMAP>;

	template <typename Walk>
	void ai_shoot_styles_list::walk(Walk walk, AIShootStylesList& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_SCRIPT_BUNDLE, asset.styles, asset.numStyles);
	}

	template class walked_asset<ai_shoot_styles_list, AIShootStylesList, ASSET_TYPE_AISHOOTSTYLESLIST>;

	template <typename Walk>
	void operator_list::walk(Walk walk, OperatorList& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_OPERATOR, asset.operators, asset.numOperators);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<operator_list, OperatorList, ASSET_TYPE_OPERATORLIST>;

	template <typename Walk>
	void conversation::walk(Walk walk, Conversation& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				if (entries[i].type == CONVERSATION_ENTRY_SOUND_EVENT)
				{
					walk.asset(ASSET_TYPE_SOUNDEVENT, entries[i].soundEvent);
				}
				walk.array(entries[i].unknown8, entries[i].numUnknown8, 1);
			}
		}
		walk.array(asset.unknown8, asset.numUnknown8, 3);
	}

	template class walked_asset<conversation, Conversation, ASSET_TYPE_CONVERSATION>;

	template <typename Walk>
	void dismemberment::walk(Walk walk, Dismemberment& asset)
	{
		if (const auto groups = walk.shared_array(asset.groups, asset.groupCount, 7))
		{
			for (auto i = 0u; i < asset.groupCount; i++)
			{
				if (const auto entries = walk.shared_array(groups[i].entries, groups[i].entryCount, 7))
				{
					for (auto j = 0u; j < groups[i].entryCount; j++)
					{
						walk.asset(ASSET_TYPE_VFX, entries[j].unknown28);
						walk.asset(ASSET_TYPE_VFX, entries[j].unknown30);
					}
				}
			}
		}

		walk.shared_array(asset.unknown10, asset.unknown10Count, 7);
	}

	template class walked_asset<dismemberment, Dismemberment, ASSET_TYPE_DISMEMBERMENT>;

	template <typename Walk>
	void custom_damage_pattern::walk(Walk walk, CustomDamagePattern& asset)
	{
		walk.shared_array(asset.entries, asset.entryCount, 3);
	}

	template class walked_asset<custom_damage_pattern, CustomDamagePattern, ASSET_TYPE_CUSTOMDAMAGEPATTERN>;

	template <typename Walk>
	void operator_skin::walk(Walk walk, OperatorSkin& asset)
	{
		walk_bundle_data(walk, asset.bundleData);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown78);
		walk.string(asset.unknown80);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown88);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown90);
		walk.asset(ASSET_TYPE_WEATHERLAYERMASK, asset.weatherLayerMask);
		walk.asset(ASSET_TYPE_VFX, asset.unknownA0);
		if (const auto dismemberments = walk.array(asset.dismemberments, asset.numDismemberments, 7))
		{
			for (auto i = 0u; i < asset.numDismemberments; i++)
			{
				walk.asset(ASSET_TYPE_DISMEMBERMENTTYPE, dismemberments[i].unknown0);
				walk.asset(ASSET_TYPE_DISMEMBERMENTTYPE, dismemberments[i].unknown8);
			}
		}
	}

	template class walked_asset<operator_skin, OperatorSkin, ASSET_TYPE_OPERATORSKIN>;

	template <typename Walk>
	void ai_obstacle::walk(Walk walk, AIObstacle& asset)
	{
		if (const auto data = walk.array(asset.data, 1, 7))
		{
			if (const auto shapes = walk.array(data->shapes, data->shapeCount, 7))
			{
				for (auto i = 0u; i < data->shapeCount; i++)
				{
					walk.shared_array(shapes[i].points, shapes[i].pointCount, 3);
				}
			}
		}
	}

	template class walked_asset<ai_obstacle, AIObstacle, ASSET_TYPE_AIOBSTACLE>;

	template <typename Walk>
	void char_coll_bounds::walk(Walk, CharCollBounds&)
	{
	}

	template class walked_asset<char_coll_bounds, CharCollBounds, ASSET_TYPE_CHARCOLLBOUNDS>;

	template <typename Walk>
	void pbg_post_fx_bundle_nvt::walk(Walk, PBGPostFxBundleNvt&)
	{
	}

	template class walked_asset<pbg_post_fx_bundle_nvt, PBGPostFxBundleNvt, ASSET_TYPE_PBGPOSTFXBUNDLENVT>;

	template <typename Walk>
	void weather_tile::walk(Walk walk, WeatherTile& asset)
	{
		walk_resident_load_def(walk, asset.loadDef);
		if (const auto images = walk.array(asset.data.images, asset.data.imageCount, 7))
		{
			for (auto i = 0u; i < asset.data.imageCount; i++)
			{
				walk.asset(ASSET_TYPE_IMAGE, images[i].unknown18);
				walk.asset(ASSET_TYPE_IMAGE, images[i].unknown20);
			}
		}
	}

	template class walked_asset<weather_tile, WeatherTile, ASSET_TYPE_WEATHERTILE>;

	template <typename Walk>
	void indoor_exclusion_tile::walk(Walk walk, IndoorExclusionTile& asset)
	{
		walk_data_blob(walk, asset.blob);
		walk_resident_load_def(walk, asset.loadDef);
		walk.array(asset.unknown98, asset.unknown98Count, 1);
	}

	template class walked_asset<indoor_exclusion_tile, IndoorExclusionTile, ASSET_TYPE_INDOOREXCLUSIONTILE>;

	template <typename Walk>
	void xanim_tree::walk(Walk walk, XAnimTree& asset)
	{
		walk.array(asset.unknown10, asset.unknown10Count * 2, 7);
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.asset(ASSET_TYPE_XANIMTREE, entries[i].tree);
				walk.asset(ASSET_TYPE_XANIMPARTS, entries[i].anim);
				walk.asset(ASSET_TYPE_XANIMNODE, entries[i].node);
			}
		}
	}

	template class walked_asset<xanim_tree, XAnimTree, ASSET_TYPE_XANIMTREE>;

	template <typename Walk>
	void localize_asset_entry_dev::walk(Walk walk, LocalizeAssetEntryDev& asset)
	{
		walk.string(asset.value);
	}

	template class walked_asset<localize_asset_entry_dev, LocalizeAssetEntryDev, ASSET_TYPE_LOCALIZEASSETENTRYDEV>;

	template <typename Walk>
	void xanim_set_parameters::walk(Walk walk, XAnimSetParameters& asset)
	{
		walk.asset(ASSET_TYPE_HYPERPOSEASMASSET, asset.hyperPose);
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.script_string(entries[i].name);
				walk.asset(ASSET_TYPE_HYPERPOSEASMASSET, entries[i].hyperPose);
			}
		}
	}

	template class walked_asset<xanim_set_parameters, XAnimSetParameters, ASSET_TYPE_XANIMSETPARAMETERS>;

	namespace
	{
		template <typename Walk>
		void walk_weapon_tunables_rumble(Walk& walk, WeaponTunablesRumble& rumble)
		{
			walk.script_string(rumble.unknown10);
			walk.script_string(rumble.unknown14);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, rumble.graph);
			walk.asset(ASSET_TYPE_CURVE, rumble.curve);
		}
	}

	template <typename Walk>
	void weapon_tunables::walk(Walk walk, WeaponTunables& asset)
	{
		if (const auto table = walk.array(asset.table, 1, 7))
		{
			walk.array(table->values, table->count, 3);
		}

		walk.array(asset.unknown2F68, asset.unknown2F68Count, 1);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown2F58);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown2F60);
		for (auto& set : asset.curveSets)
		{
			for (auto& curve : set.curves)
			{
				walk.asset(ASSET_TYPE_CURVE, curve);
			}
		}

		for (auto& pair : asset.valueSets)
		{
			for (auto& set : pair.sets)
			{
				walk.shared_array(set.unknown0, set.unknown0Count, 3);
				walk.shared_array(set.unknown8, set.unknown8Count, 3);
				walk.shared_array(set.unknown10, set.unknown8Count, 3);
			}
		}

		if (const auto rumbles = walk.shared_array(asset.classRumbles, 38, 7))
		{
			for (auto i = 0; i < 38; i++)
			{
				walk_weapon_tunables_rumble(walk, rumbles[i]);
			}
		}

		if (const auto rumbles = walk.shared_array(asset.rumbles, asset.rumbleCount, 7))
		{
			for (auto i = 0; i < asset.rumbleCount; i++)
			{
				if (const auto rumble = walk.shared_array(rumbles[i], 1, 7))
				{
					walk_weapon_tunables_rumble(walk, *rumble);
				}
			}
		}

		for (auto& row : asset.unknown1B98)
		{
			for (auto& entry : row)
			{
				walk.script_string(entry.unknown0);
			}
		}

		for (auto& curve : asset.unknown30E8.curves)
		{
			walk.asset(ASSET_TYPE_CURVE, curve);
		}

		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown31C8.unknown0);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown31C8.unknown8);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown31C8.unknown98);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown31C8.unknownA0);
		for (auto& set : asset.unknown53C8.sets)
		{
			for (auto& curve : set.curves)
			{
				walk.asset(ASSET_TYPE_CURVE, curve);
			}
		}

		for (auto& curve : asset.unknown5530.curves)
		{
			walk.asset(ASSET_TYPE_CURVE, curve);
		}
	}

	template class walked_asset<weapon_tunables, WeaponTunables, ASSET_TYPE_WEAPONTUNABLES>;

	template <typename Walk>
	void reactive_audio_package::walk(Walk walk, ReactiveAudioPackage& asset)
	{
		for (auto& params : asset.unknown8)
		{
			walk.asset(ASSET_TYPE_REACTIVEAUDIOPARAMS, params);
		}
		for (auto& params : asset.unknown120)
		{
			walk.asset(ASSET_TYPE_REACTIVEAUDIOPARAMS, params);
		}
	}

	template class walked_asset<reactive_audio_package, ReactiveAudioPackage, ASSET_TYPE_REACTIVEAUDIOPACKAGE>;

	template <typename Walk>
	void ambient_sfx_package::walk(Walk, AmbientSfxPackage&)
	{
	}

	template class walked_asset<ambient_sfx_package, AmbientSfxPackage, ASSET_TYPE_AMBIENTSFXPACKAGE>;

	template <typename Walk>
	void object_store_project::walk(Walk walk, ObjectStoreProject& asset)
	{
		walk_shared_asset_array(walk, ASSET_TYPE_STORAGEFILE, asset.storageFiles, asset.numStorageFiles);
	}

	template class walked_asset<object_store_project, ObjectStoreProject, ASSET_TYPE_OBJECTSTOREPROJECT>;

	template <typename Walk>
	void object_store_game_mode::walk(Walk walk, ObjectStoreGameMode& asset)
	{
		if (const auto files = walk.shared_array(asset.files, 10, 7))
		{
			for (auto i = 0; i < 10; i++)
			{
				if (const auto file = walk.shared_array(files[i], 1, 7))
				{
					walk.asset(ASSET_TYPE_STORAGEFILE, file->storageFile);
				}
			}
		}
		if (const auto entries = walk.shared_array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				if (const auto entry = walk.shared_array(entries[i], 1, 7))
				{
					walk.asset(ASSET_TYPE_STORAGEFILE, entry->storageFile);
				}
			}
		}
	}

	template class walked_asset<object_store_game_mode, ObjectStoreGameMode, ASSET_TYPE_OBJECTSTOREGAMEMODE>;

	template <typename Walk>
	void procedural_bone_lod_settings::walk(Walk, ProceduralBoneLodSettings&)
	{
	}

	template class walked_asset<procedural_bone_lod_settings, ProceduralBoneLodSettings, ASSET_TYPE_PROCEDURALBONELODSETTINGS>;

	template <typename Walk>
	void snd_master_preset::walk(Walk, SndMasterPreset&)
	{
	}

	template class walked_asset<snd_master_preset, SndMasterPreset, ASSET_TYPE_SNDMASTERPRESET>;

	template <typename Walk>
	void material_flipbook_params::walk(Walk walk, MaterialFlipbookParams& asset)
	{
		if (const auto curves = walk.shared_array(asset.curves, asset.curveCount, 7))
		{
			for (auto i = 0u; i < asset.curveCount; i++)
			{
				walk.array(curves[i].keys, curves[i].numKeys, 3);
			}
		}
	}

	template class walked_asset<material_flipbook_params, MaterialFlipbookParams, ASSET_TYPE_MATERIALFLIPBOOKPARAMS>;

	template <typename Walk>
	void material_uv_distortion_params::walk(Walk walk, MaterialUVDistortionParams& asset)
	{
		if (const auto curves = walk.shared_array(asset.curves, asset.curveCount, 7))
		{
			for (auto i = 0u; i < asset.curveCount; i++)
			{
				walk.array(curves[i].keys, curves[i].numKeys, 3);
			}
		}
	}

	template class walked_asset<material_uv_distortion_params, MaterialUVDistortionParams, ASSET_TYPE_MATERIALUVDISTORTIONPARAMS>;

	template <typename Walk>
	void reactive_vfx_package::walk(Walk walk, ReactiveVfxPackage& asset)
	{
		for (auto& vfx : asset.unknown10)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
		for (auto& vfx : asset.unknown130)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
		walk.asset(ASSET_TYPE_REACTIVEVFXPACKAGE, asset.next);
	}

	template class walked_asset<reactive_vfx_package, ReactiveVfxPackage, ASSET_TYPE_REACTIVEVFXPACKAGE>;

	template <typename Walk>
	void attachment_blueprint::walk(Walk walk, AttachmentBlueprint& asset)
	{
		for (auto& model : asset.models)
		{
			walk.asset(ASSET_TYPE_XMODEL, model);
		}
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
		walk.asset(ASSET_TYPE_TRACER, asset.tracer);
		walk.asset(ASSET_TYPE_IMPACTFXTABLE, asset.impactFxTable);
		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.sfxPackage);
		walk.asset(ASSET_TYPE_SOUNDBANKPACKAGE, asset.soundBankPackage);
		for (auto& bank : asset.soundBankTransients)
		{
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, bank);
		}
		for (auto& model : asset.unknown98)
		{
			walk.asset(ASSET_TYPE_XMODEL, model);
		}
		walk.asset(ASSET_TYPE_WEAPONWEARABLE, asset.wearable);
		for (auto& reticle : asset.reticles)
		{
			walk.asset(ASSET_TYPE_RETICLE, reticle);
		}
		for (auto& laser : asset.lasers)
		{
			walk.asset(ASSET_TYPE_LASER, laser);
		}
		for (auto& bundle : asset.postFxBundles)
		{
			walk.asset(ASSET_TYPE_PBGPOSTFXBUNDLENVT, bundle);
		}
		for (auto& string : asset.unknown110)
		{
			walk.string(string);
		}
		walk.script_string(asset.unknown168);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk_bundle_data(walk, asset.data);
		walk.asset(ASSET_TYPE_WORLDMODELATTACHMENT, asset.worldModelAttachment);
		if (const auto toggles = walk.shared_array(asset.boneToggles, asset.boneToggleCount, 7))
		{
			for (auto i = 0u; i < asset.boneToggleCount; i++)
			{
				walk.asset(ASSET_TYPE_BONETOGGLEPARAMS, toggles[i].params);
			}
		}
	}

	template class walked_asset<attachment_blueprint, AttachmentBlueprint, ASSET_TYPE_ATTACHMENTBLUEPRINT>;

	template <typename Walk>
	void weapon_blueprint::walk(Walk walk, WeaponBlueprint& asset)
	{
		walk.asset(ASSET_TYPE_XMODEL, asset.model);
		for (auto& attachment : asset.attachments)
		{
			walk.asset(ASSET_TYPE_ATTACHMENT, attachment);
		}
		for (auto& blueprint : asset.attachmentBlueprints)
		{
			walk.asset(ASSET_TYPE_ATTACHMENTBLUEPRINT, blueprint);
		}
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
		walk.string(asset.unknown198);
		walk.string(asset.unknown190);
		walk.asset(ASSET_TYPE_CAMO, asset.camo);
		walk_bundle_data(walk, asset.data);
		if (const auto attachments = walk.array(asset.extraAttachments, asset.extraAttachmentCount, 7))
		{
			for (auto i = 0u; i < asset.extraAttachmentCount; i++)
			{
				walk.asset(ASSET_TYPE_ATTACHMENT, attachments[i]);
			}
		}
	}

	template class walked_asset<weapon_blueprint, WeaponBlueprint, ASSET_TYPE_WEAPONBLUEPRINT>;

	template <typename Walk>
	void reactive_operator::walk(Walk walk, ReactiveOperator& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_REACTIVEVFXPACKAGE, asset.unknown8, asset.numUnknown8);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEVFXPACKAGE, asset.unknown10, asset.numUnknown10);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEAUDIOPACKAGE, asset.unknown18, asset.numUnknown18);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEAUDIOPACKAGE, asset.unknown20, asset.numUnknown20);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepVfx);
	}

	template class walked_asset<reactive_operator, ReactiveOperator, ASSET_TYPE_REACTIVEOPERATOR>;

	template <typename Walk>
	void player_spawn_settings::walk(Walk, PlayerSpawnSettings&)
	{
	}

	template class walked_asset<player_spawn_settings, PlayerSpawnSettings, ASSET_TYPE_PLAYERSPAWNSETTINGS>;

	template <typename Walk>
	void water_buoyancy::walk(Walk walk, WaterBuoyancy& asset)
	{
		if (const auto groups = walk.array(asset.groups, asset.numGroups, 7))
		{
			for (auto i = 0u; i < asset.numGroups; i++)
			{
				walk_water_buoyancy_entries(walk, groups[i].entries, groups[i].numEntries);
			}
		}
		walk_water_buoyancy_entries(walk, asset.unknown10, asset.numUnknown10);
		walk_water_buoyancy_entries(walk, asset.unknown18, asset.numUnknown18);
	}

	template class walked_asset<water_buoyancy, WaterBuoyancy, ASSET_TYPE_WATERBUOYANCY>;

	template <typename Walk>
	void generic_blueprint::walk(Walk walk, GenericBlueprint& asset)
	{
		walk.string(asset.unknown10);
		walk.asset(ASSET_TYPE_GENERICBLUEPRINT, asset.parent);
		if (const auto models = walk.shared_array(asset.models, asset.numModels, 7))
		{
			for (auto i = 0u; i < asset.numModels; i++)
			{
				walk.asset(ASSET_TYPE_XMODEL, models[i].model);
			}
		}
		if (const auto models = walk.shared_array(asset.compositeModels, asset.numCompositeModels, 7))
		{
			for (auto i = 0u; i < asset.numCompositeModels; i++)
			{
				walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, models[i].model);
			}
		}
		if (const auto vfx = walk.array(asset.vfx, asset.numVfx, 7))
		{
			for (auto i = 0u; i < asset.numVfx; i++)
			{
				walk.asset(ASSET_TYPE_VFX, vfx[i].vfx);
			}
		}
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<generic_blueprint, GenericBlueprint, ASSET_TYPE_GENERICBLUEPRINT>;
}
