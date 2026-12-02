#include <std_include.hpp>
#include "gameprops.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void game_props::walk(Walk walk, GameProps& asset)
	{
		walk.asset(ASSET_TYPE_VFX, asset.unknown10);
		walk.asset(ASSET_TYPE_VFX, asset.unknown20);
		walk.string(asset.unknown28);
	}

	template class walked_asset<game_props, GameProps, ASSET_TYPE_GAMEPROPS>;
}
