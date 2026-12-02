#include <std_include.hpp>
#include "lightdef.hpp"

namespace zonetool::jup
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

	template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
	template class walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>;
}
