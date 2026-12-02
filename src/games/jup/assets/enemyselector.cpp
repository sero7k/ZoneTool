#include <std_include.hpp>
#include "enemyselector.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void enemy_selector::walk(Walk, EnemySelector&)
	{
	}

	template class walked_asset<enemy_selector, EnemySelector, ASSET_TYPE_ENEMY_SELECTOR>;
}
