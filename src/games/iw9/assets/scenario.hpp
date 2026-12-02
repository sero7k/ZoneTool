#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class scenario : public walked_asset<scenario, Scenario, ASSET_TYPE_SCENARIO>
	{
	public:
		static constexpr auto folder = "scenario";
		static constexpr auto extension = ".scenariob";

		template <typename Walk>
		static void walk(Walk walk, Scenario& asset);
	};

	extern template class walked_asset<scenario, Scenario, ASSET_TYPE_SCENARIO>;
}
