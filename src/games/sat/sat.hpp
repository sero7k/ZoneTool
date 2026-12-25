#pragma once

#include <zonetool.hpp>

#include "structs.hpp"

#define SAT_ASSETS(x) \
	x(ASSET_TYPE_XANIMPAYLOAD, xanim_payload, XAnimPayload) \
	x(ASSET_TYPE_IKPARAMETERS, ik_parameters, IKParameters) \
	x(ASSET_TYPE_MLDEFORMERBINDING, ml_deformer_binding, MLDeformerBinding) \
	x(ASSET_TYPE_MLDEFORMER, ml_deformer, MLDeformer) \
	x(ASSET_TYPE_XMODELALIAS, xmodel_alias, XModelAlias) \
	x(ASSET_TYPE_VIRTUALCUTOUTMAP, virtual_cutout_map, VirtualCutoutMap) \
	x(ASSET_TYPE_SPATIALCINEMATICS, spatial_cinematics, SpatialCinematics) \
	x(ASSET_TYPE_STREAMTREEASSET, stream_tree_asset, StreamTreeAsset) \
	x(ASSET_TYPE_SOCULLINGOCCLUSION, so_culling_occlusion, SOcullingOcclusion) \
	x(ASSET_TYPE_VEHICLETUNABLES, vehicle_tunables, VehicleTunables) \
	x(ASSET_TYPE_XANIMSETALIAS, animset_alias, XAnimSetAlias) \
	x(ASSET_TYPE_XANIMSETSTATE, animset_state, XAnimSetState) \
	x(ASSET_TYPE_CUSTOMDAMAGEPATTERN, custom_damage_pattern, CustomDamagePattern) \
	x(ASSET_TYPE_SNDMUSICSET, snd_music_set, SndMusicSet) \
	x(ASSET_TYPE_RAWFILE, rawfile, RawFile) \
	x(ASSET_TYPE_KEY_VALUE_PAIRS, key_value_pairs, KeyValuePairs) \
	x(ASSET_TYPE_LOCALIZE_ENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_ATTACHMENT, weapon_attachment, WeaponAttachment) \
	x(ASSET_TYPE_VFX_PACKAGE, vfx_package, WeaponVFXPackage) \
	x(ASSET_TYPE_GESTURE, gesture, Gesture) \
	x(ASSET_TYPE_RETICLE, reticle_def, ReticleDef) \
	x(ASSET_TYPE_ANIM_PACKAGE, weapon_anim_package, WeaponAnimPackage) \
	x(ASSET_TYPE_SFX_PACKAGE, sfx_package, WeaponSFXPackage) \
	x(ASSET_TYPE_TRACER, tracer_def, TracerDef) \
	x(ASSET_TYPE_LASER, laser_def, LaserDef) \
	x(ASSET_TYPE_BLEND_SPACE_2D, blend_space_2d, BlendSpace2DDef) \
	x(ASSET_TYPE_FOOTSTEP_VFX, footstep_vfx, FootstepVFX) \
	x(ASSET_TYPE_PARTICLE_SIM_ANIMATION, particle_sim_animation, FxParticleSimAnimation) \
	x(ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET, physics_vfx_event, PhysicsVFXEventAsset) \
	x(ASSET_TYPE_CLOTH_ASSET, cloth_asset, ClothAsset) \
	x(ASSET_TYPE_SURFACE_FX, surface_fx, SurfaceFxTable) \
	x(ASSET_TYPE_NET_CONST_STRINGS, net_const_strings, NetConstStrings) \
	x(ASSET_TYPE_IMAGE, gfx_image, GfxImage) \
	x(ASSET_TYPE_XMODEL_SURFS, xmodel_surfs, XModelSurfs) \
	x(ASSET_TYPE_XMODEL, xmodel, XModel) \
	x(ASSET_TYPE_MATERIAL, material, Material) \
	x(ASSET_TYPE_TECHNIQUE_SET, technique_set, MaterialTechniqueSet) \
	x(ASSET_TYPE_COMPUTESHADER, compute_shader, ComputeShader) \
	x(ASSET_TYPE_LIBSHADER, lib_shader, MaterialLibShader) \
	x(ASSET_TYPE_MATERIALANIMATION, material_animation, MaterialAnimation) \
	x(ASSET_TYPE_MATERIALANIMATIONPARAMS, material_animation_params, MaterialAnimationParams) \
	x(ASSET_TYPE_MATERIALTINTANIMATIONPARAMS, material_tint_animation_params, MaterialTintAnimationParams) \
	x(ASSET_TYPE_MATERIALUVANIMATIONPARAMS, material_uv_animation_params, MaterialUVAnimationParams) \
	x(ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS, material_camo_animation_params, MaterialCamoAnimationParams) \
	x(ASSET_TYPE_XMODEL_DETAIL_COLLISION, xmodel_detail_collision, XModelDetailCollision) \
	x(ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, physics_sfx_event, PhysicsSFXEventAsset) \
	x(ASSET_TYPE_PHYSICSASSET, physics_asset, PhysicsAsset) \
	x(ASSET_TYPE_RAGDOLLASSET, ragdoll_asset, RagdollAsset) \
	x(ASSET_TYPE_PHYSICS_FX_SHAPE, physics_fx_shape, PhysicsFXShape) \
	x(ASSET_TYPE_PHYSICS_FX_PIPELINE, physics_fx_pipeline, PhysicsFXPipeline) \
	x(ASSET_TYPE_SCRIPTBRUSHMODEL, script_brush_model, ScriptBrushModelDef) \
	x(ASSET_TYPE_GFXUMBRATOME, gfx_umbra_tome, GfxUmbraTome) \
	x(ASSET_TYPE_SNDASSET, snd_asset, SndAsset) \
	x(ASSET_TYPE_DECAL_VOLUME_MATERIAL, decal_volume_material, GfxDecalVolumeMaterial) \
	x(ASSET_TYPE_DECAL_VOLUME_MASK, decal_volume_mask, GfxDecalVolumeMask) \
	x(ASSET_TYPE_VFX, vfx, ParticleSystemDef) \
	x(ASSET_TYPE_VECTORFIELD, vector_field, VectorField) \
	x(ASSET_TYPE_ACCESSORY, accessory_def, AccessoryDef) \
	x(ASSET_TYPE_AIANIMSETTINGS, ai_anim_settings, AIAnimSettings) \
	x(ASSET_TYPE_AI_ASM, ai_asm, ASM) \
	x(ASSET_TYPE_BEHAVIOR_TREE, behavior_tree, BehaviorTree) \
	x(ASSET_TYPE_BEHAVIORSEQUENCER, behavior_sequencer, BehaviorSequencer) \
	x(ASSET_TYPE_AI_EVENTLIST, ai_event_list, AIEventList) \
	x(ASSET_TYPE_BULLET_PENETRATION, bullet_penetration, BulletPenetration) \
	x(ASSET_TYPE_CAMO, camo, Camo) \
	x(ASSET_TYPE_CARRY_OBJECT, carry_object, CarryObjectDef) \
	x(ASSET_TYPE_CINEMATIC_MOTION, cinematic_motion, CinematicMotionDef) \
	x(ASSET_TYPE_MOVINGPLATFORM, moving_platform, MovingPlatform) \
	x(ASSET_TYPE_CLIENT_CHARACTER, client_character, ClientCharacter) \
	x(ASSET_TYPE_MOVIE, movie, Movie) \
	x(ASSET_TYPE_SCENARIO, scenario, Scenario) \
	x(ASSET_TYPE_COLLISION_TILE, collision_tile, CollisionTile) \
	x(ASSET_TYPE_COVER_SELECTOR, cover_selector, CoverSelector) \
	x(ASSET_TYPE_DDL, ddl_file, DDLFile) \
	x(ASSET_TYPE_DLOG_SCHEMA, dlog_schema, DLogSchema) \
	x(ASSET_TYPE_XANIM_DYNAMICBONES, dynamic_bones, XAnimDynamicBones) \
	x(ASSET_TYPE_XANIMCURVE, anim_curve, XAnimCurve) \
	x(ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH, bone_follower_mapping_graph, BoneFollowerMappingGraph) \
	x(ASSET_TYPE_BONETOGGLEPARAMS, bone_toggle_params, BoneToggleParams) \
	x(ASSET_TYPE_CURVE, curve, Curve) \
	x(ASSET_TYPE_DYN_ENTITY_LIST, dyn_entity_list, DynEntityList) \
	x(ASSET_TYPE_EDGE_LIST, map_edge_list, MapEdgeList) \
	x(ASSET_TYPE_ENEMY_SELECTOR, enemy_selector, EnemySelector) \
	x(ASSET_TYPE_FOG_SPLINE, fog_spline, GfxFogSpline) \
	x(ASSET_TYPE_FXWORLD, fx_world, FxWorld) \
	x(ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, fx_world_transient_zone, FxWorldTransientZone) \
	x(ASSET_TYPE_WATERSYSTEM, water_system, WaterSystem) \
	x(ASSET_TYPE_WATERVIS, water_vis, WaterVis) \
	x(ASSET_TYPE_SCRIPTABLEVARIANT, scriptable_variant, ScriptableVariant) \
	x(ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, map_voxelized_state_format, MapVoxelizedStateFormat) \
	x(ASSET_TYPE_GLASSWORLD, glass_world, GlassWorld) \
	x(ASSET_TYPE_GRADING_CLUT, grading_clut, GfxGradingClut) \
	x(ASSET_TYPE_HUDOUTLINE, hud_outline, HudOutlineDef) \
	x(ASSET_TYPE_HWCONFIG, hw_config, HwConfig) \
	x(ASSET_TYPE_HWCONFIGURATORINFO, hw_configurator_info, HwConfiguratorInfo) \
	x(ASSET_TYPE_HWCONFIGTIEREDGROUP, hw_config_tiered_group, HwConfigTieredGroup) \
	x(ASSET_TYPE_HWCONFIGGROUP, hw_config_group, HwConfigGroup) \
	x(ASSET_TYPE_HWCONFIGREGISTRY, hw_config_registry, HwConfigRegistry) \
	x(ASSET_TYPE_IMPORTSETTINGCONFIG, import_setting_config, ImportSettingConfig) \
	x(ASSET_TYPE_KEYBINDS, keybinds, Keybinds) \
	x(ASSET_TYPE_LIGHT_DEF, light_def, GfxLightDef) \
	x(ASSET_TYPE_GOBO, gobo, Gobo) \
	x(ASSET_TYPE_IESPROFILE, ies_profile, GfxLightIesProfile) \
	x(ASSET_TYPE_PBGCURVE, pbg_curve, PbgCurve) \
	x(ASSET_TYPE_PBGPOSTFXBUNDLE, pbg_postfx_bundle, PbgPostFxBundle) \
	x(ASSET_TYPE_LOC_DMG_TABLE, loc_dmg_table, LocDmgTable) \
	x(ASSET_TYPE_MAYHEM, mayhem, MayhemData) \
	x(ASSET_TYPE_NAVMESH, nav_mesh, NavMeshData) \
	x(ASSET_TYPE_PATHDATA, path_data, PathData) \
	x(ASSET_TYPE_AIMARKUP, ai_markup, AIMarkup) \
	x(ASSET_TYPE_XANIM_PROCEDURALBONES, procedural_bones, XAnimProceduralBones) \
	x(ASSET_TYPE_SETTINGCONTEXT, setting_context, SettingContext) \
	x(ASSET_TYPE_TTLOS, ttlos, TTLOS) \
	x(ASSET_TYPE_CHARACTER, character, Character) \
	x(ASSET_TYPE_GAMEPROPS, game_props, GameProps) \
	x(ASSET_TYPE_AITYPE, ai_type, AIType) \
	x(ASSET_TYPE_SIGHTCONFIGTEMPLATE, sight_config_template, SightConfigTemplate) \
	x(ASSET_TYPE_SIGHTCONFIG, sight_config, SightConfig) \
	x(ASSET_TYPE_CALLOUTMARKERPING, callout_marker_ping, CalloutMarkerPing) \
	x(ASSET_TYPE_WEAPONACCURACY, weapon_accuracy, WeaponAccuracy) \
	x(ASSET_TYPE_WEAPONTRIGGER, weapon_trigger, WeaponTrigger) \
	x(ASSET_TYPE_CODCASTERDATA, codcaster_data, CodcasterData) \
	x(ASSET_TYPE_LIGHTSTATE, light_state, LightState) \
	x(ASSET_TYPE_AI_INTERACTION, ai_interaction, AIInteraction) \
	x(ASSET_TYPE_OBJECTIVEDATA, objective_data, ObjectiveData) \
	x(ASSET_TYPE_FONT, font, Font) \
	x(ASSET_TYPE_MOTIONMATCHINGFEATURES, motion_matching_features, MotionMatchingFeatures) \
	x(ASSET_TYPE_MOTIONMATCHINGSET, motion_matching_set, MotionMatchingSet) \
	x(ASSET_TYPE_GAMETYPESTATDATA, game_type_stat_data, GameTypeStatData) \
	x(ASSET_TYPE_FONTICON, font_icon, FontIcon) \
	x(ASSET_TYPE_CALLOUTMARKERPINGWHEEL, callout_marker_ping_wheel, CalloutMarkerPingWheel) \
	x(ASSET_TYPE_ZIVART, ziv_art, ZivArt) \
	x(ASSET_TYPE_ACHIEVEMENT, achievement, Achievement) \
	x(ASSET_TYPE_ACHIEVEMENTLIST, achievement_list, AchievementList) \
	x(ASSET_TYPE_LEAGUEPLAYSEASONS, league_play_seasons, LeaguePlaySeasons) \
	x(ASSET_TYPE_CALLOUTMARKERPINGMETADATA, callout_marker_ping_metadata, CalloutMarkerPingMetadata) \
	x(ASSET_TYPE_GAMEMODE, game_mode_def, GameMode) \
	x(ASSET_TYPE_PROJECT, project, Project) \
	x(ASSET_TYPE_PROJECTTABLE, project_table, ProjectTable) \
	x(ASSET_TYPE_AUDIOVISUALIZER, audio_visualizer, AudioVisualizer) \
	x(ASSET_TYPE_NAMEPLATESETTINGS, name_plate_settings, NamePlateSettings) \
	x(ASSET_TYPE_REACTIVEAUDIOPARAMS, reactive_audio_params, ReactiveAudioParams) \
	x(ASSET_TYPE_IMPACTSFXTABLE, impact_sfx_table, ImpactSfxTable) \
	x(ASSET_TYPE_SNDTABLE, snd_table, SndTable) \
	x(ASSET_TYPE_WORLD_EVENT_DATA, world_event_data, WorldEventData) \
	x(ASSET_TYPE_SNDFILTER, snd_filter, SndFilter) \
	x(ASSET_TYPE_SNDADSR, snd_adsr, SndAdsr) \
	x(ASSET_TYPE_SNDBREATHSTATE, snd_breath_state, SndBreathState) \
	x(ASSET_TYPE_SNDREVERB, snd_reverb, SndReverb) \
	x(ASSET_TYPE_SNDOCCLUSION, snd_occlusion, SndOcclusion) \
	x(ASSET_TYPE_SNDADSRZONE, snd_adsr_zone, SndAdsrZone) \
	x(ASSET_TYPE_SNDAMBIENTELEMENT, snd_ambient_element, SndAmbientElement) \
	x(ASSET_TYPE_SNDAMBIENT, snd_ambient, SndAmbient) \
	x(ASSET_TYPE_SNDOCCLUSIONSETTING, snd_occlusion_setting, SndOcclusionSetting) \
	x(ASSET_TYPE_FOOTSTEPSFXOVERRIDE, footstep_sfx_override, FootstepSfxOverride) \
	x(ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE, weather_environment_sfx_package, WeatherEnvironmentSfxPackage) \
	x(ASSET_TYPE_WEATHERSOUNDTHRESHOLDS, weather_sound_thresholds, WeatherSoundThresholds) \
	x(ASSET_TYPE_VISIONSET, vision_set, VisionSet) \
	x(ASSET_TYPE_WEATHERWIND, weather_wind, WeatherWind) \
	x(ASSET_TYPE_WEATHERSETTINGS, weather_settings, WeatherSettings) \
	x(ASSET_TYPE_WEATHER, weather, WeatherDef) \
	x(ASSET_TYPE_WEATHERSTATE, weather_state, WeatherStateDef) \
	x(ASSET_TYPE_WEATHERMAP, weather_map, WeatherMapDef) \
	x(ASSET_TYPE_SNDACOUSTICS, snd_acoustics, SndAcoustics) \
	x(ASSET_TYPE_WEATHERSURFACETYPEMAPPING, weather_surface_type_mapping, WeatherSurfaceTypeMapping) \
	x(ASSET_TYPE_EQUIPMENTSFX, equipment_sfx, EquipmentSfx) \
	x(ASSET_TYPE_SHOCK, shock, Shock) \
	x(ASSET_TYPE_STORAGEFILE, storage_file, StorageFile) \
	x(ASSET_TYPE_TRACKERFOOTSTEPFX, tracker_footstep_fx, TrackerFootstepFx) \
	x(ASSET_TYPE_PLAYERSPAWNINFLUENCER, player_spawn_influencer, PlayerSpawnInfluencer) \
	x(ASSET_TYPE_MAPINFO, map_info, MapInfo) \
	x(ASSET_TYPE_MAPTABLE, map_table, MapTable) \
	x(ASSET_TYPE_GAMETYPE, game_type, GameType) \
	x(ASSET_TYPE_GAMETYPETABLE, game_type_table, GameTypeTable) \
	x(ASSET_TYPE_SOUNDSPEAKERMAP, sound_speaker_map, SoundSpeakerMap) \
	x(ASSET_TYPE_SNDFUTZ, snd_futz, SndFutz) \
	x(ASSET_TYPE_SOUNDCONE, sound_cone, SoundCone) \
	x(ASSET_TYPE_AISHOOTSTYLESLIST, ai_shoot_styles_list, AIShootStylesList) \
	x(ASSET_TYPE_OPERATORLIST, operator_list, OperatorList) \
	x(ASSET_TYPE_CONVERSATION, conversation, Conversation) \
	x(ASSET_TYPE_DISMEMBERMENT, dismemberment, Dismemberment) \
	x(ASSET_TYPE_OPERATORSKIN, operator_skin, OperatorSkin) \
	x(ASSET_TYPE_AIOBSTACLE, ai_obstacle, AIObstacle) \
	x(ASSET_TYPE_CHARCOLLBOUNDS, char_coll_bounds, CharCollBounds) \
	x(ASSET_TYPE_PBGPOSTFXBUNDLENVT, pbg_post_fx_bundle_nvt, PBGPostFxBundleNvt) \
	x(ASSET_TYPE_WEATHERTILE, weather_tile, WeatherTile) \
	x(ASSET_TYPE_INDOOREXCLUSIONTILE, indoor_exclusion_tile, IndoorExclusionTile) \
	x(ASSET_TYPE_XANIMTREE, xanim_tree, XAnimTree) \
	x(ASSET_TYPE_LOCALIZEASSETENTRYDEV, localize_asset_entry_dev, LocalizeAssetEntryDev) \
	x(ASSET_TYPE_XANIMSET, animset, Animset) \
	x(ASSET_TYPE_XANIMSETPARAMETERS, xanim_set_parameters, XAnimSetParameters) \
	x(ASSET_TYPE_WEAPONTUNABLES, weapon_tunables, WeaponTunables) \
	x(ASSET_TYPE_REACTIVEAUDIOPACKAGE, reactive_audio_package, ReactiveAudioPackage) \
	x(ASSET_TYPE_AMBIENTSFXPACKAGE, ambient_sfx_package, AmbientSfxPackage) \
	x(ASSET_TYPE_OBJECTSTOREPROJECT, object_store_project, ObjectStoreProject) \
	x(ASSET_TYPE_OBJECTSTOREGAMEMODE, object_store_game_mode, ObjectStoreGameMode) \
	x(ASSET_TYPE_PROCEDURALBONELODSETTINGS, procedural_bone_lod_settings, ProceduralBoneLodSettings) \
	x(ASSET_TYPE_SNDMASTERPRESET, snd_master_preset, SndMasterPreset) \
	x(ASSET_TYPE_MATERIALFLIPBOOKPARAMS, material_flipbook_params, MaterialFlipbookParams) \
	x(ASSET_TYPE_MATERIALUVDISTORTIONPARAMS, material_uv_distortion_params, MaterialUVDistortionParams) \
	x(ASSET_TYPE_REACTIVEVFXPACKAGE, reactive_vfx_package, ReactiveVfxPackage) \
	x(ASSET_TYPE_ATTACHMENTBLUEPRINT, attachment_blueprint, AttachmentBlueprint) \
	x(ASSET_TYPE_WEAPONBLUEPRINT, weapon_blueprint, WeaponBlueprint) \
	x(ASSET_TYPE_REACTIVEOPERATOR, reactive_operator, ReactiveOperator) \
	x(ASSET_TYPE_PLAYERSPAWNSETTINGS, player_spawn_settings, PlayerSpawnSettings) \
	x(ASSET_TYPE_WATERBUOYANCY, water_buoyancy, WaterBuoyancy) \
	x(ASSET_TYPE_GENERICBLUEPRINT, generic_blueprint, GenericBlueprint) \
	x(ASSET_TYPE_VOLUMETRICHEIGHTMAP, volumetric_heightmap, VolumetricHeightmap) \
	x(ASSET_TYPE_VOLUMETRICCLOUD, volumetric_cloud, VolumetricCloud) \
	x(ASSET_TYPE_AIMARKUP_GENERATED, aimarkup_generated, AIMarkupGenerated) \
	x(ASSET_TYPE_MATERIALSFXTABLE, material_sfx_table, MaterialSfxTable) \
	x(ASSET_TYPE_FOLIAGESFXTABLE, foliage_sfx_table, FoliageSfxTable) \
	x(ASSET_TYPE_FOOTSTEPSFXTABLE, footstep_sfx_table, FootstepSfxTable) \
	x(ASSET_TYPE_HANDPLANTSFXTABLE, hand_plant_sfx_table, HandPlantSfxTable) \
	x(ASSET_TYPE_AIIMPACTVFXTABLE, ai_impact_vfx_table, AIImpactVfxTable) \
	x(ASSET_TYPE_XANIMNODE, xanim_node, XAnimNode) \
	x(ASSET_TYPE_VTMDATA, vtm_data, VtmData) \
	x(ASSET_TYPE_PHYSICSBONEGRAPH, physics_bone_graph, PhysicsBoneGraph) \
	x(ASSET_TYPE_GSCOBJ, gsc_obj, GscObj) \
	x(ASSET_TYPE_STRINGTABLE, string_table, StringTable) \
	x(ASSET_TYPE_SUIT, suit_def, SuitDef) \
	x(ASSET_TYPE_SUITANIMPACKAGE, suit_anim_package, SuitAnimPackage) \
	x(ASSET_TYPE_TACGRAPH, tactical_graph, TacticalGraphData) \
	x(ASSET_TYPE_VEHICLE, vehicle, VehicleDef) \
	x(ASSET_TYPE_VEHICLETRICK, vehicle_trick, VehicleTrick) \
	x(ASSET_TYPE_SKELETONCONSTRAINTS, skeleton_constraints, SkeletonConstraints) \
	x(ASSET_TYPE_TRIGGEREFFECT, trigger_effect, TriggerEffect) \
	x(ASSET_TYPE_XCAM, xcam, XCam) \
	x(ASSET_TYPE_EXECUTION, execution_def, ExecutionDef) \
	x(ASSET_TYPE_ST_TERRAIN, st_terrain, StTerrain) \
	x(ASSET_TYPE_COMWORLD, com_world, ComWorld) \
	x(ASSET_TYPE_VHMDATA, vhm_data, VHMData) \
	x(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, gfx_world_transient_zone, GfxWorldTransientZone) \
	x(ASSET_TYPE_SCRIPTABLE, scriptable_def, ScriptableDef) \
	x(ASSET_TYPE_XCOMPOSITEMODEL, composite_model, XCompositeModelDef) \
	x(ASSET_TYPE_CLIPMAP, clip_map, clipMap_t) \
	x(ASSET_TYPE_GFXWORLD, gfx_world, GfxWorld) \
	x(ASSET_TYPE_GROUNDDEFORMATIONVIS, ground_deformation_vis, GroundDeformationVis) \
	x(ASSET_TYPE_MAP_ENTS, map_ents, MapEnts) \
	x(ASSET_TYPE_MAP_ENTS_TRZONE, map_ents_tr_zone, MapEntsTrZone) \
	x(ASSET_TYPE_MAP_FX_OBJECTS, map_fx_objects, MapFxObjects) \
	x(ASSET_TYPE_MAP_GAME_OBJECTS, map_game_objects, MapGameObjects) \
	x(ASSET_TYPE_RUMBLE, rumble, RumbleInfo) \
	x(ASSET_TYPE_RUMBLE_GRAPH, rumble_graph, RumbleGraph) \
	x(ASSET_TYPE_CAMERA, camera_def, CameraDef) \
	x(ASSET_TYPE_IMPACTFXTABLE, impact_fx_table, ImpactFxTable) \
	x(ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE, impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable) \
	x(ASSET_TYPE_SCRIPT_BUNDLE, script_bundle, ScriptBundle) \
	x(ASSET_TYPE_XANIMPARTS, xanim_parts, XAnimParts) \
	x(ASSET_TYPE_SOUND_BANK, sound_bank, SndBank) \
	x(ASSET_TYPE_SOUND_BANK_TRANSIENT, sound_bank_transient, SndBankTransient) \
	x(ASSET_TYPE_SNDMODIFIER, snd_modifier, SndModifier) \
	x(ASSET_TYPE_SNDCURVE, snd_curve, SndCurveAsset) \
	x(ASSET_TYPE_SOUNDGLOBALENTCHANNEL, sound_global_ent_channel, SoundGlobalEntChannel) \
	x(ASSET_TYPE_SOUNDGLOBALVOLMOD, sound_global_vol_mod, SoundGlobalVolMod) \
	x(ASSET_TYPE_SOUNDGLOBALWHIZBY, sound_global_whizby, SoundGlobalWhizby) \
	x(ASSET_TYPE_SOUNDGLOBALBULLETCRACK, sound_global_bullet_crack, SoundGlobalBulletCrack) \
	x(ASSET_TYPE_SOUNDGLOBALSURFACEINFO, sound_global_surface_info, SoundGlobalSurfaceInfo) \
	x(ASSET_TYPE_SOUNDGLOBALNAMETABLE, sound_global_name_table, SoundGlobalNameTable) \
	x(ASSET_TYPE_SOUNDGLOBALCONTEXT, sound_global_context, SoundGlobalContext) \
	x(ASSET_TYPE_SOUNDGLOBALOCCLUSION, sound_global_occlusion, SoundGlobalOcclusion) \
	x(ASSET_TYPE_SOUNDGLOBALCURVE, sound_global_curve, SoundGlobalCurve) \
	x(ASSET_TYPE_SOUNDGLOBALDOPPLER, sound_global_doppler, SoundGlobalDoppler) \
	x(ASSET_TYPE_REVERBPRESET, reverb_preset, SndReverbPreset) \
	x(ASSET_TYPE_SOUNDEVENT, sound_event, SoundEvent) \
	x(ASSET_TYPE_SOUNDSUBMIX, sound_submix, SoundSubmix) \
	x(ASSET_TYPE_SOUND_BANK_LIST, sound_bank_list, SoundBankListDef) \
	x(ASSET_TYPE_WEAPON, weapon, WeaponCompleteDef) \
	x(ASSET_TYPE_STREAMING_INFO, streaming_info, StreamingInfo) \
	x(ASSET_TYPE_LUA_FILE, lua_file, LuaFile) \
	x(ASSET_TYPE_TTF, ttf_def, TTFDef)

#define SAT_READ_ONLY_ASSETS(x)

namespace zonetool::sat
{
	XHash xhash(std::string_view text);
	XHash xhash_from_name(std::string_view name);
	XHash xhash_named(std::string_view name);
	std::string xhash_name(XHash hash);

	inline std::string asset_name_string(const XHash hash)
	{
		return hash.value ? xhash_name(hash) : std::string{};
	}

	inline XHash xhash_reference(const std::string_view name)
	{
		return {xhash_from_name(name).value | 0x8000000000000000ull};
	}

	inline void parse_asset_name(XHash& hash, const std::string& name)
	{
		hash = xhash_from_name(name);
	}

	inline XHash parsed_asset_hash(const XHash dumped, const std::string& name)
	{
		const auto hash = xhash_from_name(name);
		return (dumped.value & 0x7FFFFFFFFFFFFFFFull) == hash.value ? dumped : hash;
	}
}

#include <assets/shared.hpp>
#include "assets/asset_util.hpp"

#include "assets/accessory.hpp"
#include "assets/animpackage.hpp"
#include "assets/animset.hpp"
#include "assets/behaviortree.hpp"
#include "assets/blendspace2d.hpp"
#include "assets/bulletpenetration.hpp"
#include "assets/camera.hpp"
#include "assets/camo.hpp"
#include "assets/cinematicmotion.hpp"
#include "assets/clientcharacter.hpp"
#include "assets/movie.hpp"
#include "assets/scenario.hpp"
#include "assets/clipmap.hpp"
#include "assets/clothasset.hpp"
#include "assets/collisiontile.hpp"
#include "assets/comworld.hpp"
#include "assets/coverselector.hpp"
#include "assets/ddl.hpp"
#include "assets/decalvolumemask.hpp"
#include "assets/decalvolumematerial.hpp"
#include "assets/detailcollision.hpp"
#include "assets/dlogschema.hpp"
#include "assets/dynamicbones.hpp"
#include "assets/dynentitylist.hpp"
#include "assets/edgelist.hpp"
#include "assets/enemyselector.hpp"
#include "assets/fogspline.hpp"
#include "assets/fxworld.hpp"
#include "assets/gesture.hpp"
#include "assets/gfximage.hpp"
#include "assets/gfxworld.hpp"
#include "assets/gfxworldtransientzone.hpp"
#include "assets/glassworld.hpp"
#include "assets/gradingclut.hpp"
#include "assets/hudoutline.hpp"
#include "assets/impactfx.hpp"
#include "assets/keyvaluepairs.hpp"
#include "assets/laser.hpp"
#include "assets/lightdef.hpp"
#include "assets/localize.hpp"
#include "assets/locdmgtable.hpp"
#include "assets/luafile.hpp"
#include "assets/mapents.hpp"
#include "assets/material.hpp"
#include "assets/mayhem.hpp"
#include "assets/carryobject.hpp"
#include "assets/navmesh.hpp"
#include "assets/netconststrings.hpp"
#include "assets/particlesimanimation.hpp"
#include "assets/pathdata.hpp"
#include "assets/physics.hpp"
#include "assets/proceduralbones.hpp"
#include "assets/rawfile.hpp"
#include "assets/keybinds.hpp"
#include "assets/hwconfig.hpp"
#include "assets/settingcontext.hpp"
#include "assets/ttlos.hpp"
#include "assets/character.hpp"
#include "assets/gameprops.hpp"
#include "assets/sightconfigtemplate.hpp"
#include "assets/sightconfig.hpp"
#include "assets/calloutmarkerping.hpp"
#include "assets/gamedata.hpp"
#include "assets/volumetricheightmap.hpp"
#include "assets/aimarkupgenerated.hpp"
#include "assets/materialsfxtable.hpp"
#include "assets/vtmdata.hpp"
#include "assets/physicsbonegraph.hpp"
#include "assets/gscobj.hpp"
#include "assets/shader.hpp"
#include "assets/sound_misc.hpp"
#include "assets/sndasset.hpp"
#include "assets/reticle.hpp"
#include "assets/rumble.hpp"
#include "assets/scriptable.hpp"
#include "assets/sound.hpp"
#include "assets/streaminginfo.hpp"
#include "assets/stringtable.hpp"
#include "assets/stterrain.hpp"
#include "assets/suit.hpp"
#include "assets/suitanimpackage.hpp"
#include "assets/tacgraph.hpp"
#include "assets/tracer.hpp"
#include "assets/ttfdef.hpp"
#include "assets/vehicle.hpp"
#include "assets/vfx.hpp"
#include "assets/weapon.hpp"
#include "assets/xanim.hpp"
#include "assets/xcam.hpp"
#include "assets/xmodel.hpp"
#include "assets/xsurface.hpp"
#include "assets/virtualcutoutmap.hpp"
#include "assets/spatialcinematics.hpp"
#include "assets/streamtreeasset.hpp"
#include "assets/socullingocclusion.hpp"
#include "assets/xmodelalias.hpp"
#include "assets/mldeformer.hpp"
#include "assets/mldeformerbinding.hpp"
#include "assets/ikparameters.hpp"
#include "assets/xanimpayload.hpp"

namespace zonetool::sat
{
	const char* type_to_string(XAssetType type);
	std::int32_t type_to_int(const std::string& type);
	bool is_valid_asset_type(const std::string& type);
}

#include "zone/zone.hpp"

namespace zonetool::sat
{
	extern std::unordered_set<std::pair<std::uint32_t, std::string>, pair_hash<std::uint32_t, std::string>> ignore_assets;
	extern std::unordered_set<std::pair<std::uint32_t, std::string>, pair_hash<std::uint32_t, std::string>> listed_assets;
	extern std::unordered_map<std::string, std::string> renamed_assets;

	std::string renamed_asset_name(const std::string& name);
	std::string renamed_text_name(const std::string& text);
}
