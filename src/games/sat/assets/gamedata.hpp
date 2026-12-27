#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class weapon_accuracy : public walked_asset<weapon_accuracy, WeaponAccuracy, ASSET_TYPE_WEAPONACCURACY>
	{
	public:
		static constexpr auto folder = "weaponaccuracy";
		static constexpr auto extension = ".weaponaccuracyb";

		template <typename Walk>
		static void walk(Walk walk, WeaponAccuracy& asset);
	};

	extern template class walked_asset<weapon_accuracy, WeaponAccuracy, ASSET_TYPE_WEAPONACCURACY>;

	class weapon_trigger : public walked_asset<weapon_trigger, WeaponTrigger, ASSET_TYPE_WEAPONTRIGGER>
	{
	public:
		static constexpr auto folder = "weapontrigger";
		static constexpr auto extension = ".weapontriggerb";

		template <typename Walk>
		static void walk(Walk walk, WeaponTrigger& asset);
	};

	extern template class walked_asset<weapon_trigger, WeaponTrigger, ASSET_TYPE_WEAPONTRIGGER>;

	class codcaster_data : public walked_asset<codcaster_data, CodcasterData, ASSET_TYPE_CODCASTERDATA>
	{
	public:
		static constexpr auto folder = "codcasterdata";
		static constexpr auto extension = ".codcasterdatab";

		template <typename Walk>
		static void walk(Walk walk, CodcasterData& asset);
	};

	extern template class walked_asset<codcaster_data, CodcasterData, ASSET_TYPE_CODCASTERDATA>;

	class light_state : public walked_asset<light_state, LightState, ASSET_TYPE_LIGHTSTATE>
	{
	public:
		static constexpr auto folder = "lightstate";
		static constexpr auto extension = ".lightstateb";

		template <typename Walk>
		static void walk(Walk walk, LightState& asset);
	};

	extern template class walked_asset<light_state, LightState, ASSET_TYPE_LIGHTSTATE>;

	class ai_interaction : public walked_asset<ai_interaction, AIInteraction, ASSET_TYPE_AI_INTERACTION>
	{
	public:
		static constexpr auto folder = "aiinteraction";
		static constexpr auto extension = ".aiinteractionb";

		template <typename Walk>
		static void walk(Walk walk, AIInteraction& asset);
	};

	extern template class walked_asset<ai_interaction, AIInteraction, ASSET_TYPE_AI_INTERACTION>;

	class objective_data : public walked_asset<objective_data, ObjectiveData, ASSET_TYPE_OBJECTIVEDATA>
	{
	public:
		static constexpr auto folder = "objectivedata";
		static constexpr auto extension = ".objectivedatab";

		template <typename Walk>
		static void walk(Walk walk, ObjectiveData& asset);
	};

	extern template class walked_asset<objective_data, ObjectiveData, ASSET_TYPE_OBJECTIVEDATA>;

	class font : public walked_asset<font, Font, ASSET_TYPE_FONT>
	{
	public:
		static constexpr auto folder = "font";
		static constexpr auto extension = ".fontb";

		template <typename Walk>
		static void walk(Walk walk, Font& asset);
	};

	extern template class walked_asset<font, Font, ASSET_TYPE_FONT>;

	class motion_matching_features : public walked_asset<motion_matching_features, MotionMatchingFeatures, ASSET_TYPE_MOTIONMATCHINGFEATURES>
	{
	public:
		static constexpr auto folder = "motionmatchingfeatures";
		static constexpr auto extension = ".motionmatchingfeaturesb";

		template <typename Walk>
		static void walk(Walk walk, MotionMatchingFeatures& asset);
	};

	extern template class walked_asset<motion_matching_features, MotionMatchingFeatures, ASSET_TYPE_MOTIONMATCHINGFEATURES>;

	class motion_matching_set : public walked_asset<motion_matching_set, MotionMatchingSet, ASSET_TYPE_MOTIONMATCHINGSET>
	{
	public:
		static constexpr auto folder = "motionmatchingset";
		static constexpr auto extension = ".motionmatchingsetb";

		template <typename Walk>
		static void walk(Walk walk, MotionMatchingSet& asset);
	};

	extern template class walked_asset<motion_matching_set, MotionMatchingSet, ASSET_TYPE_MOTIONMATCHINGSET>;

	class game_type_stat_data : public walked_asset<game_type_stat_data, GameTypeStatData, ASSET_TYPE_GAMETYPESTATDATA>
	{
	public:
		static constexpr auto folder = "gametypestatdata";
		static constexpr auto extension = ".gametypestatdatab";

		template <typename Walk>
		static void walk(Walk walk, GameTypeStatData& asset);
	};

	extern template class walked_asset<game_type_stat_data, GameTypeStatData, ASSET_TYPE_GAMETYPESTATDATA>;

	class font_icon : public walked_asset<font_icon, FontIcon, ASSET_TYPE_FONTICON>
	{
	public:
		static constexpr auto folder = "fonticon";
		static constexpr auto extension = ".fonticonb";

		template <typename Walk>
		static void walk(Walk walk, FontIcon& asset);
	};

	extern template class walked_asset<font_icon, FontIcon, ASSET_TYPE_FONTICON>;

	class callout_marker_ping_wheel : public walked_asset<callout_marker_ping_wheel, CalloutMarkerPingWheel, ASSET_TYPE_CALLOUTMARKERPINGWHEEL>
	{
	public:
		static constexpr auto folder = "calloutmarkerpingwheel";
		static constexpr auto extension = ".calloutmarkerpingwheelb";

		template <typename Walk>
		static void walk(Walk walk, CalloutMarkerPingWheel& asset);
	};

	extern template class walked_asset<callout_marker_ping_wheel, CalloutMarkerPingWheel, ASSET_TYPE_CALLOUTMARKERPINGWHEEL>;

	class ziv_art : public walked_asset<ziv_art, ZivArt, ASSET_TYPE_ZIVART>
	{
	public:
		static constexpr auto folder = "zivart";
		static constexpr auto extension = ".zivartb";

		template <typename Walk>
		static void walk(Walk walk, ZivArt& asset);
	};

	extern template class walked_asset<ziv_art, ZivArt, ASSET_TYPE_ZIVART>;

	class achievement : public walked_asset<achievement, Achievement, ASSET_TYPE_ACHIEVEMENT>
	{
	public:
		static constexpr auto folder = "achievement";
		static constexpr auto extension = ".achievementb";

		template <typename Walk>
		static void walk(Walk walk, Achievement& asset);
	};

	extern template class walked_asset<achievement, Achievement, ASSET_TYPE_ACHIEVEMENT>;

	class achievement_list : public walked_asset<achievement_list, AchievementList, ASSET_TYPE_ACHIEVEMENTLIST>
	{
	public:
		static constexpr auto folder = "achievementlist";
		static constexpr auto extension = ".achievementlistb";

		template <typename Walk>
		static void walk(Walk walk, AchievementList& asset);
	};

	extern template class walked_asset<achievement_list, AchievementList, ASSET_TYPE_ACHIEVEMENTLIST>;

	class league_play_seasons : public walked_asset<league_play_seasons, LeaguePlaySeasons, ASSET_TYPE_LEAGUEPLAYSEASONS>
	{
	public:
		static constexpr auto folder = "leagueplayseasons";
		static constexpr auto extension = ".leagueplayseasonsb";

		template <typename Walk>
		static void walk(Walk walk, LeaguePlaySeasons& asset);
	};

	extern template class walked_asset<league_play_seasons, LeaguePlaySeasons, ASSET_TYPE_LEAGUEPLAYSEASONS>;

	class callout_marker_ping_metadata : public walked_asset<callout_marker_ping_metadata, CalloutMarkerPingMetadata, ASSET_TYPE_CALLOUTMARKERPINGMETADATA>
	{
	public:
		static constexpr auto folder = "calloutmarkerpingmetadata";
		static constexpr auto extension = ".calloutmarkerpingmetadatab";

		template <typename Walk>
		static void walk(Walk walk, CalloutMarkerPingMetadata& asset);
	};

	extern template class walked_asset<callout_marker_ping_metadata, CalloutMarkerPingMetadata, ASSET_TYPE_CALLOUTMARKERPINGMETADATA>;

	class game_mode_def : public walked_asset<game_mode_def, GameMode, ASSET_TYPE_GAMEMODE>
	{
	public:
		static constexpr auto folder = "gamemode";
		static constexpr auto extension = ".gamemodeb";

		template <typename Walk>
		static void walk(Walk walk, GameMode& asset);
	};

	extern template class walked_asset<game_mode_def, GameMode, ASSET_TYPE_GAMEMODE>;

	class project : public walked_asset<project, Project, ASSET_TYPE_PROJECT>
	{
	public:
		static constexpr auto folder = "project";
		static constexpr auto extension = ".projectb";

		template <typename Walk>
		static void walk(Walk walk, Project& asset);
	};

	extern template class walked_asset<project, Project, ASSET_TYPE_PROJECT>;

	class project_table : public walked_asset<project_table, ProjectTable, ASSET_TYPE_PROJECTTABLE>
	{
	public:
		static constexpr auto folder = "projecttable";
		static constexpr auto extension = ".projecttableb";

		template <typename Walk>
		static void walk(Walk walk, ProjectTable& asset);
	};

	extern template class walked_asset<project_table, ProjectTable, ASSET_TYPE_PROJECTTABLE>;

	class audio_visualizer : public walked_asset<audio_visualizer, AudioVisualizer, ASSET_TYPE_AUDIOVISUALIZER>
	{
	public:
		static constexpr auto folder = "audiovisualizer";
		static constexpr auto extension = ".audiovisualizerb";

		template <typename Walk>
		static void walk(Walk walk, AudioVisualizer& asset);
	};

	extern template class walked_asset<audio_visualizer, AudioVisualizer, ASSET_TYPE_AUDIOVISUALIZER>;

	class name_plate_settings : public walked_asset<name_plate_settings, NamePlateSettings, ASSET_TYPE_NAMEPLATESETTINGS>
	{
	public:
		static constexpr auto folder = "nameplatesettings";
		static constexpr auto extension = ".nameplatesettingsb";

		template <typename Walk>
		static void walk(Walk walk, NamePlateSettings& asset);
	};

	extern template class walked_asset<name_plate_settings, NamePlateSettings, ASSET_TYPE_NAMEPLATESETTINGS>;

	class reactive_audio_params : public walked_asset<reactive_audio_params, ReactiveAudioParams, ASSET_TYPE_REACTIVEAUDIOPARAMS>
	{
	public:
		static constexpr auto folder = "reactiveaudioparams";
		static constexpr auto extension = ".reactiveaudioparamsb";

		template <typename Walk>
		static void walk(Walk walk, ReactiveAudioParams& asset);
	};

	extern template class walked_asset<reactive_audio_params, ReactiveAudioParams, ASSET_TYPE_REACTIVEAUDIOPARAMS>;

	class impact_sfx_table : public walked_asset<impact_sfx_table, ImpactSfxTable, ASSET_TYPE_IMPACTSFXTABLE>
	{
	public:
		static constexpr auto folder = "impactsfxtable";
		static constexpr auto extension = ".impactsfxtableb";

		template <typename Walk>
		static void walk(Walk walk, ImpactSfxTable& asset);
	};

	extern template class walked_asset<impact_sfx_table, ImpactSfxTable, ASSET_TYPE_IMPACTSFXTABLE>;

	class snd_table : public walked_asset<snd_table, SndTable, ASSET_TYPE_SNDTABLE>
	{
	public:
		static constexpr auto folder = "sndtable";
		static constexpr auto extension = ".sndtableb";

		template <typename Walk>
		static void walk(Walk walk, SndTable& asset);
	};

	extern template class walked_asset<snd_table, SndTable, ASSET_TYPE_SNDTABLE>;

	class equipment_sfx : public walked_asset<equipment_sfx, EquipmentSfx, ASSET_TYPE_EQUIPMENTSFX>
	{
	public:
		static constexpr auto folder = "equipmentsfx";
		static constexpr auto extension = ".equipmentsfxb";

		template <typename Walk>
		static void walk(Walk walk, EquipmentSfx& asset);
	};

	extern template class walked_asset<equipment_sfx, EquipmentSfx, ASSET_TYPE_EQUIPMENTSFX>;

	class shock : public walked_asset<shock, Shock, ASSET_TYPE_SHOCK>
	{
	public:
		static constexpr auto folder = "shock";
		static constexpr auto extension = ".shockb";

		template <typename Walk>
		static void walk(Walk walk, Shock& asset);
	};

	extern template class walked_asset<shock, Shock, ASSET_TYPE_SHOCK>;

	class storage_file : public walked_asset<storage_file, StorageFile, ASSET_TYPE_STORAGEFILE>
	{
	public:
		static constexpr auto folder = "storagefile";
		static constexpr auto extension = ".storagefileb";

		template <typename Walk>
		static void walk(Walk walk, StorageFile& asset);
	};

	extern template class walked_asset<storage_file, StorageFile, ASSET_TYPE_STORAGEFILE>;

	class tracker_footstep_fx : public walked_asset<tracker_footstep_fx, TrackerFootstepFx, ASSET_TYPE_TRACKERFOOTSTEPFX>
	{
	public:
		static constexpr auto folder = "trackerfootstepfx";
		static constexpr auto extension = ".trackerfootstepfxb";

		template <typename Walk>
		static void walk(Walk walk, TrackerFootstepFx& asset);
	};

	extern template class walked_asset<tracker_footstep_fx, TrackerFootstepFx, ASSET_TYPE_TRACKERFOOTSTEPFX>;

	class player_spawn_influencer : public walked_asset<player_spawn_influencer, PlayerSpawnInfluencer, ASSET_TYPE_PLAYERSPAWNINFLUENCER>
	{
	public:
		static constexpr auto folder = "playerspawninfluencer";
		static constexpr auto extension = ".playerspawninfluencerb";

		template <typename Walk>
		static void walk(Walk walk, PlayerSpawnInfluencer& asset);
	};

	extern template class walked_asset<player_spawn_influencer, PlayerSpawnInfluencer, ASSET_TYPE_PLAYERSPAWNINFLUENCER>;

	class map_info : public walked_asset<map_info, MapInfo, ASSET_TYPE_MAPINFO>
	{
	public:
		static constexpr auto folder = "mapinfo";
		static constexpr auto extension = ".mapinfob";

		template <typename Walk>
		static void walk(Walk walk, MapInfo& asset);
	};

	extern template class walked_asset<map_info, MapInfo, ASSET_TYPE_MAPINFO>;

	class map_table : public walked_asset<map_table, MapTable, ASSET_TYPE_MAPTABLE>
	{
	public:
		static constexpr auto folder = "maptable";
		static constexpr auto extension = ".maptableb";

		template <typename Walk>
		static void walk(Walk walk, MapTable& asset);
	};

	extern template class walked_asset<map_table, MapTable, ASSET_TYPE_MAPTABLE>;

	class game_type : public walked_asset<game_type, GameType, ASSET_TYPE_GAMETYPE>
	{
	public:
		static constexpr auto folder = "gametype";
		static constexpr auto extension = ".gametypeb";

		template <typename Walk>
		static void walk(Walk walk, GameType& asset);
	};

	extern template class walked_asset<game_type, GameType, ASSET_TYPE_GAMETYPE>;

	class game_type_table : public walked_asset<game_type_table, GameTypeTable, ASSET_TYPE_GAMETYPETABLE>
	{
	public:
		static constexpr auto folder = "gametypetable";
		static constexpr auto extension = ".gametypetableb";

		template <typename Walk>
		static void walk(Walk walk, GameTypeTable& asset);
	};

	extern template class walked_asset<game_type_table, GameTypeTable, ASSET_TYPE_GAMETYPETABLE>;

	class sound_speaker_map : public walked_asset<sound_speaker_map, SoundSpeakerMap, ASSET_TYPE_SOUNDSPEAKERMAP>
	{
	public:
		static constexpr auto folder = "soundspeakermap";
		static constexpr auto extension = ".soundspeakermapb";

		template <typename Walk>
		static void walk(Walk walk, SoundSpeakerMap& asset);
	};

	extern template class walked_asset<sound_speaker_map, SoundSpeakerMap, ASSET_TYPE_SOUNDSPEAKERMAP>;

	class ai_shoot_styles_list : public walked_asset<ai_shoot_styles_list, AIShootStylesList, ASSET_TYPE_AISHOOTSTYLESLIST>
	{
	public:
		static constexpr auto folder = "aishootstyleslist";
		static constexpr auto extension = ".aishootstyleslistb";

		template <typename Walk>
		static void walk(Walk walk, AIShootStylesList& asset);
	};

	extern template class walked_asset<ai_shoot_styles_list, AIShootStylesList, ASSET_TYPE_AISHOOTSTYLESLIST>;

	class operator_list : public walked_asset<operator_list, OperatorList, ASSET_TYPE_OPERATORLIST>
	{
	public:
		static constexpr auto folder = "operatorlist";
		static constexpr auto extension = ".operatorlistb";

		template <typename Walk>
		static void walk(Walk walk, OperatorList& asset);
	};

	extern template class walked_asset<operator_list, OperatorList, ASSET_TYPE_OPERATORLIST>;

	class conversation : public walked_asset<conversation, Conversation, ASSET_TYPE_CONVERSATION>
	{
	public:
		static constexpr auto folder = "conversation";
		static constexpr auto extension = ".conversationb";

		template <typename Walk>
		static void walk(Walk walk, Conversation& asset);
	};

	extern template class walked_asset<conversation, Conversation, ASSET_TYPE_CONVERSATION>;

	class dismemberment : public walked_asset<dismemberment, Dismemberment, ASSET_TYPE_DISMEMBERMENT>
	{
	public:
		static constexpr auto folder = "dismemberment";
		static constexpr auto extension = ".dismembermentb";

		template <typename Walk>
		static void walk(Walk walk, Dismemberment& asset);
	};

	extern template class walked_asset<dismemberment, Dismemberment, ASSET_TYPE_DISMEMBERMENT>;

	class operator_skin : public walked_asset<operator_skin, OperatorSkin, ASSET_TYPE_OPERATORSKIN>
	{
	public:
		static constexpr auto folder = "operatorskin";
		static constexpr auto extension = ".operatorskinb";

		template <typename Walk>
		static void walk(Walk walk, OperatorSkin& asset);
	};

	extern template class walked_asset<operator_skin, OperatorSkin, ASSET_TYPE_OPERATORSKIN>;

	class ai_obstacle : public walked_asset<ai_obstacle, AIObstacle, ASSET_TYPE_AIOBSTACLE>
	{
	public:
		static constexpr auto folder = "aiobstacle";
		static constexpr auto extension = ".aiobstacleb";

		template <typename Walk>
		static void walk(Walk walk, AIObstacle& asset);
	};

	extern template class walked_asset<ai_obstacle, AIObstacle, ASSET_TYPE_AIOBSTACLE>;

	class char_coll_bounds : public walked_asset<char_coll_bounds, CharCollBounds, ASSET_TYPE_CHARCOLLBOUNDS>
	{
	public:
		static constexpr auto folder = "charcollbounds";
		static constexpr auto extension = ".charcollboundsb";

		template <typename Walk>
		static void walk(Walk walk, CharCollBounds& asset);
	};

	extern template class walked_asset<char_coll_bounds, CharCollBounds, ASSET_TYPE_CHARCOLLBOUNDS>;

	class pbg_post_fx_bundle_nvt : public walked_asset<pbg_post_fx_bundle_nvt, PBGPostFxBundleNvt, ASSET_TYPE_PBGPOSTFXBUNDLENVT>
	{
	public:
		static constexpr auto folder = "pbgpostfxbundlenvt";
		static constexpr auto extension = ".pbgpostfxbundlenvtb";

		template <typename Walk>
		static void walk(Walk walk, PBGPostFxBundleNvt& asset);
	};

	extern template class walked_asset<pbg_post_fx_bundle_nvt, PBGPostFxBundleNvt, ASSET_TYPE_PBGPOSTFXBUNDLENVT>;

	class weather_tile : public walked_asset<weather_tile, WeatherTile, ASSET_TYPE_WEATHERTILE>
	{
	public:
		static constexpr auto folder = "weathertile";
		static constexpr auto extension = ".weathertileb";

		template <typename Walk>
		static void walk(Walk walk, WeatherTile& asset);
	};

	extern template class walked_asset<weather_tile, WeatherTile, ASSET_TYPE_WEATHERTILE>;

	class indoor_exclusion_tile : public walked_asset<indoor_exclusion_tile, IndoorExclusionTile, ASSET_TYPE_INDOOREXCLUSIONTILE>
	{
	public:
		static constexpr auto folder = "indoorexclusiontile";
		static constexpr auto extension = ".indoorexclusiontileb";

		template <typename Walk>
		static void walk(Walk walk, IndoorExclusionTile& asset);
	};

	extern template class walked_asset<indoor_exclusion_tile, IndoorExclusionTile, ASSET_TYPE_INDOOREXCLUSIONTILE>;

	class xanim_tree : public walked_asset<xanim_tree, XAnimTree, ASSET_TYPE_XANIMTREE>
	{
	public:
		static constexpr auto folder = "xanimtree";
		static constexpr auto extension = ".xanimtreeb";

		template <typename Walk>
		static void walk(Walk walk, XAnimTree& asset);
	};

	extern template class walked_asset<xanim_tree, XAnimTree, ASSET_TYPE_XANIMTREE>;

	class localize_asset_entry_dev : public walked_asset<localize_asset_entry_dev, LocalizeAssetEntryDev, ASSET_TYPE_LOCALIZEASSETENTRYDEV>
	{
	public:
		static constexpr auto folder = "localizeassetentrydev";
		static constexpr auto extension = ".localizeassetentrydevb";

		template <typename Walk>
		static void walk(Walk walk, LocalizeAssetEntryDev& asset);
	};

	extern template class walked_asset<localize_asset_entry_dev, LocalizeAssetEntryDev, ASSET_TYPE_LOCALIZEASSETENTRYDEV>;

	class xanim_set_parameters : public walked_asset<xanim_set_parameters, XAnimSetParameters, ASSET_TYPE_XANIMSETPARAMETERS>
	{
	public:
		static constexpr auto folder = "xanimsetparameters";
		static constexpr auto extension = ".xanimsetparametersb";

		template <typename Walk>
		static void walk(Walk walk, XAnimSetParameters& asset);
	};

	extern template class walked_asset<xanim_set_parameters, XAnimSetParameters, ASSET_TYPE_XANIMSETPARAMETERS>;

	class custom_damage_pattern : public walked_asset<custom_damage_pattern, CustomDamagePattern, ASSET_TYPE_CUSTOMDAMAGEPATTERN>
	{
	public:
		static constexpr auto folder = "customdamagepattern";
		static constexpr auto extension = ".customdamagepatternb";

		template <typename Walk>
		static void walk(Walk walk, CustomDamagePattern& asset);
	};

	extern template class walked_asset<custom_damage_pattern, CustomDamagePattern, ASSET_TYPE_CUSTOMDAMAGEPATTERN>;

	class weapon_tunables : public walked_asset<weapon_tunables, WeaponTunables, ASSET_TYPE_WEAPONTUNABLES>
	{
	public:
		static constexpr auto folder = "weapontunables";
		static constexpr auto extension = ".weapontunablesb";

		template <typename Walk>
		static void walk(Walk walk, WeaponTunables& asset);
	};

	extern template class walked_asset<weapon_tunables, WeaponTunables, ASSET_TYPE_WEAPONTUNABLES>;

	class reactive_audio_package : public walked_asset<reactive_audio_package, ReactiveAudioPackage, ASSET_TYPE_REACTIVEAUDIOPACKAGE>
	{
	public:
		static constexpr auto folder = "reactiveaudiopackage";
		static constexpr auto extension = ".reactiveaudiopackageb";

		template <typename Walk>
		static void walk(Walk walk, ReactiveAudioPackage& asset);
	};

	extern template class walked_asset<reactive_audio_package, ReactiveAudioPackage, ASSET_TYPE_REACTIVEAUDIOPACKAGE>;

	class ambient_sfx_package : public walked_asset<ambient_sfx_package, AmbientSfxPackage, ASSET_TYPE_AMBIENTSFXPACKAGE>
	{
	public:
		static constexpr auto folder = "ambientsfxpackage";
		static constexpr auto extension = ".ambientsfxpackageb";

		template <typename Walk>
		static void walk(Walk walk, AmbientSfxPackage& asset);
	};

	extern template class walked_asset<ambient_sfx_package, AmbientSfxPackage, ASSET_TYPE_AMBIENTSFXPACKAGE>;

	class object_store_project : public walked_asset<object_store_project, ObjectStoreProject, ASSET_TYPE_OBJECTSTOREPROJECT>
	{
	public:
		static constexpr auto folder = "objectstoreproject";
		static constexpr auto extension = ".objectstoreprojectb";

		template <typename Walk>
		static void walk(Walk walk, ObjectStoreProject& asset);
	};

	extern template class walked_asset<object_store_project, ObjectStoreProject, ASSET_TYPE_OBJECTSTOREPROJECT>;

	class object_store_game_mode : public walked_asset<object_store_game_mode, ObjectStoreGameMode, ASSET_TYPE_OBJECTSTOREGAMEMODE>
	{
	public:
		static constexpr auto folder = "objectstoregamemode";
		static constexpr auto extension = ".objectstoregamemodeb";

		template <typename Walk>
		static void walk(Walk walk, ObjectStoreGameMode& asset);
	};

	extern template class walked_asset<object_store_game_mode, ObjectStoreGameMode, ASSET_TYPE_OBJECTSTOREGAMEMODE>;

	class procedural_bone_lod_settings : public walked_asset<procedural_bone_lod_settings, ProceduralBoneLodSettings, ASSET_TYPE_PROCEDURALBONELODSETTINGS>
	{
	public:
		static constexpr auto folder = "proceduralbonelodsettings";
		static constexpr auto extension = ".proceduralbonelodsettingsb";

		template <typename Walk>
		static void walk(Walk walk, ProceduralBoneLodSettings& asset);
	};

	extern template class walked_asset<procedural_bone_lod_settings, ProceduralBoneLodSettings, ASSET_TYPE_PROCEDURALBONELODSETTINGS>;

	class snd_master_preset : public walked_asset<snd_master_preset, SndMasterPreset, ASSET_TYPE_SNDMASTERPRESET>
	{
	public:
		static constexpr auto folder = "sndmasterpreset";
		static constexpr auto extension = ".sndmasterpresetb";

		template <typename Walk>
		static void walk(Walk walk, SndMasterPreset& asset);
	};

	extern template class walked_asset<snd_master_preset, SndMasterPreset, ASSET_TYPE_SNDMASTERPRESET>;

	class material_flipbook_params : public walked_asset<material_flipbook_params, MaterialFlipbookParams, ASSET_TYPE_MATERIALFLIPBOOKPARAMS>
	{
	public:
		static constexpr auto folder = "materialflipbookparams";
		static constexpr auto extension = ".materialflipbookparamsb";

		template <typename Walk>
		static void walk(Walk walk, MaterialFlipbookParams& asset);
	};

	extern template class walked_asset<material_flipbook_params, MaterialFlipbookParams, ASSET_TYPE_MATERIALFLIPBOOKPARAMS>;

	class material_uv_distortion_params : public walked_asset<material_uv_distortion_params, MaterialUVDistortionParams, ASSET_TYPE_MATERIALUVDISTORTIONPARAMS>
	{
	public:
		static constexpr auto folder = "materialuvdistortionparams";
		static constexpr auto extension = ".materialuvdistortionparamsb";

		template <typename Walk>
		static void walk(Walk walk, MaterialUVDistortionParams& asset);
	};

	extern template class walked_asset<material_uv_distortion_params, MaterialUVDistortionParams, ASSET_TYPE_MATERIALUVDISTORTIONPARAMS>;

	class reactive_vfx_package : public walked_asset<reactive_vfx_package, ReactiveVfxPackage, ASSET_TYPE_REACTIVEVFXPACKAGE>
	{
	public:
		static constexpr auto folder = "reactivevfxpackage";
		static constexpr auto extension = ".reactivevfxpackageb";

		template <typename Walk>
		static void walk(Walk walk, ReactiveVfxPackage& asset);
	};

	extern template class walked_asset<reactive_vfx_package, ReactiveVfxPackage, ASSET_TYPE_REACTIVEVFXPACKAGE>;

	class attachment_blueprint : public walked_asset<attachment_blueprint, AttachmentBlueprint, ASSET_TYPE_ATTACHMENTBLUEPRINT>
	{
	public:
		static constexpr auto folder = "attachmentblueprint";
		static constexpr auto extension = ".attachmentblueprintb";

		template <typename Walk>
		static void walk(Walk walk, AttachmentBlueprint& asset);
	};

	extern template class walked_asset<attachment_blueprint, AttachmentBlueprint, ASSET_TYPE_ATTACHMENTBLUEPRINT>;

	class weapon_blueprint : public walked_asset<weapon_blueprint, WeaponBlueprint, ASSET_TYPE_WEAPONBLUEPRINT>
	{
	public:
		static constexpr auto folder = "weaponblueprint";
		static constexpr auto extension = ".weaponblueprintb";

		template <typename Walk>
		static void walk(Walk walk, WeaponBlueprint& asset);
	};

	extern template class walked_asset<weapon_blueprint, WeaponBlueprint, ASSET_TYPE_WEAPONBLUEPRINT>;

	class reactive_operator : public walked_asset<reactive_operator, ReactiveOperator, ASSET_TYPE_REACTIVEOPERATOR>
	{
	public:
		static constexpr auto folder = "reactiveoperator";
		static constexpr auto extension = ".reactiveoperatorb";

		template <typename Walk>
		static void walk(Walk walk, ReactiveOperator& asset);
	};

	extern template class walked_asset<reactive_operator, ReactiveOperator, ASSET_TYPE_REACTIVEOPERATOR>;

	class player_spawn_settings : public walked_asset<player_spawn_settings, PlayerSpawnSettings, ASSET_TYPE_PLAYERSPAWNSETTINGS>
	{
	public:
		static constexpr auto folder = "playerspawnsettings";
		static constexpr auto extension = ".playerspawnsettingsb";

		template <typename Walk>
		static void walk(Walk walk, PlayerSpawnSettings& asset);
	};

	extern template class walked_asset<player_spawn_settings, PlayerSpawnSettings, ASSET_TYPE_PLAYERSPAWNSETTINGS>;

	class water_buoyancy : public walked_asset<water_buoyancy, WaterBuoyancy, ASSET_TYPE_WATERBUOYANCY>
	{
	public:
		static constexpr auto folder = "waterbuoyancy";
		static constexpr auto extension = ".waterbuoyancyb";

		template <typename Walk>
		static void walk(Walk walk, WaterBuoyancy& asset);
	};

	extern template class walked_asset<water_buoyancy, WaterBuoyancy, ASSET_TYPE_WATERBUOYANCY>;

	class generic_blueprint : public walked_asset<generic_blueprint, GenericBlueprint, ASSET_TYPE_GENERICBLUEPRINT>
	{
	public:
		static constexpr auto folder = "genericblueprint";
		static constexpr auto extension = ".genericblueprintb";

		template <typename Walk>
		static void walk(Walk walk, GenericBlueprint& asset);
	};

	extern template class walked_asset<generic_blueprint, GenericBlueprint, ASSET_TYPE_GENERICBLUEPRINT>;
}
