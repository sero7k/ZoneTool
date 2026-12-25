#include <std_include.hpp>
#include "camera.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void camera_def::walk(Walk walk, CameraDef& asset)
	{
		walk_keyed_curve(walk, asset.unknown40); // sub_2863F20
		walk_keyed_curve(walk, asset.unknown58);
		walk_keyed_curve(walk, asset.unknown8);
	}

	template class walked_asset<camera_def, CameraDef, ASSET_TYPE_CAMERA>;
}
