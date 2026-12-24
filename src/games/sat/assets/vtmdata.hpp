#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class vtm_data : public walked_asset<vtm_data, VtmData, ASSET_TYPE_VTMDATA>
	{
	public:
		static constexpr auto folder = "vtmdata";
		static constexpr auto extension = ".vtmdatab";

		template <typename Walk>
		static void walk(Walk walk, VtmData& asset);
	};

	extern template class walked_asset<vtm_data, VtmData, ASSET_TYPE_VTMDATA>;
}
