#include <std_include.hpp>

#include "../include.hpp"
#include "navmesh.hpp"

namespace zonetool::iw8::converter::iw9::navmesh
{
	zonetool::iw9::NavMeshData* convert(NavMeshData* asset, utils::memory::allocator& allocator)
	{
		static_assert(offsetof(zonetool::iw9::NavMeshData, miscData) == offsetof(NavMeshData, miscData));
		static_assert(sizeof(zonetool::iw9::nav_misc_s) == sizeof(nav_misc_s));

		const auto converted = allocator.allocate<zonetool::iw9::NavMeshData>();
		std::memcpy(converted, asset, sizeof(NavMeshData));
		converted->name = zonetool::iw9::xhash_named(map_name(asset->name));
		return converted;
	}

	void dump(NavMeshData* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::nav_mesh::dump(converted);
		add_csv_row("navmesh", map_name(asset->name));
	}
}
