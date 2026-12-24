#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class virtual_cutout_map : public walked_asset<virtual_cutout_map, VirtualCutoutMap, ASSET_TYPE_VIRTUALCUTOUTMAP>
	{
	public:
		static constexpr auto folder = "virtualcutoutmap";
		static constexpr auto extension = ".virtualcutoutmapb";

		template <typename Walk>
		static void walk(Walk walk, VirtualCutoutMap& asset);
	};

	extern template class walked_asset<virtual_cutout_map, VirtualCutoutMap, ASSET_TYPE_VIRTUALCUTOUTMAP>;
}
