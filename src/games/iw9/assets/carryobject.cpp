#include <std_include.hpp>
#include "carryobject.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void carry_object::walk(Walk walk, CarryObjectDef& asset)
	{
		walk.asset(ASSET_TYPE_XMODEL, asset.carryViewModel);
		walk.asset(ASSET_TYPE_XMODEL, asset.carryWorldModel);
		walk.asset(ASSET_TYPE_GESTURE, asset.gesture);
		walk.script_string(asset.attachTag);
	}

	template class walked_asset<carry_object, CarryObjectDef, ASSET_TYPE_CARRY_OBJECT>;
}
