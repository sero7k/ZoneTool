#include <std_include.hpp>
#include "decalvolumematerial.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void decal_volume_material::walk(Walk walk, GfxDecalVolumeMaterial& asset)
	{
		for (auto& channel : asset.channels)
		{
			walk.asset(ASSET_TYPE_IMAGE, channel);
		}
	}

	template class walked_asset<decal_volume_material, GfxDecalVolumeMaterial, ASSET_TYPE_DECAL_VOLUME_MATERIAL>;
}
