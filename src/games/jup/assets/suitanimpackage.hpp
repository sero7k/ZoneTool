#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class suit_anim_package : public walked_asset<suit_anim_package, SuitAnimPackage, ASSET_TYPE_SUITANIMPACKAGE>
	{
	public:
		static constexpr auto folder = "suitanimpackage";
		static constexpr auto extension = ".suitanimpackageb";

		template <typename Walk>
		static void walk(Walk walk, SuitAnimPackage& asset);
	};

	extern template class walked_asset<suit_anim_package, SuitAnimPackage, ASSET_TYPE_SUITANIMPACKAGE>;
}
