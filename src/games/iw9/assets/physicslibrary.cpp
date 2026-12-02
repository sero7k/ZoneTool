#include <std_include.hpp>
#include "physicslibrary.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void physics_library::walk(Walk walk, PhysicsLibrary& asset)
	{
		walk.array(asset.havokData, asset.havokDataSize, 15);
	}

	template class walked_asset<physics_library, PhysicsLibrary, ASSET_TYPE_PHYSICSLIBRARY>;
}
