#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class enemy_selector : public walked_asset<enemy_selector, EnemySelector, ASSET_TYPE_ENEMY_SELECTOR>
	{
	public:
		static constexpr auto folder = "enemyselector";
		static constexpr auto extension = ".enemyselectorb";

		template <typename Walk>
		static void walk(Walk walk, EnemySelector& asset);
	};

	extern template class walked_asset<enemy_selector, EnemySelector, ASSET_TYPE_ENEMY_SELECTOR>;
}
