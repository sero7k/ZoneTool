#include <std_include.hpp>
#include "sndasset.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void snd_asset::walk(Walk walk, SndAsset& asset)
	{
		if ((asset.flags & 0x18) >= 8)
		{
			walk.keyed(asset.streamed.data, asset.streamed.size, 0); // sub_28A65A0

			if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
			{
				std::uint64_t key{};
				std::memcpy(&key, asset.streamed.unknown0, sizeof(key));
				xpak::add_build_entry(key);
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
