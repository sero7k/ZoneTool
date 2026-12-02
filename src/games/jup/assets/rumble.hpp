#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class rumble : public walked_asset<rumble, RumbleInfo, ASSET_TYPE_RUMBLE>
	{
	public:
		static constexpr auto folder = "rumble";
		static constexpr auto extension = ".rumbleb";

		template <typename Walk>
		static void walk(Walk walk, RumbleInfo& asset);
	};

	class rumble_graph : public walked_asset<rumble_graph, RumbleGraph, ASSET_TYPE_RUMBLE_GRAPH>
	{
	public:
		static constexpr auto folder = "rumblegraph";
		static constexpr auto extension = ".rumblegraphb";

		template <typename Walk>
		static void walk(Walk walk, RumbleGraph& asset);
	};

	extern template class walked_asset<rumble, RumbleInfo, ASSET_TYPE_RUMBLE>;
	extern template class walked_asset<rumble_graph, RumbleGraph, ASSET_TYPE_RUMBLE_GRAPH>;
}
