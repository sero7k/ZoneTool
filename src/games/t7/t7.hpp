#pragma once

#include <zonetool.hpp>

#include "structs.hpp"

#define T7_READ_ONLY_ASSETS(x) \
	x(ASSET_TYPE_RAWFILE, rawfile, RawFile) \
	x(ASSET_TYPE_SCRIPTPARSETREE, script_parse_tree, ScriptParseTree) \
	x(ASSET_TYPE_KEYVALUEPAIRS, key_value_pairs, KeyValuePairs) \
	x(ASSET_TYPE_BG_CACHE, bg_cache, BGCache) \
	x(ASSET_TYPE_SOUND, sound_bank, SndBank) \
	x(ASSET_TYPE_LOCALIZE_ENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_IMAGE, gfx_image, GfxImage) \
	x(ASSET_TYPE_TECHNIQUE_SET, techset, MaterialTechniqueSet) \
	x(ASSET_TYPE_MATERIAL, material, Material) \
	x(ASSET_TYPE_TEXTURE_COMBO, texture_combo, TextureCombo) \
	x(ASSET_TYPE_PHYSPRESET, phys_preset, PhysPreset) \
	x(ASSET_TYPE_PHYSCONSTRAINTS, phys_constraints, PhysConstraints) \
	x(ASSET_TYPE_XMODELMESH, xmodel_mesh, XModelMesh) \
	x(ASSET_TYPE_XMODEL, xmodel, XModel) \
	x(ASSET_TYPE_MAP_ENTS, map_ents, MapEnts) \
	x(ASSET_TYPE_TTF, ttf, TTFDef) \
	x(ASSET_TYPE_XANIMPARTS, xanim_parts, XAnimParts) \
	x(ASSET_TYPE_LIGHT_DESCRIPTION, light_description, LightDescription) \
	x(ASSET_TYPE_LIGHT_DEF, light_def, GfxLightDef) \
	x(ASSET_TYPE_NEW_LENSFLARE_DEF, new_lensflare_def, NewLensflareDef) \
	x(ASSET_TYPE_FX, fx, FxEffectDef) \
	x(ASSET_TYPE_XCAM, xcam, XCam) \
	x(ASSET_TYPE_STRINGTABLE, stringtable, StringTable) \
	x(ASSET_TYPE_BITFIELD, bitfield, BitField) \
	x(ASSET_TYPE_SHELLSHOCK, shellshock, ShellshockParams) \
	x(ASSET_TYPE_VEHICLESOUNDDEF, vehicle_sound_def, VehicleSoundDef) \
	x(ASSET_TYPE_VEHICLEFXDEF, vehicle_fx_def, VehicleFxDef) \
	x(ASSET_TYPE_RUMBLE, rumble, RumbleInfo) \
	x(ASSET_TYPE_STRUCTURED_TABLE, structured_table, StructuredTable) \
	x(ASSET_TYPE_SNDDRIVER_GLOBALS, snd_driver_globals, SndDriverGlobals) \
	x(ASSET_TYPE_COMPUTE_SHADER_SET, compute_shader_set, MaterialComputeShaderSet) \
	x(ASSET_TYPE_FONTICON, font_icon, FontIcon) \
	x(ASSET_TYPE_CGMEDIA, cg_media, CgMediaTable) \
	x(ASSET_TYPE_DDL, ddl, DDLRoot) \
	x(ASSET_TYPE_LEADERBOARD, leaderboard, LeaderboardDef) \
	x(ASSET_TYPE_MAPTABLE_LOADING_IMAGES, map_table_loading_images, MapTableLoadingImages) \
	x(ASSET_TYPE_BULLETPENETRATION, bullet_penetration, BulletPenetrationTable) \
	x(ASSET_TYPE_STREAMER_HINT, streamer_hint, StreamerHint) \
	x(ASSET_TYPE_SOUND_PATCH, sound_patch, SoundPatch) \
	x(ASSET_TYPE_LOCDMGTABLE, loc_dmg_table, LocDmgTable) \
	x(ASSET_TYPE_CUSTOMIZATION_TABLE_FE_IMAGES, customization_table_fe_images, CustomizationTableFeImages) \
	x(ASSET_TYPE_BEAM, beam, BeamDef) \
	x(ASSET_TYPE_MAPTABLE, map_table, MapTable) \
	x(ASSET_TYPE_CUSTOMIZATION_TABLE, customization_table, CustomizationTable) \
	x(ASSET_TYPE_PLAYERFX, player_fx, PlayerFx) \
	x(ASSET_TYPE_FLAMETABLE, flame_table, FlameTable) \
	x(ASSET_TYPE_CUSTOMIZATION_TABLE_COLOR, customization_table_color, CustomizationTableColor) \
	x(ASSET_TYPE_PLAYERSOUNDS, player_sounds, PlayerSounds) \
	x(ASSET_TYPE_LASER, laser, LaserDef) \
	x(ASSET_TYPE_WEAPON_CAMO, weapon_camo, WeaponCamo) \
	x(ASSET_TYPE_MEDAL, medal, Medal) \
	x(ASSET_TYPE_MEDALTABLE, medal_table, MedalTable) \
	x(ASSET_TYPE_OBJECTIVE, objective, Objective) \
	x(ASSET_TYPE_OBJECTIVE_LIST, objective_list, ObjectiveList) \
	x(ASSET_TYPE_IMPACT_FX, impact_fx, ImpactFx) \
	x(ASSET_TYPE_TRACER, tracer, TracerDef) \
	x(ASSET_TYPE_VEHICLEDEF, vehicledef, VehicleDef) \
	x(ASSET_TYPE_ENTITYFXIMPACTS, entity_fx_impacts, EntityFxImpacts) \
	x(ASSET_TYPE_SCRIPTBUNDLELIST, scriptbundle_list, ScriptBundleList) \
	x(ASSET_TYPE_SURFACEFX_TABLE, surfacefx_table, SurfaceFxTable) \
	x(ASSET_TYPE_SURFACESOUNDDEF, surfacesounddef, SurfaceSoundDef) \
	x(ASSET_TYPE_FOOTSTEP_TABLE, footstep_table, FootstepTableDef) \
	x(ASSET_TYPE_ENTITYSOUNDIMPACTS, entitysoundimpacts, EntitySoundImpacts) \
	x(ASSET_TYPE_IMPACT_SOUND, impact_sound, SoundsImpactTable) \
	x(ASSET_TYPE_ZBARRIER, zbarrier, ZBarrierDef) \
	x(ASSET_TYPE_SCRIPTBUNDLE, scriptbundle, ScriptBundle) \
	x(ASSET_TYPE_GLASSES, glasses, Glasses) \
	x(ASSET_TYPE_XMODELALIAS, xmodel_alias, XModelAlias) \
	x(ASSET_TYPE_DESTRUCTIBLEDEF, destructibledef, DestructibleDef) \
	x(ASSET_TYPE_CHARACTER, character, Character) \
	x(ASSET_TYPE_AIMTABLE, aimtable, AimTable) \
	x(ASSET_TYPE_ANIMSELECTORTABLESET, anim_selector_table_set, AnimSelectorTableSet) \
	x(ASSET_TYPE_ANIMMAPPINGTABLE, anim_mapping_table, AnimMappingTable) \
	x(ASSET_TYPE_ANIMSTATEMACHINE, anim_state_machine, AnimStateMachine) \
	x(ASSET_TYPE_BEHAVIORSTATEMACHINE, behavior_state_machine, BehaviorStateMachine) \
	x(ASSET_TYPE_BEHAVIORTREE, behavior_tree, BehaviorTree) \
	x(ASSET_TYPE_AITYPE, aitype, AIType) \
	x(ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT, attachment_cosmetic_variant, AttachmentCosmeticVariant) \
	x(ASSET_TYPE_NAVMESH, navmesh, NavMeshData) \
	x(ASSET_TYPE_NAVVOLUME, navvolume, NavVolume) \
	x(ASSET_TYPE_SHAREDWEAPONSOUNDS, shared_weapon_sounds, SharedWeaponSounds) \
	x(ASSET_TYPE_COMWORLD, comworld, ComWorld) \
	x(ASSET_TYPE_GAMEWORLD, gameworld, GameWorld) \
	x(ASSET_TYPE_SANIM, sanim, SAnim) \
	x(ASSET_TYPE_GFXWORLD, gfxworld, GfxWorld) \
	x(ASSET_TYPE_CLIPMAP, clipmap, clipMap_t) \
	x(ASSET_TYPE_TAGFX, tagfx, TagFxSet) \
	x(ASSET_TYPE_ATTACHMENT, attachment, WeaponAttachment) \
	x(ASSET_TYPE_ATTACHMENT_UNIQUE, attachment_unique, WeaponAttachmentUnique) \
	x(ASSET_TYPE_WEAPON, weapon, WeaponVariantDef)

#include "zone/writer.hpp"

#include "assets/rawfile.hpp"
#include "assets/keyvaluepairs.hpp"
#include "assets/sound.hpp"
#include "assets/localize.hpp"
#include "assets/image.hpp"
#include "assets/material.hpp"
#include "assets/xmodel.hpp"
#include "assets/mapents.hpp"
#include "assets/xanim.hpp"
#include "assets/fx.hpp"
#include "assets/misc.hpp"
#include "assets/ai.hpp"
#include "assets/world.hpp"

namespace zonetool::t7
{
	const char* type_to_string(XAssetType type);
	std::int32_t type_to_int(const std::string& type);
}
