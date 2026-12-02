#include <std_include.hpp>
#include "scenario.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void scenario::walk(Walk walk, Scenario& asset)
	{
		if (const auto entries = walk.array(asset.unknown18, asset.unknown18Count, 7))
		{
			for (auto i = 0u; i < asset.unknown18Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown18);
				walk.array(entries[i].unknown28, entries[i].unknown28Count, 3);
				walk.string(entries[i].unknown30);
				walk.string(entries[i].unknown38);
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
			}
		}

		walk.array(asset.unknown28, asset.unknown28Count, 7);

		if (const auto entries = walk.array(asset.unknown30, asset.unknown30Count, 7))
		{
			for (auto i = 0u; i < asset.unknown30Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown10);
			}
		}
	}

	template class walked_asset<scenario, Scenario, ASSET_TYPE_SCENARIO>;
}
