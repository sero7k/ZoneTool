#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class suit_def : public walked_asset<suit_def, SuitDef, ASSET_TYPE_SUIT>
	{
	public:
		static constexpr auto folder = "suitdef";
		static constexpr auto extension = ".suitdefb";

		template <typename Walk>
		static void walk(Walk walk, SuitDef& asset);
	};

	extern template class walked_asset<suit_def, SuitDef, ASSET_TYPE_SUIT>;
}
