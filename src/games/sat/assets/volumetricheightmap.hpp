#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class volumetric_heightmap : public walked_asset<volumetric_heightmap, VolumetricHeightmap, ASSET_TYPE_VOLUMETRICHEIGHTMAP>
	{
	public:
		static constexpr auto folder = "volumetricheightmap";
		static constexpr auto extension = ".volumetricheightmapb";

		template <typename Walk>
		static void walk(Walk walk, VolumetricHeightmap& asset);
	};

	class volumetric_cloud : public walked_asset<volumetric_cloud, VolumetricCloud, ASSET_TYPE_VOLUMETRICCLOUD>
	{
	public:
		static constexpr auto folder = "volumetriccloud";
		static constexpr auto extension = ".volumetriccloudb";

		template <typename Walk>
		static void walk(Walk walk, VolumetricCloud& asset);
	};

	extern template class walked_asset<volumetric_heightmap, VolumetricHeightmap, ASSET_TYPE_VOLUMETRICHEIGHTMAP>;
	extern template class walked_asset<volumetric_cloud, VolumetricCloud, ASSET_TYPE_VOLUMETRICCLOUD>;
}
