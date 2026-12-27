#include <std_include.hpp>
#include "physicsbonegraph.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void physics_bone_graph::walk(Walk walk, PhysicsBoneGraph& asset)
	{
		walk.array(asset.unknown8, asset.unknown8Count, 7);
		walk.array(asset.unknown10, asset.unknown10Count, 1);
		if (const auto entries = walk.array(asset.unknown18, asset.unknown18Count, 7))
		{
			for (auto i = 0u; i < asset.unknown18Count; i++)
			{
				walk.array(entries[i].unknown0, entries[i].unknown0Count, 7);
			}
		}
	}

	template class walked_asset<physics_bone_graph, PhysicsBoneGraph, ASSET_TYPE_PHYSICSBONEGRAPH>;
}
