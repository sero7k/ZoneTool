#include <std_include.hpp>
#include "character.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void character::walk(Walk walk, Character& asset)
	{
		walk.asset(ASSET_TYPE_DISMEMBERMENT, asset.dismemberment);
		if (const auto types = walk.array(asset.dismembermentTypes, asset.numDismembermentTypes, 7))
		{
			for (auto i = 0u; i < asset.numDismembermentTypes; i++)
			{
				walk.asset(ASSET_TYPE_DISMEMBERMENTTYPE, types[i].unknown0);
				walk.asset(ASSET_TYPE_DISMEMBERMENTTYPE, types[i].unknown8);
			}
		}

		for (auto& tag : asset.unknown68)
		{
			walk.script_string(tag);
		}

		walk_asset_array(walk, ASSET_TYPE_AIANIMSETTINGS, asset.animSettings, asset.numAnimSettings);
		walk.asset(ASSET_TYPE_WEATHERLAYERMASK, asset.weatherLayerMask);
		walk.script_string(asset.unknown88);

		if (const auto strings = walk.array(asset.unknown90, asset.unknown90Count, 7))
		{
			for (auto i = 0u; i < asset.unknown90Count; i++)
			{
				walk.string(strings[i]);
			}
		}

		walk.script_string(asset.unknownBC);

		if (const auto groups = walk.array(asset.unknownC8, asset.unknownC8Count, 7))
		{
			for (auto i = 0u; i < asset.unknownC8Count; i++)
			{
				if (const auto entries = walk.array(groups[i].entries, groups[i].entryCount, 7))
				{
					for (auto j = 0u; j < groups[i].entryCount; j++)
					{
						walk.script_string(entries[j].name);
					}
				}
			}
		}

		for (auto& alias : asset.modelAliases)
		{
			walk.asset(ASSET_TYPE_XMODELALIAS, alias);
		}
	}

	template class walked_asset<character, Character, ASSET_TYPE_CHARACTER>;
}
