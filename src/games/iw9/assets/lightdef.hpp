#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class light_def : public walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>
	{
	public:
		static constexpr auto folder = "lightdef";
		static constexpr auto extension = ".lightdefb";

		template <typename Walk>
		static void walk(Walk walk, GfxLightDef& asset);
	};

	extern template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
}
