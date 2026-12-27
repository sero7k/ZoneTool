#include <std_include.hpp>

#include "../include.hpp"
#include "navmesh.hpp"

namespace zonetool::iw9::converter::jup::navmesh
{
	void dump(NavMeshData* asset)
	{
		namespace target = zonetool::jup;
		static_assert(offsetof(target::NavMeshData, miscData) == offsetof(NavMeshData, miscData));
		static_assert(offsetof(target::NavMeshData, unknownA8Count) == offsetof(NavMeshData, unknownA8));

		target::NavMeshData converted{};
		std::memcpy(&converted, asset, offsetof(NavMeshData, unknownA8));
		converted.version = 23;
		target::nav_mesh::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_NAVMESH), target::get_asset_name(target::ASSET_TYPE_NAVMESH, &converted));
	}
}
