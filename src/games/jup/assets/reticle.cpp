#include <std_include.hpp>
#include "reticle.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void reticle_def::walk(Walk walk, ReticleDef& asset)
	{
		walk.string(asset.widgetName);
		walk.string(asset.secondaryWidgetName);
		if (const auto list = walk.array(asset.images, 1, 7))
		{
			walk_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
		}

		walk.string(asset.unknown48);
	}

	template class walked_asset<reticle_def, ReticleDef, ASSET_TYPE_RETICLE>;
}
