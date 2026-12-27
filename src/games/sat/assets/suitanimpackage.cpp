#include <std_include.hpp>
#include "suitanimpackage.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_time_pair(Walk& walk, AnimTimePair& pair)
		{
			walk.array(pair.times1, pair.numTimes1, 3);
			walk.array(pair.times2, pair.numTimes2, 3);
		}

		template <typename Walk, std::size_t Count>
		void walk_time_lists(Walk& walk, AnimTimeList (&lists)[Count])
		{
			for (auto& list : lists)
			{
				walk.array(list.times, list.numTimes, 3);
			}
		}

		template <typename Walk>
		void walk_weap_class(Walk& walk, SuitAnimPerWeapClass& weap_class)
		{
			if (const auto anims = walk.shared_array(weap_class.anims, weap_class.numAnims, 7))
			{
				for (auto i = 0u; i < weap_class.numAnims; i++)
				{
					walk.asset(ASSET_TYPE_XANIMPARTS, anims[i].anim);
				}
			}

			walk_shared_asset_array(walk, ASSET_TYPE_GESTURE, weap_class.gestures, weap_class.numGestures);
			walk.shared_array(weap_class.gestureAnimTypes, weap_class.numGestures, 0);
			walk.asset(ASSET_TYPE_CINEMATIC_MOTION, weap_class.cinematicMotion);
			walk.asset(ASSET_TYPE_EXECUTION, weap_class.execution);

			for (auto& pair : weap_class.unknown28)
			{
				walk_time_pair(walk, pair);
			}

			walk_time_lists(walk, weap_class.unknown1D8);
			walk_time_lists(walk, weap_class.unknown288);

			for (auto& pair : weap_class.unknown338)
			{
				walk_time_pair(walk, pair);
			}

			for (auto& curve : weap_class.unknown498)
			{
				walk.asset(ASSET_TYPE_CURVE, curve);
			}
		}
	}

	template <typename Walk>
	void suit_anim_package::walk(Walk walk, SuitAnimPackage& asset)
	{
		if (const auto classes = walk.shared_array(asset.animOverrides, 8, 7))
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
