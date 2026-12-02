#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class loc_dmg_table : public walked_asset<loc_dmg_table, LocDmgTable, ASSET_TYPE_LOC_DMG_TABLE>
	{
	public:
		static constexpr auto folder = "locdmgtable";
		static constexpr auto extension = ".locdmgtableb";

		template <typename Walk>
		static void walk(Walk walk, LocDmgTable& asset);
	};

	extern template class walked_asset<loc_dmg_table, LocDmgTable, ASSET_TYPE_LOC_DMG_TABLE>;
}
