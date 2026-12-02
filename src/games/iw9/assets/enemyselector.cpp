#include <std_include.hpp>
#include "enemyselector.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void enemy_selector::walk(Walk walk, EnemySelector& asset)
	{
		walk.script_string(asset.scrName);
	}

	template class walked_asset<enemy_selector, EnemySelector, ASSET_TYPE_ENEMY_SELECTOR>;
}
