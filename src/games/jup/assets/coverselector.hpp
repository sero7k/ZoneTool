#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class cover_selector : public walked_asset<cover_selector, CoverSelector, ASSET_TYPE_COVER_SELECTOR>
	{
	public:
		static constexpr auto folder = "coverselector";
		static constexpr auto extension = ".coverselectorb";

		template <typename Walk>
		static void walk(Walk walk, CoverSelector& asset);
	};

	extern template class walked_asset<cover_selector, CoverSelector, ASSET_TYPE_COVER_SELECTOR>;
}
