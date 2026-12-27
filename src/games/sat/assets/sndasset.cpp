#include <std_include.hpp>
#include "sndasset.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void snd_asset::walk(Walk walk, SndAsset& asset)
	{
		if ((asset.flags & 0x30) >= 0x10)
		{
			walk.shared_array(asset.streamed.data, asset.streamed.size, 0);

			if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
			{
				xpak::add_build_entry(asset.streamed.key);
			}
		}
		else
		{
			walk_snd_asset_data(walk, asset.data);
		}
	}

	template <typename Walk>
	void gfx_umbra_tome::walk(Walk walk, GfxUmbraTome& asset)
	{
		walk_snd_asset_data(walk, asset.data);
	}

	template class walked_asset<gfx_umbra_tome, GfxUmbraTome, ASSET_TYPE_GFXUMBRATOME>;
	template class walked_asset<snd_asset, SndAsset, ASSET_TYPE_SNDASSET>;
}
