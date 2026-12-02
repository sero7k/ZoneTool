#include <std_include.hpp>
#include "leaderboard.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void leaderboard_def::walk(Walk walk, LeaderboardDef& asset)
	{
		if (const auto columns = walk.array(asset.columns, asset.columnCount, 7))
		{
			for (auto i = 0; i < asset.columnCount; i++)
			{
				walk.string(columns[i].name);
				walk.string(columns[i].statName);
			}
		}
	}

	template <typename Walk>
	void virtual_leaderboard_def::walk(Walk walk, VirtualLeaderboardDef& asset)
	{
		walk.string(asset.sourceName);
		if (const auto columns = walk.array(asset.columns, asset.columnCount, 7))
		{
			for (auto i = 0; i < asset.columnCount; i++)
			{
				walk.string(columns[i].name);
			}
		}
	}

	template class walked_asset<leaderboard_def, LeaderboardDef, ASSET_TYPE_LEADERBOARD>;
	template class walked_asset<virtual_leaderboard_def, VirtualLeaderboardDef, ASSET_TYPE_VIRTUAL_LEADERBOARD>;
}
