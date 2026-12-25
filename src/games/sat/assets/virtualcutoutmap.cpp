#include <std_include.hpp>
#include "virtualcutoutmap.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void virtual_cutout_map::walk(Walk walk, VirtualCutoutMap& asset)
	{
		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(asset.unknown20, asset.unknown20Count, 3);
		walk.array(asset.unknown30, asset.unknown30Count, 3);
		walk.pop_stream();
	}

	template class walked_asset<virtual_cutout_map, VirtualCutoutMap, ASSET_TYPE_VIRTUALCUTOUTMAP>;
}
