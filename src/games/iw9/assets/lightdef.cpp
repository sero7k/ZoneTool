#include <std_include.hpp>
#include "lightdef.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void light_def::walk(Walk walk, GfxLightDef& asset)
	{
		walk.string(asset.iesProfile);
	}

	template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
}
