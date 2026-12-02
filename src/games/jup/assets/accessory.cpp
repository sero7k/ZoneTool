#include <std_include.hpp>
#include "accessory.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void accessory_def::walk(Walk walk, AccessoryDef& asset)
	{
		walk.asset(ASSET_TYPE_GESTURE, asset.interactGesture);
		walk.string(asset.widgetVM);
	}

	template class walked_asset<accessory_def, AccessoryDef, ASSET_TYPE_ACCESSORY>;
}
