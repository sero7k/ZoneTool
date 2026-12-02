#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class hud_outline : public walked_asset<hud_outline, HudOutlineDef, ASSET_TYPE_HUDOUTLINE>
	{
	public:
		static constexpr auto folder = "hudoutline";
		static constexpr auto extension = ".hudoutlineb";

		template <typename Walk>
		static void walk(Walk walk, HudOutlineDef& asset);
	};

	extern template class walked_asset<hud_outline, HudOutlineDef, ASSET_TYPE_HUDOUTLINE>;
}
