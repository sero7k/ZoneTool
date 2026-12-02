#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class decal_volume_mask : public walked_asset<decal_volume_mask, GfxDecalVolumeMask, ASSET_TYPE_DECAL_VOLUME_MASK>
	{
	public:
		static constexpr auto folder = "decalvolumemask";
		static constexpr auto extension = ".decalvolumemaskb";

		template <typename Walk>
		static void walk(Walk walk, GfxDecalVolumeMask& asset);
	};

	extern template class walked_asset<decal_volume_mask, GfxDecalVolumeMask, ASSET_TYPE_DECAL_VOLUME_MASK>;
}
