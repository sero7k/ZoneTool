#include <std_include.hpp>
#include "proceduralbones.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void procedural_bones::walk(Walk walk, XAnimProceduralBones& asset)
	{
		if (const auto constraints = walk.array(asset.constraints, asset.numConstraints, 7))
		{
			for (auto i = 0u; i < asset.numConstraints; i++)
			{
				if (constraints[i].type != 5)
				{
					continue;
				}

				for (auto& curve : constraints[i].data.curves)
				{
					walk.array(curve.values, curve.valueCount, 3);
				}
			}
		}

		walk.array(asset.unknown10, asset.unknown10Count, 3);
		walk.array(asset.targetBoneNames, asset.numTargetBones, 3);
		walk.array(asset.unknown30, asset.unknown30Count, 3);
	}

	template class walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>;
}
