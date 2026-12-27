#include <std_include.hpp>
#include "navmesh.hpp"

namespace zonetool::t10::converter::sat::navmesh
{
	void dump(NavMeshData* asset)
	{
		target::NavMeshData converted{};
		copy_field(converted, *asset);
		converted.version = 28;
		dump_target<target::nav_mesh>(target::ASSET_TYPE_NAVMESH, &converted);
	}
}
