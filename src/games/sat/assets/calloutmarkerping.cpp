#include <std_include.hpp>
#include "calloutmarkerping.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void callout_marker_ping::walk(Walk walk, CalloutMarkerPing& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown8);
		walk.string(asset.unknown38);
		walk.string(asset.unknown40);
		walk.string(asset.unknown48);
	}

	template class walked_asset<callout_marker_ping, CalloutMarkerPing, ASSET_TYPE_CALLOUTMARKERPING>;
}
