#include <std_include.hpp>
#include "animpackage.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_time_pairs(Walk& walk, AnimTimePair*& field, const std::size_t count)
		{
			if (const auto pairs = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(pairs[i].times1, pairs[i].numTimes1, 3);
					walk.array(pairs[i].times2, pairs[i].numTimes2, 3);
				}
			}
		}

		template <typename Walk>
		void walk_time_lists(Walk& walk, AnimTimeList*& field, const std::size_t count)
		{
			if (const auto lists = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(lists[i].times, lists[i].numTimes, 3);
				}
			}
		}
	}

	template <typename Walk>
	void weapon_anim_package::walk(Walk walk, WeaponAnimPackage& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_XANIMPARTS, asset.anims, 0x804);
		walk.array(asset.timers, 0x2CE, 1);
		for (auto& gesture : asset.gestures)
		{
			walk.asset(ASSET_TYPE_GESTURE, gesture);
		}

		walk.asset(ASSET_TYPE_EXECUTION, asset.execution);
		walk_asset_array(walk, ASSET_TYPE_BLEND_SPACE_2D, asset.blendSpaces, 8);
		walk_time_pairs(walk, asset.unknown80, 13);
		walk_time_lists(walk, asset.unknown88, 11);
		walk_time_lists(walk, asset.unknown90, 11);
		walk_time_pairs(walk, asset.unknown98, 11);
		for (auto& time_set : asset.timeSets)
		{
			if (const auto sets = walk.array(time_set.sets, 8, 7))
			{
				for (auto i = 0; i < 8; i++)
				{
					walk.array(sets[i].times, sets[i].numTimes, 3);
				}
			}
		}
	}

	template class walked_asset<weapon_anim_package, WeaponAnimPackage, ASSET_TYPE_ANIM_PACKAGE>;
}
