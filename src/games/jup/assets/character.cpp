#include <std_include.hpp>
#include "character.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void character::walk(Walk walk, Character& asset)
	{
		for (auto& tag : asset.unknownC)
		{
			walk.script_string(tag);
		}

		walk.script_string(asset.unknown50);
	}

	template class walked_asset<character, Character, ASSET_TYPE_CHARACTER>;
}
