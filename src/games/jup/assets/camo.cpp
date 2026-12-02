#include <std_include.hpp>
#include "camo.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void camo::walk(Walk walk, Camo& asset)
	{
		walk.script_string(asset.internalName);
		for (auto* images : {asset.unknown10, asset.unknown28, asset.unknown40, asset.unknown58})
		{
			for (auto i = 0; i < 3; i++)
			{
				walk.asset(ASSET_TYPE_IMAGE, images[i]);
			}
		}
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown70);
		walk.asset(ASSET_TYPE_VFX, asset.unknown1A0.particleSystemDef);
		walk.asset(ASSET_TYPE_VFX, asset.unknown1C0.particleSystemDef);
		walk.asset(ASSET_TYPE_MATERIALANIMATION, asset.unknown1C8);
	}

	template class walked_asset<camo, Camo, ASSET_TYPE_CAMO>;
}
