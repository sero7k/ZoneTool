#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class vtm_surface_maps_data : public walked_asset<vtm_surface_maps_data, VtmSurfaceMapsData, ASSET_TYPE_VTM_SURFACEMAPSDATA>
	{
	public:
		static constexpr auto folder = "vtm_surfacemapsdata";
		static constexpr auto extension = ".vtmsurfacemapsdatab";

		template <typename Walk>
		static void walk(Walk walk, VtmSurfaceMapsData& asset);
	};

	extern template class walked_asset<vtm_surface_maps_data, VtmSurfaceMapsData, ASSET_TYPE_VTM_SURFACEMAPSDATA>;
}
