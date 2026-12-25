#include <std_include.hpp>
#include "sndasset.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void snd_asset::walk(Walk walk, SndAsset& asset)
	{
		walk_snd_asset_data(walk, asset.data);
		walk.array(asset.unknown28, asset.unknown28Size, 0);

		if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
		{
			if (asset.loadType == SND_LOAD_TYPE_STREAMED)
			{
				xpak::add_build_entry(*reinterpret_cast<const std::uint64_t*>(asset.unknown18));
			}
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
