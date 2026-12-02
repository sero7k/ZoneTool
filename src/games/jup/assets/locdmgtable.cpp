#include <std_include.hpp>
#include "locdmgtable.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void loc_dmg_table::walk(Walk, LocDmgTable&)
	{
	}

	template class walked_asset<loc_dmg_table, LocDmgTable, ASSET_TYPE_LOC_DMG_TABLE>;
}
