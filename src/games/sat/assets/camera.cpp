#include <std_include.hpp>
#include "camera.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void camera_def::walk(Walk walk, CameraDef& asset)
	{
		walk_keyed_curve(walk, asset.unknown40);
		walk_keyed_curve(walk, asset.unknown58);
		walk_keyed_curve(walk, asset.unknown8);
		walk_keyed_curve(walk, asset.unknown260);
		walk_keyed_curve(walk, asset.unknown310);
	}

	template class walked_asset<camera_def, CameraDef, ASSET_TYPE_CAMERA>;
}
