#include <std_include.hpp>
#include "vtmsurfacemapsdata.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void vtm_surface_maps_data::walk(Walk walk, VtmSurfaceMapsData& asset)
	{
		walk.string(asset.unknown28);
		if (const auto list = walk.array(asset.list, 1, 7))
		{
			if (const auto entries = walk.array(list->entries, list->entryCount, 7))
			{
				for (auto i = 0u; i < list->entryCount; i++)
				{
					walk.asset(ASSET_TYPE_PHYSICSASSET, entries[i].physicsAsset);
					walk.asset(ASSET_TYPE_XMODEL_DETAIL_COLLISION, entries[i].detailCollision);
					walk.array(entries[i].unknown30, entries[i].unknown30Count, 3);
				}
			}
		}

		walk.array(asset.unknown50, asset.unknown50Size, 15);
		walk.array(asset.unknown58, 1, 0);
		walk.array(asset.unknown68, asset.unknown68Size, 15);
		walk.array(asset.unknown70, 1, 0);
	}

	template class walked_asset<vtm_surface_maps_data, VtmSurfaceMapsData, ASSET_TYPE_VTM_SURFACEMAPSDATA>;
}
