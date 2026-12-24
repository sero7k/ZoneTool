#include <std_include.hpp>
#include "vtmdata.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_blob(Walk& walk, DataBlob*& field)
		{
			if (const auto blob = walk.shared_array(field, 1, 7))
			{
				walk_terrain_blob(walk, *blob);
			}
		}
	}

	template <typename Walk>
	void vtm_data::walk(Walk walk, VtmData& asset)
	{
		if (const auto tiles = walk.array(asset.tiles, asset.tileCount, 7))
		{
			for (auto i = 0u; i < asset.tileCount; i++)
			{
				if (const auto pairs = walk.array(tiles[i].pairs, tiles[i].pairCount, 7))
				{
					for (auto j = 0u; j < tiles[i].pairCount; j++)
					{
						walk_blob(walk, pairs[j].unknown0);
						walk_blob(walk, pairs[j].unknown8);
					}
				}
			}
		}
	}

	template class walked_asset<vtm_data, VtmData, ASSET_TYPE_VTMDATA>;
}
