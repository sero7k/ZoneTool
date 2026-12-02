#pragma once

#define IW9_JUP_SAME_LAYOUT_ASSETS(x) \
	x(ASSET_TYPE_RAWFILE, rawfile, RawFile) \
	x(ASSET_TYPE_STRINGTABLE, string_table, StringTable) \
	x(ASSET_TYPE_LOCALIZE_ENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_NET_CONST_STRINGS, net_const_strings, NetConstStrings) \
	x(ASSET_TYPE_SETTINGCONTEXT, setting_context, SettingContext) \
	x(ASSET_TYPE_HWCONFIGURATORINFO, hw_configurator_info, HwConfiguratorInfo) \
	x(ASSET_TYPE_CURVE, curve, Curve) \
	x(ASSET_TYPE_XANIMCURVE, anim_curve, XAnimCurve) \
	x(ASSET_TYPE_MOVIE, movie, Movie) \
	x(ASSET_TYPE_RUMBLE, rumble, RumbleInfo) \
	x(ASSET_TYPE_RUMBLE_GRAPH, rumble_graph, RumbleGraph) \
	x(ASSET_TYPE_EDGE_LIST, map_edge_list, MapEdgeList) \
	x(ASSET_TYPE_GLASSWORLD, glass_world, GlassWorld) \
	x(ASSET_TYPE_GRADING_CLUT, grading_clut, GfxGradingClut) \
	x(ASSET_TYPE_FOG_SPLINE, fog_spline, GfxFogSpline) \
	x(ASSET_TYPE_GFXUMBRATOME, gfx_umbra_tome, GfxUmbraTome) \
	x(ASSET_TYPE_WATERSYSTEM, water_system, WaterSystem) \
	x(ASSET_TYPE_VECTORFIELD, vector_field, VectorField) \
	x(ASSET_TYPE_FOOTSTEP_VFX, footstep_vfx, FootstepVFX) \
	x(ASSET_TYPE_SURFACE_FX, surface_fx, SurfaceFxTable) \
	x(ASSET_TYPE_IMPACT_FX, impact_fx, FxImpactTable) \
	x(ASSET_TYPE_IMPACTFXTABLE, impact_fx_table, ImpactFxTable) \
	x(ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE, impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable) \
	x(ASSET_TYPE_HUDOUTLINE, hud_outline, HudOutlineDef) \
	x(ASSET_TYPE_RAGDOLLASSET, ragdoll_asset, RagdollAsset) \
	x(ASSET_TYPE_PHYSICSLIBRARY, physics_library, PhysicsLibrary) \
	x(ASSET_TYPE_PHYSICS_FX_PIPELINE, physics_fx_pipeline, PhysicsFXPipeline) \
	x(ASSET_TYPE_XMODEL_DETAIL_COLLISION, xmodel_detail_collision, XModelDetailCollision) \
	x(ASSET_TYPE_COLLISION_TILE, collision_tile, CollisionTile) \
	x(ASSET_TYPE_DYN_ENTITY_LIST, dyn_entity_list, DynEntityList) \
	x(ASSET_TYPE_AIREGIONGRAPHS, ai_region_graphs, AIRegionGraphs) \
	x(ASSET_TYPE_MOVINGPLATFORM, moving_platform, MovingPlatform) \
	x(ASSET_TYPE_CINEMATIC_MOTION, cinematic_motion, CinematicMotionDef) \
	x(ASSET_TYPE_CLIENT_CHARACTER, client_character, ClientCharacter) \
	x(ASSET_TYPE_SKELETONCONSTRAINTS, skeleton_constraints, SkeletonConstraints) \
	x(ASSET_TYPE_XCOMPOSITEMODEL, composite_model, XCompositeModelDef) \
	x(ASSET_TYPE_SCRIPTABLEVARIANT, scriptable_variant, ScriptableVariant) \
	x(ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, map_voxelized_state_format, MapVoxelizedStateFormat) \
	x(ASSET_TYPE_DECAL_VOLUME_MATERIAL, decal_volume_material, GfxDecalVolumeMaterial) \
	x(ASSET_TYPE_DECAL_VOLUME_MASK, decal_volume_mask, GfxDecalVolumeMask) \
	x(ASSET_TYPE_MATERIALCAMOANIMATIONPARAMS, material_camo_animation_params, MaterialCamoAnimationParams) \
	x(ASSET_TYPE_SNDASSET, snd_asset, SndAsset) \

namespace zonetool::iw9::converter::jup::same_layout
{
	template <typename Asset, typename Target, typename Source>
	void dump(Source* asset, const zonetool::jup::XAssetType type)
	{
		static_assert(sizeof(Target) == sizeof(Source));
		static_assert(std::is_trivially_copyable_v<Target> && std::is_trivially_copyable_v<Source>);

		Target converted;
		std::memcpy(&converted, asset, sizeof(Target));
		Asset::dump(&converted);
		add_csv_row(zonetool::jup::type_to_string(type), zonetool::jup::get_asset_name(type, &converted));
	}
}
