#include <std_include.hpp>
#include "mldeformer.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void ml_deformer::walk(Walk walk, MLDeformer& asset)
	{
		if (const auto deformers = walk.array(asset.unknown8, asset.unknown8Count, 7))
		{
			for (auto i = 0u; i < asset.unknown8Count; i++)
			{
				if (const auto deformer = walk.array(deformers[i], 1, 7))
				{
					walk.array(deformer->unknown10, deformer->unknown10Count, 3);
					walk_data_blob(walk, deformer->blob);
				}
			}
		}
	}

	template class walked_asset<ml_deformer, MLDeformer, ASSET_TYPE_MLDEFORMER>;
}
