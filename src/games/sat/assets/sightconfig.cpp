#include <std_include.hpp>
#include "sightconfig.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void sight_config::walk(Walk walk, SightConfig& asset)
	{
		const auto* const source = asset.entries;
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				auto& entry = entries[i];
				walk_element_key(walk, entry, &source[i]);

				if (entry.type == 1)
				{
					walk_element_reference(walk, entry.data.unknown0, asset.entries, asset.entryCount);
				}
				else if (entry.type == 2)
				{
					auto& list = entry.data.shapeList;
					walk_element_reference(walk, list.unknown0, asset.entries, asset.entryCount);
					walk.array(list.unknown10, list.count, 3);
				}
			}
		}
	}

	template class walked_asset<sight_config, SightConfig, ASSET_TYPE_SIGHTCONFIG>;
}
