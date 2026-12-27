#include <std_include.hpp>
#include "mldeformerbinding.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void ml_deformer_binding::walk(Walk walk, MLDeformerBinding& asset)
	{
		walk.asset(ASSET_TYPE_MLDEFORMER, asset.deformer);
		walk.array(asset.unknown18, asset.unknown18Count, 3);
		if (const auto entries = walk.array(asset.unknown20, asset.unknown20Count, 7))
		{
			for (auto i = 0u; i < asset.unknown20Count; i++)
			{
				walk.array(entries[i], 1, 3);
			}
		}

		walk_data_blob(walk, asset.blob);
		walk.array(asset.unknown50, asset.unknown50Count, 1);
		walk.array(asset.unknown58, asset.unknown58Count, 7);
		walk.array(asset.unknown60, asset.unknown60Count, 7);
	}

	template class walked_asset<ml_deformer_binding, MLDeformerBinding, ASSET_TYPE_MLDEFORMERBINDING>;
}
