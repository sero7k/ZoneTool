#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class aimarkup_generated : public walked_asset<aimarkup_generated, AIMarkupGenerated, ASSET_TYPE_AIMARKUP_GENERATED>
	{
	public:
		static constexpr auto folder = "aimarkup_generated";
		static constexpr auto extension = ".aimarkupgeneratedb";

		template <typename Walk>
		static void walk(Walk walk, AIMarkupGenerated& asset);
	};

	extern template class walked_asset<aimarkup_generated, AIMarkupGenerated, ASSET_TYPE_AIMARKUP_GENERATED>;
}
