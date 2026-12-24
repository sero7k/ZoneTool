#include <std_include.hpp>
#include "reticle.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void reticle_def::walk(Walk walk, ReticleDef& asset)
	{
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.bundle);
		walk.string(asset.widgetName);
		walk.string(asset.secondaryWidgetName);
		for (auto& reference : asset.unknown50)
		{
			walk.asset(ASSET_TYPE_IMAGE, reference);
		}
		if (const auto list = walk.array(asset.images, 1, 7))
		{
			walk_shared_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
		}
		walk.string(asset.unknown20);
		for (auto& reference : asset.unknown68)
		{
			walk.asset(ASSET_TYPE_PBGPOSTFXBUNDLENVT, reference);
		}
		walk.string(asset.unknown80);
	}

	template class walked_asset<reticle_def, ReticleDef, ASSET_TYPE_RETICLE>;
}
