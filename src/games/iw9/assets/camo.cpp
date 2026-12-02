#include <std_include.hpp>
#include "camo.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void camo::walk(Walk walk, Camo& asset)
	{
		walk.script_string(asset.internalName);
		if (const auto defs = walk.array(asset.textureDefs, asset.textureDefCount, 7))
		{
			for (auto i = 0u; i < asset.textureDefCount; i++)
			{
				walk.asset(ASSET_TYPE_IMAGE, defs[i].image);
			}
		}
	}

	template class walked_asset<camo, Camo, ASSET_TYPE_CAMO>;
}
