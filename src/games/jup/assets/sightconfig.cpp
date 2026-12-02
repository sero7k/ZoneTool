#include <std_include.hpp>
#include "sightconfig.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void sight_config::walk(Walk walk, SightConfig& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0; i < asset.entryCount; i++)
			{
				auto& data = entries[i].data;
				if (entries[i].type == 1)
				{
					walk_bytes(walk, data.shape.unknown0, 0x28, 3);
				}
				else if (entries[i].type == 2)
				{
					walk_bytes(walk, data.shapeList.unknown0, 0x28, 3);
					walk_bytes(walk, data.shapeList.unknown10, 0x14 * data.shapeList.count, 3);
				}
			}
		}
	}

	template class walked_asset<sight_config, SightConfig, ASSET_TYPE_SIGHTCONFIG>;
}
