#include <std_include.hpp>
#include "aimarkupgenerated.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void aimarkup_generated::walk(Walk walk, AIMarkupGenerated& asset)
	{
		walk.array(asset.unknown10, asset.count, 3);
		walk.array(asset.unknown18, asset.count, 3);
	}

	template class walked_asset<aimarkup_generated, AIMarkupGenerated, ASSET_TYPE_AIMARKUP_GENERATED>;
}
