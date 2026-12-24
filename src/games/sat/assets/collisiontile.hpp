#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class collision_tile : public walked_asset<collision_tile, CollisionTile, ASSET_TYPE_COLLISION_TILE>
	{
	public:
		static constexpr auto folder = "collisiontile";
		static constexpr auto extension = ".collisiontileb";

		template <typename Walk>
		static void walk(Walk walk, CollisionTile& asset);
	};

	extern template class walked_asset<collision_tile, CollisionTile, ASSET_TYPE_COLLISION_TILE>;
}
