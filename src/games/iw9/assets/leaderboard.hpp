#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class leaderboard_def : public walked_asset<leaderboard_def, LeaderboardDef, ASSET_TYPE_LEADERBOARD>
	{
	public:
		static constexpr auto folder = "leaderboarddef";
		static constexpr auto extension = ".leaderboarddefb";

		template <typename Walk>
		static void walk(Walk walk, LeaderboardDef& asset);
	};

	class virtual_leaderboard_def : public walked_asset<virtual_leaderboard_def, VirtualLeaderboardDef, ASSET_TYPE_VIRTUAL_LEADERBOARD>
	{
	public:
		static constexpr auto folder = "virtualleaderboarddef";
		static constexpr auto extension = ".virtualleaderboarddefb";

		template <typename Walk>
		static void walk(Walk walk, VirtualLeaderboardDef& asset);
	};

	extern template class walked_asset<leaderboard_def, LeaderboardDef, ASSET_TYPE_LEADERBOARD>;
	extern template class walked_asset<virtual_leaderboard_def, VirtualLeaderboardDef, ASSET_TYPE_VIRTUAL_LEADERBOARD>;
}
