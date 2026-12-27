#pragma once
#include "../t10.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void walk_snd_asset_data(Walk& walk, SndAssetData& data)
	{
		const auto resident = (data.flags & 0x80000000) != 0;
		walk.keyed(data.data, resident ? data.size : 0, 127); // sub_28ABCF0

		if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
		{
			if (!resident)
			{
				const auto key = data.size | (static_cast<std::uint64_t>(data.flags) << 32);
				xpak::add_build_entry(key);
			}
		}
	}

	template <typename Walk>
	void walk_snd_stream_assets(Walk& walk, SndStreamAssets& assets)
	{
		if (const auto entries = walk.array(assets.assets, assets.assetCount, 7))
		{
			for (auto i = 0u; i < assets.assetCount; i++)
			{
				walk_snd_asset_data(walk, entries[i]);
			}
		}
		walk.array(assets.unknown8, assets.assetCount, 3);
		walk.array(assets.unknown18, assets.unknown18Count * 2, 3);
	}

	inline void read_snd_asset_data(zone_reader& reader, SndAssetData& data)
	{
		read_walk walk{reader};
		walk_snd_asset_data(walk, data);
	}

	inline void read_snd_stream_assets(zone_reader& reader, SndStreamAssets& assets)
	{
		read_walk walk{reader};
		walk_snd_stream_assets(walk, assets);
	}

	class gfx_umbra_tome : public walked_asset<gfx_umbra_tome, GfxUmbraTome, ASSET_TYPE_GFXUMBRATOME>
	{
	public:
		static constexpr auto folder = "gfxumbratome";
		static constexpr auto extension = ".gfxumbratomeb";

		template <typename Walk>
		static void walk(Walk walk, GfxUmbraTome& asset);
	};

	class snd_asset : public walked_asset<snd_asset, SndAsset, ASSET_TYPE_SNDASSET>
	{
	public:
		static constexpr auto folder = "sndasset";
		static constexpr auto extension = ".sndassetb";

		template <typename Walk>
		static void walk(Walk walk, SndAsset& asset);
	};

	extern template class walked_asset<gfx_umbra_tome, GfxUmbraTome, ASSET_TYPE_GFXUMBRATOME>;
	extern template class walked_asset<snd_asset, SndAsset, ASSET_TYPE_SNDASSET>;
}
