#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class decal_volume_material : public walked_asset<decal_volume_material, GfxDecalVolumeMaterial, ASSET_TYPE_DECAL_VOLUME_MATERIAL>
	{
	public:
		static constexpr auto folder = "decalvolumematerial";
		static constexpr auto extension = ".decalvolumematerialb";

		template <typename Walk>
		static void walk(Walk walk, GfxDecalVolumeMaterial& asset);
	};

	extern template class walked_asset<decal_volume_material, GfxDecalVolumeMaterial, ASSET_TYPE_DECAL_VOLUME_MATERIAL>;
}
