#include <std_include.hpp>
#include "animpackage.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_time_pairs(Walk& walk, AnimTimePair*& field, const std::size_t count)
		{
			if (const auto pairs = walk.shared_array(field, count, 7))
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
			if (const auto lists = walk.shared_array(field, count, 7))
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
		if (const auto anims = walk.shared_array(asset.anims, 1, 7))
		{
			walk.shared_array(anims->unknown258, anims->unknown258Count, 1);
			if (const auto parts = walk.shared_array(anims->anims, anims->animCount, 7))
			{
				for (auto i = 0u; i < anims->animCount; i++)
				{
					walk.asset(ASSET_TYPE_XANIMPARTS, parts[i]);
				}
			}
		}

		walk.shared_array(asset.timers, 0x628, 1);
		for (auto& gesture : asset.gestures)
		{
			walk.asset(ASSET_TYPE_GESTURE, gesture);
		}

		for (auto& execution : asset.executions)
		{
			walk.asset(ASSET_TYPE_EXECUTION, execution);
		}

		walk_shared_asset_array(walk, ASSET_TYPE_XANIMNODE, asset.nodes, 31);
		walk_time_pairs(walk, asset.unknownA8, 18);
		walk_time_lists(walk, asset.unknownB0, 11);
		walk_time_lists(walk, asset.unknownB8, 11);
		walk_time_pairs(walk, asset.unknownC0, 11);
		for (auto& time_set : asset.timeSets)
		{
			if (const auto sets = walk.shared_array(time_set.sets, 8, 7))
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
