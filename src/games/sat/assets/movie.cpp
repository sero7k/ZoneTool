#include <std_include.hpp>
#include "movie.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void movie::walk(Walk walk, Movie& asset)
	{
		walk.string(asset.unknown8);

		for (auto& unknown10 : asset.unknown10)
		{
			if (const auto entry = walk.array(unknown10.unknown8, 1, 7))
			{
				if (const auto keys = walk.array(entry->values, entry->valueCount, 7))
				{
					if constexpr (std::is_same_v<Walk, depend_walk>)
					{
						std::for_each_n(keys, entry->valueCount, xpak::add_build_entry);
					}
				}
			}

			walk.string(unknown10.unknown10);
		}

		walk.asset(ASSET_TYPE_IMAGE, asset.image);

		if (const auto entries = walk.array(asset.unknown90, asset.unknown90Count, 7))
		{
			for (auto i = 0u; i < asset.unknown90Count; i++)
			{
				walk.asset(ASSET_TYPE_MOVIE, entries[i].movie);
			}
		}

		if (const auto entries = walk.array(asset.unknownA0, asset.unknownA0Count, 7))
		{
			for (auto i = 0u; i < asset.unknownA0Count; i++)
			{
				if (entries[i].type == 1)
				{
					walk.string(entries[i].string);
				}
			}
		}
	}

	template class walked_asset<movie, Movie, ASSET_TYPE_MOVIE>;
}
