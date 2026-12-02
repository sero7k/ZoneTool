#include <std_include.hpp>
#include "decalvolumemask.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void decal_volume_mask::walk(Walk walk, GfxDecalVolumeMask& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.blendMap);
	}

	template class walked_asset<decal_volume_mask, GfxDecalVolumeMask, ASSET_TYPE_DECAL_VOLUME_MASK>;
}
