#include <std_include.hpp>
#include "camera.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void camera_def::walk(Walk walk, CameraDef& asset)
	{
		auto& list = asset.unknown128;
		if (const auto entries = walk.array(list.entries, list.entryCount, 7))
		{
			for (auto i = 0u; i < list.entryCount; i++)
			{
				walk.array(entries[i].values, entries[i].valueCount, 3);
				walk.array(entries[i].data, entries[i].dataSize, 0);
			}
		}
	}

	template class walked_asset<camera_def, CameraDef, ASSET_TYPE_CAMERA>;
}
