#pragma once
#include "../jup.hpp"
#include "sndasset.hpp"

namespace zonetool::jup
{
	class com_world : public walked_asset<com_world, ComWorld, ASSET_TYPE_COMWORLD>
	{
	public:
		static constexpr auto folder = "comworld";
		static constexpr auto extension = ".comworldb";

		template <typename Walk>
		static void walk(Walk walk, ComWorld& asset);
	};

	class vhm_data : public walked_asset<vhm_data, VHMData, ASSET_TYPE_VHMDATA>
	{
	public:
		static constexpr auto folder = "vhmdata";
		static constexpr auto extension = ".vhmdatab";

		template <typename Walk>
		static void walk(Walk walk, VHMData& asset);
	};

	extern template class walked_asset<com_world, ComWorld, ASSET_TYPE_COMWORLD>;
	extern template class walked_asset<vhm_data, VHMData, ASSET_TYPE_VHMDATA>;
}
