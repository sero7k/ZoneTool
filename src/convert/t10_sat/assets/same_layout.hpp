#pragma once

#define T10_SAT_SAME_LAYOUT_ASSETS(x) \
	x(ASSET_TYPE_AIOBSTACLE, ai_obstacle, AIObstacle) \
	x(ASSET_TYPE_DYN_ENTITY_LIST, dyn_entity_list, DynEntityList) \
	x(ASSET_TYPE_EDGE_LIST, map_edge_list, MapEdgeList) \
	x(ASSET_TYPE_FOG_SPLINE, fog_spline, GfxFogSpline) \
	x(ASSET_TYPE_FOOTSTEPSFXOVERRIDE, footstep_sfx_override, FootstepSfxOverride) \
	x(ASSET_TYPE_GRADING_CLUT, grading_clut, GfxGradingClut) \
	x(ASSET_TYPE_IESPROFILE, ies_profile, GfxLightIesProfile) \
	x(ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE, impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable) \
	x(ASSET_TYPE_LIGHT_DEF, light_def, GfxLightDef) \
	x(ASSET_TYPE_LOCALIZE_ENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_PHYSICS_FX_PIPELINE, physics_fx_pipeline, PhysicsFXPipeline) \
	x(ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, physics_sfx_event, PhysicsSFXEventAsset) \
	x(ASSET_TYPE_STRINGTABLE, string_table, StringTable) \
	x(ASSET_TYPE_SURFACE_FX, surface_fx, SurfaceFxTable) \
	x(ASSET_TYPE_VISIONSET, vision_set, VisionSet) \
	x(ASSET_TYPE_VOLUMETRICHEIGHTMAP, volumetric_heightmap, VolumetricHeightmap) \
	x(ASSET_TYPE_WATERSYSTEM, water_system, WaterSystem) \
	x(ASSET_TYPE_WATERVIS, water_vis, WaterVis) \
	x(ASSET_TYPE_WEATHERWIND, weather_wind, WeatherWind) \
	x(ASSET_TYPE_XANIMCURVE, anim_curve, XAnimCurve) \
	x(ASSET_TYPE_XANIMTREE, xanim_tree, XAnimTree) \
	x(ASSET_TYPE_XCOMPOSITEMODEL, composite_model, XCompositeModelDef) \

namespace zonetool::t10::converter::sat::same_layout_assets
{
	template <typename Asset, typename T, typename S>
	void dump(S* asset, const target::XAssetType type)
	{
		T converted;
		copy_field(converted, *asset);
		dump_target<Asset>(type, &converted);
	}
}
