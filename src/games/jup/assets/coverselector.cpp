#include <std_include.hpp>
#include "coverselector.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void cover_selector::walk(Walk, CoverSelector&)
	{
	}

	template class walked_asset<cover_selector, CoverSelector, ASSET_TYPE_COVER_SELECTOR>;
}
