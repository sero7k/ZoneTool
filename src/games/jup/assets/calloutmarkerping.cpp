#include <std_include.hpp>
#include "calloutmarkerping.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void callout_marker_ping::walk(Walk walk, CalloutMarkerPing& asset)
	{
		walk.string(asset.unknown8);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown28);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown30);
		walk.string(asset.unknown50);
		walk.array(asset.unknown60, asset.numUnknown60, 7);
	}

	template class walked_asset<callout_marker_ping, CalloutMarkerPing, ASSET_TYPE_CALLOUTMARKERPING>;
}
