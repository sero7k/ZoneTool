#include <std_include.hpp>
#include "collisiontile.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void collision_tile::walk(Walk walk, CollisionTile& asset)
	{
		walk.string(asset.unknown20);

		if (const auto models = walk.array(asset.models, 1, 7))
		{
			if (const auto lists = walk.array(models->lists, models->listCount, 7))
			{
				for (auto i = 0u; i < models->listCount; i++)
				{
					if (const auto entries = walk.array(lists[i].models, lists[i].numModels, 7))
					{
						for (auto j = 0u; j < lists[i].numModels; j++)
						{
							walk.asset(ASSET_TYPE_PHYSICSASSET, entries[j].physicsAsset);
							walk.asset(ASSET_TYPE_XMODEL_DETAIL_COLLISION, entries[j].detailCollision);
							walk.array(entries[j].instances, entries[j].numInstances, 3);
						}
					}
				}
			}
		}

		walk.array(asset.unknown28, asset.unknown28Size, 15);
		walk.array(asset.unknown30, asset.unknown30Size, 15);
		walk.array(asset.unknown60, asset.unknown60Count, 7);
		walk.array(asset.unknown70, asset.unknown70Count, 3);
	}

	template class walked_asset<collision_tile, CollisionTile, ASSET_TYPE_COLLISION_TILE>;
}
