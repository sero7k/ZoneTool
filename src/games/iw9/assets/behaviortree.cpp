#include <std_include.hpp>
#include "behaviortree.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void behavior_tree::walk(Walk walk, BehaviorTree& asset)
	{
		if (const auto nodes = walk.array(asset.nodes, asset.nodeCount, 7))
		{
			for (auto i = 0u; i < asset.nodeCount; i++)
			{
				walk.string(nodes[i].name);
			}
		}
		walk.array(asset.funcIDs, asset.numFuncIDs, 3);
		walk.array(asset.decorators, asset.decoratorCount, 1);
	}

	template class walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>;
}
