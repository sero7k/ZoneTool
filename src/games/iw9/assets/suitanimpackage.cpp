#include <std_include.hpp>
#include "suitanimpackage.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void suit_anim_package::walk(Walk walk, SuitAnimPackage& asset)
	{
		if (const auto classes = walk.array(asset.animOverrides, 6, 7))
		{
			for (auto i = 0; i < 6; i++)
			{
				if (const auto anims = walk.array(classes[i].anims, classes[i].numAnims, 7))
				{
					for (auto j = 0u; j < classes[i].numAnims; j++)
					{
						walk.asset(ASSET_TYPE_XANIMPARTS, anims[j].anim);
					}
				}

				if (const auto gestures = walk.array(classes[i].gestures, classes[i].numGestures, 7))
				{
					for (auto j = 0u; j < classes[i].numGestures; j++)
					{
						walk.asset(ASSET_TYPE_GESTURE, gestures[j].gesture);
					}
				}

				walk.asset(ASSET_TYPE_CINEMATIC_MOTION, classes[i].cinematicMotion);
			}
		}
	}

	template class walked_asset<suit_anim_package, SuitAnimPackage, ASSET_TYPE_SUITANIMPACKAGE>;
}
