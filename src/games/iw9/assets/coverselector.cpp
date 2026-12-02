#include <std_include.hpp>
#include "coverselector.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void cover_selector::walk(Walk walk, CoverSelector& asset)
	{
		walk.script_string(asset.scrName);
	}

	template class walked_asset<cover_selector, CoverSelector, ASSET_TYPE_COVER_SELECTOR>;
}
