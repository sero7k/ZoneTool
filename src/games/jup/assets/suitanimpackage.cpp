#include <std_include.hpp>
#include "suitanimpackage.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_time_pair(Walk& walk, AnimTimePair& pair)
		{
			walk.array(pair.times1, pair.numTimes1, 3);
			walk.array(pair.times2, pair.numTimes2, 3);
		}

		template <typename Walk>
		void walk_weap_class(Walk& walk, SuitAnimPerWeapClass& weap_class)
		{
			if (const auto anims = walk.array(weap_class.anims, weap_class.numAnims, 7))
			{
				for (auto i = 0u; i < weap_class.numAnims; i++)
				{
					walk.asset(ASSET_TYPE_XANIMPARTS, anims[i].anim);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_GESTURE, weap_class.gestures, weap_class.numGestures);
			walk.array(weap_class.gestureAnimTypes, weap_class.numGestures, 0);
			walk.asset(ASSET_TYPE_CINEMATIC_MOTION, weap_class.cinematicMotion);

			for (auto& pair : weap_class.unknown30)
			{
				walk_time_pair(walk, pair);
			}

			for (auto& list : weap_class.unknown168)
			{
				walk.array(list.times, list.numTimes, 3);
			}

			for (auto& list : weap_class.unknown218)
			{
				walk.array(list.times, list.numTimes, 3);
			}

			for (auto& pair : weap_class.unknown2C8)
			{
				walk_time_pair(walk, pair);
			}
		}
	}

	template <typename Walk>
	void suit_anim_package::walk(Walk walk, SuitAnimPackage& asset)
	{
		if (const auto classes = walk.array(asset.animOverrides, 8, 7))
		{
			for (auto i = 0; i < 8; i++)
			{
				walk_weap_class(walk, classes[i]);
			}
		}

		for (auto& gesture : asset.gestures)
		{
			walk.asset(ASSET_TYPE_GESTURE, gesture);
		}
	}

	template class walked_asset<suit_anim_package, SuitAnimPackage, ASSET_TYPE_SUITANIMPACKAGE>;
}
