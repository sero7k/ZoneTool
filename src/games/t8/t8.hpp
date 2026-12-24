#pragma once

#include <zonetool.hpp>

#include "structs.hpp"

#define T8_READ_ONLY_ASSETS(x) \
	x(ASSET_TYPE_PHYSPRESET, physpreset, PhysPreset) \
	x(ASSET_TYPE_PHYSCONSTRAINTS, physconstraints, PhysConstraints) \
	x(ASSET_TYPE_DESTRUCTIBLEDEF, destructible_def, DestructibleDef) \
	x(ASSET_TYPE_XMODEL, xmodel, XModel) \
	x(ASSET_TYPE_XMODELMESH, xmodel_mesh, XModelMesh) \
	x(ASSET_TYPE_MATERIAL, material, Material) \
	x(ASSET_TYPE_TECHSET, techset, MaterialTechniqueSet) \
	x(ASSET_TYPE_IMAGE, image, GfxImage) \
	x(ASSET_TYPE_SOUND, sound_bank, SndBank) \
	x(ASSET_TYPE_COL_MAP, clip_map, clipMap_t) \
	x(ASSET_TYPE_COM_MAP, com_world, ComWorld) \
	x(ASSET_TYPE_GFX_MAP, gfx_world, GfxWorld) \
	x(ASSET_TYPE_LOCALIZEENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_IMPACTSFXTABLE, fx_impact_table, FxImpactTable) \
	x(ASSET_TYPE_IMPACTSOUNDSTABLE, impact_sounds_table, ImpactSoundsTable) \
	x(ASSET_TYPE_RAWFILE, rawfile, RawFile) \
	x(ASSET_TYPE_STRINGTABLE, string_table, StringTable) \
	x(ASSET_TYPE_STRUCTUREDTABLE, structured_table, StructuredTable) \
	x(ASSET_TYPE_GLASSES, glasses, Glasses) \
	x(ASSET_TYPE_SCRIPTPARSETREE, script_parse_tree, ScriptParseTree) \
	x(ASSET_TYPE_KEYVALUEPAIRS, key_value_pairs, KeyValuePairs) \
	x(ASSET_TYPE_SURFACEFXTABLE, surface_fx_table, SurfaceFxTable) \
	x(ASSET_TYPE_SURFACESOUNDDEF, surface_sound_def, SurfaceSoundDef) \
	x(ASSET_TYPE_ENTITYFXIMPACTS, entity_fx_impacts, EntityFxImpacts) \
	x(ASSET_TYPE_ENTITYSOUNDIMPACTS, entity_sound_impacts, EntitySoundImpacts) \
	x(ASSET_TYPE_SCRIPTBUNDLE, script_bundle, ScriptBundle) \
	x(ASSET_TYPE_XANIM, xanim, XAnim) \
	x(ASSET_TYPE_SANIM, sanim, SAnim) \
	x(ASSET_TYPE_BGCACHE, bg_cache, BGCache) \
	x(ASSET_TYPE_NAVVOLUME, nav_volume, NavVolume) \
	x(ASSET_TYPE_STREAMERHINT, streamer_hint, StreamerHint) \
	x(ASSET_TYPE_STATICLEVELFXLIST, static_level_fx_list, StaticLevelFxList) \
	x(ASSET_TYPE_TRIGGERLIST, trigger_list, TriggerList) \
	x(ASSET_TYPE_ENTITYLIST, entity_list, EntityList) \
	x(ASSET_TYPE_CPU_OCCLUSION_DATA, cpu_occlusion_data, CpuOcclusionData) \
	x(ASSET_TYPE_RAWSTRING, raw_string, RawString) \
	x(ASSET_TYPE_STREAMERWORLD, streamer_world, StreamerWorld) \
	x(ASSET_TYPE_STREAMKEY, stream_key, StreamKey) \
	x(ASSET_TYPE_TTF, ttf, TTFDef) \
	x(ASSET_TYPE_SCRIPTPARSETREEFORCED, script_parse_tree_forced, ScriptParseTreeForced) \
	x(ASSET_TYPE_COMPUTESHADERSET, compute_shader_set, ComputeShaderSet) \
	x(ASSET_TYPE_LUAFILE, rawfile, RawFile) \
	x(ASSET_TYPE_TEXTURECOMBO, texture_combo, TextureCombo) \
	x(ASSET_TYPE_GAME_MAP, game_map, GameMap) \
	x(ASSET_TYPE_FX, fx, FxEffectDef) \
	x(ASSET_TYPE_KLF, klf, Klf) \
	x(ASSET_TYPE_LIGHTDESCRIPTION, light_description, LightDescription) \
	x(ASSET_TYPE_RAGDOLL, ragdoll, Ragdoll) \
	x(ASSET_TYPE_GROUPLODMODEL, group_lod_model, GroupLodModel)

namespace zonetool::t8
{
	const char* type_to_string(XAssetType type);

	XHash xhash(std::string_view text);
	XHash xhash_from_name(std::string_view name);
	std::string xhash_name(XHash hash);
}

#include "assets/clipmap.hpp"
#include "assets/fx.hpp"
#include "assets/gamemap.hpp"
#include "assets/gfxworld.hpp"
#include "assets/image.hpp"
#include "assets/impacts.hpp"
#include "assets/material.hpp"
#include "assets/physics.hpp"
#include "assets/rawfile.hpp"
#include "assets/shaderset.hpp"
#include "assets/sound.hpp"
#include "assets/streamkey.hpp"
#include "assets/tables.hpp"
#include "assets/techset.hpp"
#include "assets/text.hpp"
#include "assets/triggerlist.hpp"
#include "assets/world.hpp"
#include "assets/xanim.hpp"
#include "assets/xmodel.hpp"
