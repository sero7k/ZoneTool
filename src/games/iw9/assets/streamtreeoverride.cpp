#include <std_include.hpp>
#include "streamtreeoverride.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void stream_tree_override::walk(Walk walk, StreamTreeOverride& asset)
	{
		if (const auto nodes = walk.array(asset.imageNodes, asset.imageNodeCount, 7))
		{
			for (auto i = 0u; i < asset.imageNodeCount; i++)
			{
				walk.asset(ASSET_TYPE_IMAGE, nodes[i].desImage);
			}
		}
	}

	template class walked_asset<stream_tree_override, StreamTreeOverride, ASSET_TYPE_STREAM_TREE_OVERRIDE>;
}
