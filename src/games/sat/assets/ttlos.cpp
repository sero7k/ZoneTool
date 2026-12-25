#include <std_include.hpp>
#include "ttlos.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void ttlos::walk(Walk walk, TTLOS& asset)
	{
		walk.array(asset.data, asset.dataSize, 3);
	}

	template class walked_asset<ttlos, TTLOS, ASSET_TYPE_TTLOS>;
}
