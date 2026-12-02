#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class callout_marker_ping : public walked_asset<callout_marker_ping, CalloutMarkerPing, ASSET_TYPE_CALLOUTMARKERPING>
	{
	public:
		static constexpr auto folder = "calloutmarkerping";
		static constexpr auto extension = ".calloutmarkerpingb";

		template <typename Walk>
		static void walk(Walk walk, CalloutMarkerPing& asset);
	};

	extern template class walked_asset<callout_marker_ping, CalloutMarkerPing, ASSET_TYPE_CALLOUTMARKERPING>;
}
