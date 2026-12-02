#include <std_include.hpp>
#include "clientcharacter.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void client_character::walk(Walk walk, ClientCharacter& asset)
	{
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.scriptableDef);
		walk.string(asset.animFileName);
		walk.string(asset.animTreeName);
	}

	template class walked_asset<client_character, ClientCharacter, ASSET_TYPE_CLIENT_CHARACTER>;
}
