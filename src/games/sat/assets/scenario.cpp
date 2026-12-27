#include <std_include.hpp>
#include "scenario.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void scenario::walk(Walk walk, Scenario& asset)
	{
		if (const auto entries = walk.array(asset.unknown18, asset.unknown18Count, 7))
		{
			for (auto i = 0u; i < asset.unknown18Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown20);
				walk.string(entries[i].unknown28);
			}
		}

		if (const auto entries = walk.array(asset.unknown20, asset.unknown20Count, 7))
		{
			for (auto i = 0u; i < asset.unknown20Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown10);
				walk.array(entries[i].unknown20, entries[i].unknown20Count, 7);
				walk.string(entries[i].unknown28);
				walk.array(entries[i].unknown38, entries[i].unknown38Count, 7);
				walk.array(entries[i].unknown48, entries[i].unknown48Count, 3);
			}
		}

		walk.array(asset.unknown28, asset.unknown28Count, 7);

		if (const auto entries = walk.shared_array(asset.unknown30, asset.unknown30Count, 7))
		{
			for (auto i = 0u; i < asset.unknown30Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown18);
			}
		}

		if (const auto entries = walk.shared_array(asset.unknown40, asset.unknown40Count, 7))
		{
			for (auto i = 0u; i < asset.unknown40Count; i++)
			{
				if (const auto pairs = walk.shared_array(entries[i].pairs, entries[i].pairCount, 7))
				{
					for (auto j = 0u; j < entries[i].pairCount; j++)
					{
						walk.string(pairs[j].unknown0);
						walk.string(pairs[j].unknown8);
					}
				}
			}
		}
	}

	template class walked_asset<scenario, Scenario, ASSET_TYPE_SCENARIO>;
}
