#include <std_include.hpp>
#include "aimarkupgenerated.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_generated_data(Walk& walk, AIMarkupGeneratedData& data)
		{
			walk.script_strings(data.names, data.nameCount);
			walk.array(data.unknown18, data.count, 3);
			walk.array(data.unknown20, data.count, 3);
			walk.array(data.unknown30, data.unknown30Count, 3);
			walk.array(data.boxes, data.boxCount, 3);
			walk.array(data.indices.unknown8, data.indices.unknown8Count, 1);
			walk.array(data.indices.unknown18, data.indices.unknown18Count, 0);
			walk.array(data.lookup.unknown8, data.lookup.unknown8Count, 0);
			walk.array(data.lookup.unknown18, data.lookup.unknown18Count, 3);
			walk.array(data.lookup.unknown28, data.lookup.unknown28Count, 1);
			walk.array(data.regions, data.regionCount, 3);
		}
	}

	template <typename Walk>
	void aimarkup_generated::walk(Walk walk, AIMarkupGenerated& asset)
	{
		if (const auto groups = walk.array(asset.groups, asset.groupCount, 7))
		{
			for (auto i = 0u; i < asset.groupCount; i++)
			{
				walk.array(groups[i].points, groups[i].pointCount, 3);
			}
		}

		walk.array(asset.entries, asset.entryCount, 3);
		walk_generated_data(walk, asset.data);
	}

	template class walked_asset<aimarkup_generated, AIMarkupGenerated, ASSET_TYPE_AIMARKUP_GENERATED>;
}
