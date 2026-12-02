#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class weapon_anim_package : public walked_asset<weapon_anim_package, WeaponAnimPackage, ASSET_TYPE_ANIM_PACKAGE>
	{
	public:
		static constexpr auto folder = "animpkg";
		static constexpr auto extension = ".animpkgb";

		template <typename Walk>
		static void walk(Walk walk, WeaponAnimPackage& asset);
	};

	extern template class walked_asset<weapon_anim_package, WeaponAnimPackage, ASSET_TYPE_ANIM_PACKAGE>;
}
