#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class accessory_def : public walked_asset<accessory_def, AccessoryDef, ASSET_TYPE_ACCESSORY>
	{
	public:
		static constexpr auto folder = "accessorydef";
		static constexpr auto extension = ".accessorydefb";

		template <typename Walk>
		static void walk(Walk walk, AccessoryDef& asset);
	};

	extern template class walked_asset<accessory_def, AccessoryDef, ASSET_TYPE_ACCESSORY>;
}
