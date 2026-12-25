#include <std_include.hpp>
#include "volumetricheightmap.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void volumetric_heightmap::walk(Walk walk, VolumetricHeightmap& asset)
	{
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
	}

	template class walked_asset<volumetric_heightmap, VolumetricHeightmap, ASSET_TYPE_VOLUMETRICHEIGHTMAP>;

	template <typename Walk>
	void volumetric_cloud::walk(Walk walk, VolumetricCloud& asset)
	{
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
	}

	template class walked_asset<volumetric_cloud, VolumetricCloud, ASSET_TYPE_VOLUMETRICCLOUD>;
}
