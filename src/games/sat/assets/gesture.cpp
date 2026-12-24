#include <std_include.hpp>
#include "gesture.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void gesture::walk(Walk walk, Gesture& asset)
	{
		walk_shared_asset_array(walk, ASSET_TYPE_XANIMPARTS, asset.anims, 44);
		walk.array(asset.unknownD0.times1, asset.unknownD0.numTimes1, 3);
		walk.array(asset.unknownD0.times2, asset.unknownD0.numTimes2, 3);
		walk_shared_asset_array(walk, ASSET_TYPE_XANIMPARTS, asset.unknown10, 3);
		for (auto& reference : asset.unknown150)
		{
			walk.asset(ASSET_TYPE_XANIMPARTS, reference);
		}
		for (auto& strings : asset.unknown178)
		{
			for (auto& string : strings.unknown0)
			{
				walk.string(string);
			}
		}
		walk_shared_asset_array(walk, ASSET_TYPE_XANIMNODE, asset.unknown1F8, 3);
	}

	template class walked_asset<gesture, Gesture, ASSET_TYPE_GESTURE>;
}
