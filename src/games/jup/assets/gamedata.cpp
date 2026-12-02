#include <std_include.hpp>
#include "gamedata.hpp"

namespace zonetool::jup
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
			walk.array(group.unknown18, group.numUnknown18, 7);
		}

		template <typename Walk>
		void walk_objective_entry(Walk& walk, ObjectiveDataEntry& entry)
		{
			walk.string(entry.unknown0);
			if (const auto groups = walk.array(entry.groups, entry.numGroups, 7))
			{
				for (auto i = 0u; i < entry.numGroups; i++)
				{
					walk_objective_group(walk, groups[i]);
				}
			}
			walk_objective_group(walk, entry.group);
		}

		template <typename Walk>
		void walk_snd_table_named_records(Walk& walk, SndTableNamedRecord*& field, const unsigned int count)
		{
			if (const auto records = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(records[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_equipment_sfx_group(Walk& walk, EquipmentSfxGroup& group, const unsigned int num_records)
		{
			if (const auto sounds = walk.array(group.sounds, group.numSounds, 7))
			{
				for (auto i = 0u; i < group.numSounds; i++)
				{
					walk.string(sounds[i].name);
					walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds[i].unknown8);
					walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds[i].unknown10);
				}
			}

			if (const auto pairs = walk.array(group.pairs, group.numSounds, 7))
			{
				for (auto i = 0u; i < group.numSounds; i++)
				{
					walk.array(pairs[i].unknown0, num_records, 7);
					walk.array(pairs[i].unknown8, num_records, 7);
				}
			}

			walk.array(group.unknown18, group.numSounds, 7);
			walk.array(group.unknown20, group.numSounds, 7);
			walk.array(group.unknown28, group.numSounds, 7);
			walk.array(group.unknown30, group.numSounds, 7);
			walk.array(group.unknown38, group.numSounds, 7);
			walk.array(group.unknown40, group.numSounds, 7);
		}

		std::pair<std::size_t, std::uint32_t> tracker_footstep_data_layout(const unsigned int kind)
		{
			switch (kind)
			{
			case 0xC6718B87:
				return {0x298, 7};
			case 0x63C129D9:
				return {0x18, 7};
			case 0x46F69C73:
				return {0x10, 3};
			case 0x52C74885:
				return {0x30, 3};
			case 0xA2918703:
				return {0x20, 3};
			default:
				return {0, 0};
			}
		}

		template <typename Walk>
		void walk_tracker_footstep_nodes(Walk& walk, TrackerFootstepFxNode*& field, const std::uint64_t count)
		{
			const auto nodes = walk.array(field, count, 7);
			if (!nodes)
			{
				return;
			}

			for (auto i = 0ull; i < count; i++)
			{
				if (const auto elements = walk.array(nodes[i].elements, nodes[i].numElements, 7))
				{
					for (auto j = 0ull; j < nodes[i].numElements; j++)
					{
						const auto [size, alignment] = tracker_footstep_data_layout(elements[j].kind);
						if (size)
						{
							walk.array(elements[j].data, size, alignment);
						}
					}
				}
				walk_tracker_footstep_nodes(walk, nodes[i].children, nodes[i].numChildren);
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
		walk.array(asset.entries, asset.numEntries, 3);
	}

	template class walked_asset<weapon_accuracy, WeaponAccuracy, ASSET_TYPE_WEAPONACCURACY>;

	template <typename Walk>
	void weapon_trigger::walk(Walk walk, WeaponTrigger& asset)
	{
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown18);
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown20);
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
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.unknown28);
	}

	template class walked_asset<codcaster_data, CodcasterData, ASSET_TYPE_CODCASTERDATA>;

	template <typename Walk>
	void light_state::walk(Walk walk, LightState& asset)
	{
		walk.string(asset.unknown68);
		walk.string(asset.unknown70);
		walk.string(asset.unknown78);
	}

	template class walked_asset<light_state, LightState, ASSET_TYPE_LIGHTSTATE>;

	template <typename Walk>
	void ai_interaction::walk(Walk walk, AIInteraction& asset)
	{
		walk.script_string(asset.unknown8);
		walk.script_strings(asset.unknown10, asset.numUnknown10);
		walk.script_strings(asset.unknown20, asset.numUnknown20);
		walk.script_strings(asset.unknown30, asset.numUnknown30);
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0; i < asset.numEntries; i++)
			{
				auto& anims = entries[i].anims;
				walk.script_string(entries[i].unknown0);
				walk.asset(ASSET_TYPE_AI_ASM, anims.unknown0);
				walk_asset_array(walk, ASSET_TYPE_AI_ANIM_SET, anims.animsets, anims.numAnimsets);
				walk.script_string(anims.unknown18);
				walk.script_string(anims.unknown1C);
				walk.script_string(anims.unknown20);
			}
		}
		walk.asset(ASSET_TYPE_BEHAVIORSEQUENCER, asset.behaviorSequencer);
	}

	template class walked_asset<ai_interaction, AIInteraction, ASSET_TYPE_AI_INTERACTION>;

	template <typename Walk>
	void objective_data::walk(Walk walk, ObjectiveData& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				walk_objective_entry(walk, entries[i]);
			}
		}
		walk_objective_entry(walk, asset.entry);
	}

	template class walked_asset<objective_data, ObjectiveData, ASSET_TYPE_OBJECTIVEDATA>;

	template <typename Walk>
	void font::walk(Walk walk, Font& asset)
	{
		walk.array(asset.unknown18, asset.numUnknown18 + 1, 0);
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
				walk.string(entries[i].unknown0);
				walk.string(entries[i].unknown20);
			}
		}
	}

	template class walked_asset<game_type_stat_data, GameTypeStatData, ASSET_TYPE_GAMETYPESTATDATA>;

	template <typename Walk>
	void font_icon::walk(Walk, FontIcon&)
	{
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
	void ziv_art::walk(Walk, ZivArt&)
	{
	}

	template class walked_asset<ziv_art, ZivArt, ASSET_TYPE_ZIVART>;

	template <typename Walk>
	void achievement::walk(Walk walk, Achievement& asset)
	{
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk.string(asset.unknown18);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<achievement, Achievement, ASSET_TYPE_ACHIEVEMENT>;

	template <typename Walk>
	void achievement_list::walk(Walk walk, AchievementList& asset)
	{
		walk.string(asset.unknown8);
		walk_asset_array(walk, ASSET_TYPE_ACHIEVEMENT, asset.achievements, asset.numAchievements);
	}

	template class walked_asset<achievement_list, AchievementList, ASSET_TYPE_ACHIEVEMENTLIST>;

	template <typename Walk>
	void league_play_seasons::walk(Walk walk, LeaguePlaySeasons& asset)
	{
		if (const auto seasons = walk.array(asset.seasons, asset.numSeasons, 7))
		{
			for (auto i = 0; i < asset.numSeasons; i++)
			{
				walk.array(seasons[i].unknown20, seasons[i].numUnknown20, 7);
				walk.array(seasons[i].unknown30, seasons[i].numUnknown30, 7);
			}
		}
		walk.array(asset.unknown20, asset.numUnknown20, 3);
		walk.array(asset.unknown30, asset.numUnknown30, 7);
	}

	template class walked_asset<league_play_seasons, LeaguePlaySeasons, ASSET_TYPE_LEAGUEPLAYSEASONS>;

	template <typename Walk>
	void callout_marker_ping_metadata::walk(Walk walk, CalloutMarkerPingMetadata& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_CALLOUTMARKERPING, asset.pings, asset.numPings);
	}

	template class walked_asset<callout_marker_ping_metadata, CalloutMarkerPingMetadata, ASSET_TYPE_CALLOUTMARKERPINGMETADATA>;

	template <typename Walk>
	void game_mode_def::walk(Walk walk, GameMode& asset)
	{
		walk.string(asset.unknown8);
	}

	template class walked_asset<game_mode_def, GameMode, ASSET_TYPE_GAMEMODE>;

	template <typename Walk>
	void project::walk(Walk walk, Project& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_GAMEMODE, asset.gameModes, asset.numGameModes);
		walk.string(asset.unknown18);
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
	void name_plate_settings::walk(Walk, NamePlateSettings&)
	{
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
		walk.array(asset.unknown8, asset.numUnknown8, 7);
		walk.array(asset.unknown18, asset.numUnknown18, 7);
		walk.array(asset.unknown28, asset.numUnknown28, 7);
		walk.array(asset.unknown38, asset.numUnknown38, 7);
		walk.array(asset.unknown48, asset.numUnknown48, 7);
		walk_snd_table_named_records(walk, asset.unknown58, asset.numUnknown58);
		walk_snd_table_named_records(walk, asset.unknown68, asset.numUnknown68);
		walk.array(asset.unknown78, asset.numUnknown78, 7);
		walk.array(asset.unknown88, asset.numUnknown88, 7);
		walk.array(asset.unknown98, asset.numUnknown98, 7);
		walk.array(asset.unknownA8, asset.numUnknownA8, 7);
		walk.array(asset.unknownB8, asset.numUnknownB8, 7);
		walk.array(asset.unknownC8, asset.numUnknownC8, 7);
		walk.array(asset.unknownD8, asset.numUnknownD8, 7);
	}

	template class walked_asset<snd_table, SndTable, ASSET_TYPE_SNDTABLE>;

	template <typename Walk>
	void equipment_sfx::walk(Walk walk, EquipmentSfx& asset)
	{
		const auto groups = walk.array(asset.groups, 5, 7);
		if (groups)
		{
			for (auto i = 0; i < 5; i++)
			{
				walk_equipment_sfx_group(walk, groups[i], asset.numRecords18);
			}
		}

		if (const auto names = walk.array(asset.names, asset.numNames, 7))
		{
			for (auto i = 0u; i < asset.numNames; i++)
			{
				walk.string(names[i].name);
			}
		}

		const auto num_indexed = groups ? groups[0].numSounds : 0;
		for (auto& indexed : asset.unknown30)
		{
			if (const auto entries = walk.array(indexed, num_indexed, 7))
			{
				for (auto i = 0u; i < num_indexed; i++)
				{
					walk.array(entries[i].unknown8, asset.numNames, 3);
				}
			}
		}

		if (const auto records = walk.array(asset.unknown48, asset.numNames, 7))
		{
			for (auto i = 0u; i < asset.numNames; i++)
			{
				walk.array(records[i], asset.numRecords18, 7);
			}
		}
		walk.array(asset.unknown50, asset.numRecords18, 7);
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
		walk.string(asset.unknown10);
		walk.string(asset.unknown18);
		walk.string(asset.unknown20);
		walk.string(asset.unknown28);
	}

	template class walked_asset<storage_file, StorageFile, ASSET_TYPE_STORAGEFILE>;

	template <typename Walk>
	void tracker_footstep_fx::walk(Walk walk, TrackerFootstepFx& asset)
	{
		walk_tracker_footstep_nodes(walk, asset.nodes, asset.numNodes);
	}

	template class walked_asset<tracker_footstep_fx, TrackerFootstepFx, ASSET_TYPE_TRACKERFOOTSTEPFX>;

	template <typename Walk>
	void player_spawn_influencer::walk(Walk, PlayerSpawnInfluencer&)
	{
	}

	template class walked_asset<player_spawn_influencer, PlayerSpawnInfluencer, ASSET_TYPE_PLAYERSPAWNINFLUENCER>;

	template <typename Walk>
	void map_info::walk(Walk walk, MapInfo& asset)
	{
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk.string(asset.unknown18);
		walk.string(asset.unknown20);
		walk.string(asset.unknown28);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk.string(asset.unknown38);
		if (const auto influencers = walk.array(asset.influencers, asset.numInfluencers, 7))
		{
			for (auto i = 0ull; i < asset.numInfluencers; i++)
			{
				walk.asset(ASSET_TYPE_PLAYERSPAWNINFLUENCER, influencers[i].influencer);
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
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk.string(asset.unknown28);
		walk.string(asset.unknown30);
		walk.string(asset.unknown38);
		walk.asset(ASSET_TYPE_PLAYERSPAWNINFLUENCER, asset.influencer);
		walk.array(asset.unknown60, asset.numUnknown60, 3);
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
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.unknown18);
	}

	template class walked_asset<ai_shoot_styles_list, AIShootStylesList, ASSET_TYPE_AISHOOTSTYLESLIST>;

	template <typename Walk>
	void operator_list::walk(Walk walk, OperatorList& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_SCRIPT_BUNDLE, asset.bundles, asset.numBundles);
	}

	template class walked_asset<operator_list, OperatorList, ASSET_TYPE_OPERATORLIST>;

	template <typename Walk>
	void conversation::walk(Walk walk, Conversation& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<conversation, Conversation, ASSET_TYPE_CONVERSATION>;

	template <typename Walk>
	void dismemberment::walk(Walk walk, Dismemberment& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_CONVERSATION, asset.conversations, asset.numConversations);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown28);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown30);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<dismemberment, Dismemberment, ASSET_TYPE_DISMEMBERMENT>;

	template <typename Walk>
	void operator_skin::walk(Walk walk, OperatorSkin& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_DISMEMBERMENT, asset.dismemberments, asset.numDismemberments);
	}

	template class walked_asset<operator_skin, OperatorSkin, ASSET_TYPE_OPERATORSKIN>;

	template <typename Walk>
	void unknown_224::walk(Walk walk, Unknown224& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0; i < asset.numEntries; i++)
			{
				walk.array(entries[i].records, entries[i].numRecords, 7);
			}
		}
	}

	template class walked_asset<unknown_224, Unknown224, ASSET_TYPE_UNKNOWN_224>;

	template <typename Walk>
	void unknown_225::walk(Walk walk, Unknown225& asset)
	{
		if (asset.kind >= 4)
		{
			throw std::runtime_error(std::format("unknown_225 kind {} is not proven", asset.kind));
		}
	}

	template class walked_asset<unknown_225, Unknown225, ASSET_TYPE_UNKNOWN_225>;

	template <typename Walk>
	void weather_volume::walk(Walk walk, WeatherVolume& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<weather_volume, WeatherVolume, ASSET_TYPE_WEATHERVOLUME>;

	template <typename Walk>
	void reactive_audio_package::walk(Walk walk, ReactiveAudioPackage& asset)
	{
		for (auto& params : asset.unknown8)
		{
			walk.asset(ASSET_TYPE_REACTIVEAUDIOPARAMS, params);
		}
		for (auto& params : asset.unknown88)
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
		walk_asset_array(walk, ASSET_TYPE_STORAGEFILE, asset.storageFiles, asset.numStorageFiles);
	}

	template class walked_asset<object_store_project, ObjectStoreProject, ASSET_TYPE_OBJECTSTOREPROJECT>;

	template <typename Walk>
	void object_store_game_mode::walk(Walk walk, ObjectStoreGameMode& asset)
	{
		if (const auto files = walk.array(asset.files, asset.numFiles, 7))
		{
			for (auto i = 0u; i < asset.numFiles; i++)
			{
				if (const auto file = walk.array(files[i], 1, 7))
				{
					walk.asset(ASSET_TYPE_STORAGEFILE, file->storageFile);
				}
			}
		}
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				if (const auto entry = walk.array(entries[i], 1, 7))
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
		for (auto& curve : asset.curves)
		{
			walk.array(curve.keys, curve.numKeys, 3);
		}
	}

	template class walked_asset<material_flipbook_params, MaterialFlipbookParams, ASSET_TYPE_MATERIALFLIPBOOKPARAMS>;

	template <typename Walk>
	void material_uv_distortion_params::walk(Walk walk, MaterialUVDistortionParams& asset)
	{
		for (auto& curve : asset.curves)
		{
			walk.array(curve.keys, curve.numKeys, 3);
		}
	}

	template class walked_asset<material_uv_distortion_params, MaterialUVDistortionParams, ASSET_TYPE_MATERIALUVDISTORTIONPARAMS>;

	template <typename Walk>
	void reactive_vfx_package::walk(Walk walk, ReactiveVfxPackage& asset)
	{
		for (auto& vfx : asset.unknown8)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
		for (auto& vfx : asset.unknown90)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
		walk.asset(ASSET_TYPE_REACTIVEVFXPACKAGE, asset.next);
	}

	template class walked_asset<reactive_vfx_package, ReactiveVfxPackage, ASSET_TYPE_REACTIVEVFXPACKAGE>;

	template <typename Walk>
	void attachment_blueprint::walk(Walk walk, AttachmentBlueprint& asset)
	{
		walk.string(asset.unknown8);
		for (auto& model : asset.models)
		{
			walk.asset(ASSET_TYPE_XMODEL, model);
		}
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
		walk.string(asset.unknown60);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown68);
		walk.asset(ASSET_TYPE_TRACER, asset.tracer);
		walk.asset(ASSET_TYPE_IMPACTFXTABLE, asset.impactFxTable);
		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.sfxPackage);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknownA8);
		for (auto& reticle : asset.reticles)
		{
			walk.asset(ASSET_TYPE_RETICLE, reticle);
		}
		for (auto& laser : asset.lasers)
		{
			walk.asset(ASSET_TYPE_LASER, laser);
		}
		walk.string(asset.unknownF8);
		walk.string(asset.unknown110);
		walk.string(asset.unknown120);
		walk.string(asset.unknown128);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<attachment_blueprint, AttachmentBlueprint, ASSET_TYPE_ATTACHMENTBLUEPRINT>;

	template <typename Walk>
	void weapon_blueprint::walk(Walk walk, WeaponBlueprint& asset)
	{
		walk.asset(ASSET_TYPE_XMODEL, asset.model);
		walk.string(asset.unknown20);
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
		walk.string(asset.unknown1A8);
		walk.asset(ASSET_TYPE_CAMO, asset.camo);
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<weapon_blueprint, WeaponBlueprint, ASSET_TYPE_WEAPONBLUEPRINT>;

	template <typename Walk>
	void reactive_operator::walk(Walk walk, ReactiveOperator& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_REACTIVEVFXPACKAGE, asset.unknown10, asset.numUnknown10);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEVFXPACKAGE, asset.unknown20, asset.numUnknown20);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEAUDIOPACKAGE, asset.unknown30, asset.numUnknown30);
		walk_asset_array(walk, ASSET_TYPE_REACTIVEAUDIOPACKAGE, asset.unknown40, asset.numUnknown40);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepVfx);
	}

	template class walked_asset<reactive_operator, ReactiveOperator, ASSET_TYPE_REACTIVEOPERATOR>;

	template <typename Walk>
	void player_spawn_settings::walk(Walk walk, PlayerSpawnSettings& asset)
	{
		for (auto& vfx : asset.unknown8)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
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
		walk_water_buoyancy_entries(walk, asset.unknown520, asset.numUnknown520);
		walk_water_buoyancy_entries(walk, asset.unknown530, asset.numUnknown530);
	}

	template class walked_asset<water_buoyancy, WaterBuoyancy, ASSET_TYPE_WATERBUOYANCY>;

	template <typename Walk>
	void generic_blueprint::walk(Walk walk, GenericBlueprint& asset)
	{
		walk.string(asset.unknown10);
		walk.asset(ASSET_TYPE_GENERICBLUEPRINT, asset.parent);
		if (const auto models = walk.array(asset.models, asset.numModels, 7))
		{
			for (auto i = 0u; i < asset.numModels; i++)
			{
				walk.asset(ASSET_TYPE_XMODEL, models[i].model);
			}
		}
		if (const auto models = walk.array(asset.compositeModels, asset.numCompositeModels, 7))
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
