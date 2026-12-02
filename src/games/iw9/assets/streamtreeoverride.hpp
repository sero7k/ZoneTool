#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class stream_tree_override : public walked_asset<stream_tree_override, StreamTreeOverride, ASSET_TYPE_STREAM_TREE_OVERRIDE>
	{
	public:
		static constexpr auto folder = "streamtreeoverride";
		static constexpr auto extension = ".streamtreeoverrideb";

		template <typename Walk>
		static void walk(Walk walk, StreamTreeOverride& asset);
	};

	extern template class walked_asset<stream_tree_override, StreamTreeOverride, ASSET_TYPE_STREAM_TREE_OVERRIDE>;
}
