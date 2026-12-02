#include <std_include.hpp>
#include "gesture.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void gesture::walk(Walk walk, Gesture& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_XANIMPARTS, asset.anims, 41);
		walk.array(asset.unknown90, asset.unknown90Count, 3);
		walk.array(asset.unknown98, asset.unknown98Count, 3);
	}

	template class walked_asset<gesture, Gesture, ASSET_TYPE_GESTURE>;
}
