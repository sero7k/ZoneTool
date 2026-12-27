#include <std_include.hpp>
#include "spatialcinematics.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void spatial_cinematics::walk(Walk walk, SpatialCinematics& asset)
	{
		if (const auto data = walk.array(asset.unknown8, 1, 7))
		{
			walk.shared_array(data->unknown0, data->unknown0Size, 63);
			walk.array(data->unknown8, data->unknown8Count, 3);
		}

		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.asset(ASSET_TYPE_MOVIE, entries[i].movie);
			}
		}
	}

	template class walked_asset<spatial_cinematics, SpatialCinematics, ASSET_TYPE_SPATIALCINEMATICS>;
}
