#pragma once

#include "aimarkup.hpp"
#include "clipmap.hpp"
#include "clothasset.hpp"
#include "collisiontile.hpp"
#include "comworld.hpp"
#include "curve.hpp"
#include "decalvolumematerial.hpp"
#include "dynamicbones.hpp"
#include "fxworld.hpp"
#include "gfximage.hpp"
#include "gfxumbratome.hpp"
#include "gfxworld.hpp"
#include "gfxworldtransientzone.hpp"
#include "glassworld.hpp"
#include "lightstate.hpp"
#include "map_objects.hpp"
#include "mapents.hpp"
#include "mapvoxelizedstateformat.hpp"
#include "material.hpp"
#include "misc.hpp"
#include "navmesh.hpp"
#include "netconststrings.hpp"
#include "pathdata.hpp"
#include "pbgpostfxbundle.hpp"
#include "physics.hpp"
#include "proceduralbones.hpp"
#include "scriptable.hpp"
#include "shared_assets.hpp"
#include "sound.hpp"
#include "sound_misc.hpp"
#include "st_terrain.hpp"
#include "streaminginfo.hpp"
#include "techset_catalog.hpp"
#include "terrain.hpp"
#include "vectorfield.hpp"
#include "vfx.hpp"
#include "weather.hpp"
#include "world_event_data.hpp"
#include "xanim.hpp"
#include "xanimnode.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"

#define T10_SAT_CONVERTED_ASSETS(x) \
	x(ASSET_TYPE_AIMARKUP, aimarkup, AIMarkup) \
	x(ASSET_TYPE_CLIPMAP, clipmap, clipMap_t) \
	x(ASSET_TYPE_CLOTH_ASSET, clothasset, ClothAsset) \
	x(ASSET_TYPE_COLLISION_TILE, collisiontile, CollisionTile) \
	x(ASSET_TYPE_COMWORLD, comworld, ComWorld) \
	x(ASSET_TYPE_CURVE, curve, Curve) \
	x(ASSET_TYPE_DECAL_VOLUME_MASK, misc, GfxDecalVolumeMask) \
	x(ASSET_TYPE_DECAL_VOLUME_MATERIAL, decalvolumematerial, GfxDecalVolumeMaterial) \
	x(ASSET_TYPE_FXWORLD, fxworld, FxWorld) \
	x(ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, fxworld, FxWorldTransientZone) \
	x(ASSET_TYPE_GFXUMBRATOME, gfxumbratome, GfxUmbraTome) \
	x(ASSET_TYPE_GFXWORLD, gfxworld, GfxWorld) \
	x(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, gfxworldtransientzone, GfxWorldTransientZone) \
	x(ASSET_TYPE_GLASSWORLD, glassworld, GlassWorld) \
	x(ASSET_TYPE_HWCONFIG, misc, HwConfig) \
	x(ASSET_TYPE_IMAGE, gfximage, GfxImage) \
	x(ASSET_TYPE_KEY_VALUE_PAIRS, misc, KeyValuePairs) \
	x(ASSET_TYPE_LIGHTSTATE, lightstate, LightState) \
	x(ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, mapvoxelizedstateformat, MapVoxelizedStateFormat) \
	x(ASSET_TYPE_MAP_ENTS, mapents, MapEnts) \
	x(ASSET_TYPE_MAP_ENTS_TRZONE, mapents, MapEntsTrZone) \
	x(ASSET_TYPE_MAP_FX_OBJECTS, map_objects, MapFxObjects) \
	x(ASSET_TYPE_MAP_GAME_OBJECTS, map_objects, MapGameObjects) \
	x(ASSET_TYPE_MATERIAL, material, Material) \
	x(ASSET_TYPE_MATERIALSFXTABLE, misc, MaterialSfxTable) \
	x(ASSET_TYPE_MOVIE, misc, Movie) \
	x(ASSET_TYPE_NAVMESH, navmesh, NavMeshData) \
	x(ASSET_TYPE_NET_CONST_STRINGS, netconststrings, NetConstStrings) \
	x(ASSET_TYPE_PATHDATA, pathdata, PathData) \
	x(ASSET_TYPE_PBGPOSTFXBUNDLE, pbgpostfxbundle, PbgPostFxBundle) \
	x(ASSET_TYPE_PHYSICSASSET, physics, PhysicsAsset) \
	x(ASSET_TYPE_PHYSICS_FX_SHAPE, physics, PhysicsFXShape) \
	x(ASSET_TYPE_RAWFILE, misc, RawFile) \
	x(ASSET_TYPE_REVERBPRESET, sound_misc, SndReverbPreset) \
	x(ASSET_TYPE_SCRIPTABLE, scriptable, ScriptableDef) \
	x(ASSET_TYPE_SCRIPTBRUSHMODEL, map_objects, ScriptBrushModelDef) \
	x(ASSET_TYPE_SCRIPT_BUNDLE, misc, ScriptBundle) \
	x(ASSET_TYPE_SNDACOUSTICS, sound_misc, SndAcoustics) \
	x(ASSET_TYPE_SNDAMBIENT, sound_misc, SndAmbient) \
	x(ASSET_TYPE_SNDAMBIENTELEMENT, sound_misc, SndAmbientElement) \
	x(ASSET_TYPE_SNDASSET, sound, SndAsset) \
	x(ASSET_TYPE_SNDBREATHSTATE, sound_misc, SndBreathState) \
	x(ASSET_TYPE_SNDREVERB, sound_misc, SndReverb) \
	x(ASSET_TYPE_SNDTABLE, sound_misc, SndTable) \
	x(ASSET_TYPE_SOUND_BANK, sound, SndBank) \
	x(ASSET_TYPE_SOUND_BANK_TRANSIENT, sound, SndBankTransient) \
	x(ASSET_TYPE_STREAMING_INFO, streaminginfo, StreamingInfo) \
	x(ASSET_TYPE_ST_TERRAIN, st_terrain, StTerrain) \
	x(ASSET_TYPE_VECTORFIELD, vectorfield, VectorField) \
	x(ASSET_TYPE_VFX, vfx, ParticleSystemDef) \
	x(ASSET_TYPE_VHMDATA, terrain, VHMData) \
	x(ASSET_TYPE_VTMDATA, terrain, VtmData) \
	x(ASSET_TYPE_WEATHER, weather, WeatherDef) \
	x(ASSET_TYPE_WEATHERMAP, weather, WeatherMapDef) \
	x(ASSET_TYPE_WEATHERSTATE, weather, WeatherStateDef) \
	x(ASSET_TYPE_WORLD_EVENT_DATA, world_event_data, WorldEventData) \
	x(ASSET_TYPE_XANIMNODE, xanimnode, XAnimNode) \
	x(ASSET_TYPE_XANIMPARTS, xanim, XAnimParts) \
	x(ASSET_TYPE_XANIM_DYNAMICBONES, dynamicbones, XAnimDynamicBones) \
	x(ASSET_TYPE_XANIM_PROCEDURALBONES, proceduralbones, XAnimProceduralBones) \
	x(ASSET_TYPE_XMODEL, xmodel, XModel) \
	x(ASSET_TYPE_XMODEL_DETAIL_COLLISION, physics, XModelDetailCollision) \
	x(ASSET_TYPE_XMODEL_SURFS, xsurface, XModelSurfs) \

