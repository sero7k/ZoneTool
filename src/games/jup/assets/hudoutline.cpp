#include <std_include.hpp>
#include "hudoutline.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void hud_outline::walk(Walk, HudOutlineDef&)
	{
	}

	template class walked_asset<hud_outline, HudOutlineDef, ASSET_TYPE_HUDOUTLINE>;
}
