#include <std_include.hpp>
#include "aimarkupgenerated.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void aimarkup_generated::walk(Walk walk, AIMarkupGenerated& asset)
	{
		walk.script_strings(asset.unknown8, asset.unknown8Count);
		walk.array(asset.unknown20, asset.count, 3);
		walk.array(asset.unknown28, asset.count, 3);
		walk.array(asset.unknown38, asset.unknown38Count, 3);
		walk.array(asset.triangles, asset.triangleCount, 1);
		if (const auto groups = walk.array(asset.groups, asset.groupCount, 7))
		{
			for (auto i = 0u; i < asset.groupCount; i++)
			{
				walk.array(groups[i].points, groups[i].pointCount, 3);
			}
		}
		walk.array(asset.entries, asset.entryCount, 3);
	}

	template class walked_asset<aimarkup_generated, AIMarkupGenerated, ASSET_TYPE_AIMARKUP_GENERATED>;
}
