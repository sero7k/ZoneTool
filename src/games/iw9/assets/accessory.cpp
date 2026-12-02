#include <std_include.hpp>
#include "accessory.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void accessory_def::walk(Walk walk, AccessoryDef& asset)
	{
		walk.script_string(asset.VMAttachBone);
		walk.asset(ASSET_TYPE_GESTURE, asset.interactGesture);
		walk.string(asset.widgetVM);
	}

	template class walked_asset<accessory_def, AccessoryDef, ASSET_TYPE_ACCESSORY>;
}
