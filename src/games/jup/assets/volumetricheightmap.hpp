#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class volumetric_heightmap : public walked_asset<volumetric_heightmap, VolumetricHeightmap, ASSET_TYPE_VOLUMETRICHEIGHTMAP>
	{
	public:
		static constexpr auto folder = "volumetricheightmap";
		static constexpr auto extension = ".volumetricheightmapb";

		template <typename Walk>
		static void walk(Walk walk, VolumetricHeightmap& asset);
	};

	extern template class walked_asset<volumetric_heightmap, VolumetricHeightmap, ASSET_TYPE_VOLUMETRICHEIGHTMAP>;
}
