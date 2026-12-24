#pragma once

#define JUP_T10_SAME_LAYOUT_ASSETS(x) \
	x(ASSET_TYPE_RAWFILE, rawfile, RawFile) \
	x(ASSET_TYPE_STRINGTABLE, string_table, StringTable) \
	x(ASSET_TYPE_LOCALIZE_ENTRY, localize, LocalizeEntry) \
	x(ASSET_TYPE_XANIMCURVE, anim_curve, XAnimCurve) \
	x(ASSET_TYPE_FOG_SPLINE, fog_spline, GfxFogSpline) \
	x(ASSET_TYPE_GFXUMBRATOME, gfx_umbra_tome, GfxUmbraTome) \
	x(ASSET_TYPE_LIGHT_DEF, light_def, GfxLightDef) \
	x(ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, physics_sfx_event, PhysicsSFXEventAsset) \
	x(ASSET_TYPE_DECAL_VOLUME_MASK, decal_volume_mask, GfxDecalVolumeMask) \

namespace zonetool::jup::converter::t10::same_layout
{
	template <typename Asset, typename Target, typename Source>
	void dump(Source* asset, const zonetool::t10::XAssetType type)
	{
		static_assert(sizeof(Target) == sizeof(Source));
		static_assert(std::is_trivially_copyable_v<Target> && std::is_trivially_copyable_v<Source>);

		Target converted;
		std::memcpy(&converted, asset, sizeof(Target));
		Asset::dump(&converted);
		add_csv_row(zonetool::t10::type_to_string(type), zonetool::t10::get_asset_name(type, &converted));
	}
}
