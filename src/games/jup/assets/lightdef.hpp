#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class light_def : public walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>
	{
	public:
		static constexpr auto folder = "lightdef";
		static constexpr auto extension = ".lightdefb";

		template <typename Walk>
		static void walk(Walk walk, GfxLightDef& asset);
	};

	class ies_profile : public walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>
	{
	public:
		static constexpr auto folder = "iesprofile";
		static constexpr auto extension = ".iesprofileb";

		template <typename Walk>
		static void walk(Walk walk, GfxLightIesProfile& asset);
	};

	extern template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
	extern template class walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>;
}
