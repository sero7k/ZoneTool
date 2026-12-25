#include <std_include.hpp>
#include "lightdef.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void light_def::walk(Walk walk, GfxLightDef& asset)
	{
		walk.asset(ASSET_TYPE_IESPROFILE, asset.iesProfile);
	}

	template <typename Walk>
	void ies_profile::walk(Walk walk, GfxLightIesProfile& asset)
	{
		walk.array(asset.data, asset.dataSize, 0);
	}

	template <typename Walk>
	void pbg_curve::walk(Walk walk, PbgCurve& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template <typename Walk>
	void pbg_postfx_bundle::walk(Walk walk, PbgPostFxBundle& asset)
	{
		for (auto& image : asset.unknown1FA0)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}

		walk.asset(ASSET_TYPE_PBGEFFECTS, asset.effects);
		for (auto& image : asset.unknown179B0)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
	}

	template <typename Walk>
	void gobo::walk(Walk walk, Gobo& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
	template class walked_asset<gobo, Gobo, ASSET_TYPE_GOBO>;
	template class walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>;
	template class walked_asset<pbg_postfx_bundle, PbgPostFxBundle, ASSET_TYPE_PBGPOSTFXBUNDLE>;
	template class walked_asset<pbg_curve, PbgCurve, ASSET_TYPE_PBGCURVE>;
}
