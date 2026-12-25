#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class ik_parameters : public walked_asset<ik_parameters, IKParameters, ASSET_TYPE_IKPARAMETERS>
	{
	public:
		static constexpr auto folder = "ikparameters";
		static constexpr auto extension = ".ikparametersb";

		template <typename Walk>
		static void walk(Walk walk, IKParameters& asset);
	};

	extern template class walked_asset<ik_parameters, IKParameters, ASSET_TYPE_IKPARAMETERS>;
}
