#include <std_include.hpp>
#include "ttlos.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void ttlos::walk(Walk walk, TTLOS& asset)
	{
		walk.array(asset.data, asset.dataSize + 1, 0);
	}

	template class walked_asset<ttlos, TTLOS, ASSET_TYPE_TTLOS>;
}
