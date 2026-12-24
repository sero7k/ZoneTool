#include <std_include.hpp>
#include "camo.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void camo::walk(Walk walk, Camo& asset)
	{
		walk.script_string(asset.internalName);
		for (auto& images : asset.unknown8)
		{
			for (auto& image : images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}
		}
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown120);
		for (auto& vfx : asset.unknown130)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
		walk.asset(ASSET_TYPE_MATERIALANIMATION, asset.unknown128);
	}

	template class walked_asset<camo, Camo, ASSET_TYPE_CAMO>;
}
