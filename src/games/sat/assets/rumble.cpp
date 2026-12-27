#include <std_include.hpp>
#include "rumble.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void rumble::walk(Walk walk, RumbleInfo& asset)
	{
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.highRumbleGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.lowRumbleGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.leftTriggerRumbleGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.rightTriggerRumbleGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown30);
	}

	template <typename Walk>
	void rumble_graph::walk(Walk, RumbleGraph&)
	{
	}

	template class walked_asset<rumble, RumbleInfo, ASSET_TYPE_RUMBLE>;
	template class walked_asset<rumble_graph, RumbleGraph, ASSET_TYPE_RUMBLE_GRAPH>;
}
