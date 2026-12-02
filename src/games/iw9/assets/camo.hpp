#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class camo : public walked_asset<camo, Camo, ASSET_TYPE_CAMO>
	{
	public:
		static constexpr auto folder = "camo";
		static constexpr auto extension = ".camob";

		template <typename Walk>
		static void walk(Walk walk, Camo& asset);
	};

	extern template class walked_asset<camo, Camo, ASSET_TYPE_CAMO>;
}
