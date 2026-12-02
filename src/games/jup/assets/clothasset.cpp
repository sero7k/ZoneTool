#include <std_include.hpp>
#include "clothasset.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void cloth_asset::walk(Walk walk, ClothAsset& asset)
	{
		walk.array(asset.havokData, asset.havokDataSize, 15);

		if (const auto sets = walk.array(asset.boneMappingSets, asset.boneMappingSetCount, 7))
		{
			for (auto i = 0u; i < asset.boneMappingSetCount; i++)
			{
				if (const auto mappings = walk.array(sets[i].boneMappings, sets[i].boneMappingCount, 7))
				{
					for (auto j = 0u; j < sets[i].boneMappingCount; j++)
					{
						walk.array(mappings[j].tagNames, mappings[j].tagCount, 3);
					}
				}
			}
		}

		walk.string(asset.animationStateName);

		if (const auto lods = walk.array(asset.simulationLods, asset.simulationLodCount, 7))
		{
			for (auto i = 0u; i < asset.simulationLodCount; i++)
			{
				walk.string(lods[i].stateName);
			}
		}

		walk.array(asset.sounds, asset.soundCount, 7);
	}

	template class walked_asset<cloth_asset, ClothAsset, ASSET_TYPE_CLOTH_ASSET>;
}
