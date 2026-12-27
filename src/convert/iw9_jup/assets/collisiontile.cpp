#include <std_include.hpp>

#include "../include.hpp"
#include "collisiontile.hpp"
#include "same_layout.hpp"

namespace zonetool::iw9::converter::jup::collisiontile
{
	void dump(CollisionTile* asset)
	{
		namespace target = zonetool::jup;
		static_assert(sizeof(target::VtmSurfaceMapsEntryUnknown30) == sizeof(StaticModelCollisionCompressedInstance));
		static_assert(offsetof(target::VtmSurfaceMapsData, list) == offsetof(CollisionTile, staticModelCollision));
		static_assert(offsetof(target::VtmSurfaceMapsData, unknown50) == offsetof(CollisionTile, havokTileShapeData));
		static_assert(offsetof(target::VtmSurfaceMapsData, unknown68) == offsetof(CollisionTile, unknown68));

		same_layout::dump<target::vtm_surface_maps_data, target::VtmSurfaceMapsData>(asset, target::ASSET_TYPE_VTM_SURFACEMAPSDATA);
	}

	void dump_map_tile(const XHash& world_name)
	{
		zonetool::jup::CollisionTile converted{};
		converted.name.value = world_name.value;

		zonetool::jup::collision_tile::dump(&converted);
		add_csv_row(zonetool::jup::type_to_string(zonetool::jup::ASSET_TYPE_COLLISION_TILE), zonetool::jup::get_asset_name(zonetool::jup::ASSET_TYPE_COLLISION_TILE, &converted));
	}
}
