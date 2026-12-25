#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class stream_tree_asset : public walked_asset<stream_tree_asset, StreamTreeAsset, ASSET_TYPE_STREAMTREEASSET>
	{
	public:
		static constexpr auto folder = "streamtreeasset";
		static constexpr auto extension = ".streamtreeassetb";

		template <typename Walk>
		static void walk(Walk walk, StreamTreeAsset& asset);
	};

	extern template class walked_asset<stream_tree_asset, StreamTreeAsset, ASSET_TYPE_STREAMTREEASSET>;
}
