#include <std_include.hpp>
#include "blendspace2d.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void blend_space_2d::walk(Walk walk, BlendSpace2DDef& asset)
	{
		walk.script_string(asset.unknown18);
		walk.script_string(asset.unknown1C);

		if (const auto entries = walk.array(asset.animEntries, asset.numAnimEntries, 7))
		{
			for (auto i = 0u; i < asset.numAnimEntries; i++)
			{
				if (asset.flags & BLEND_SPACE_2D_FLAG_NESTED)
				{
					walk.asset(ASSET_TYPE_BLEND_SPACE_2D, entries[i].u.blendSpace);
				}
				else
				{
					walk.asset(ASSET_TYPE_XANIMPARTS, entries[i].u.anim);
				}
			}
		}

		walk.array(asset.triangleCoords, asset.numTriangleCoords, 3);
		walk.script_string(asset.unknown38);
		walk.script_string(asset.unknown50);
	}

	template class walked_asset<blend_space_2d, BlendSpace2DDef, ASSET_TYPE_BLEND_SPACE_2D>;
}
