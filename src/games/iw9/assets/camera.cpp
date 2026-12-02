#include <std_include.hpp>
#include "camera.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void camera_def::walk(Walk, CameraDef&)
	{
	}

	template class walked_asset<camera_def, CameraDef, ASSET_TYPE_CAMERA>;
}
