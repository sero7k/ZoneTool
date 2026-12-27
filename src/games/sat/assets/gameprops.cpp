#include <std_include.hpp>
#include "gameprops.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void game_props::walk(Walk walk, GameProps& asset)
	{
		walk.asset(ASSET_TYPE_VFX, asset.def.unknown8);
		walk.asset(ASSET_TYPE_VFX, asset.def.unknown18);
		walk.string(asset.def.unknown50);
		for (auto& reference : asset.def.unknown248)
		{
			walk.asset(ASSET_TYPE_VFX, reference);
		}
	}

	template class walked_asset<game_props, GameProps, ASSET_TYPE_GAMEPROPS>;
}
