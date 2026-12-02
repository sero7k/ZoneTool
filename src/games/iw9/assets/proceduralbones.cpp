#include <std_include.hpp>
#include "proceduralbones.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void procedural_bones::walk(Walk walk, XAnimProceduralBones& asset)
	{
		walk.array(asset.constraints, asset.numConstraints, 3);
		walk.array(asset.unknown10, asset.unknown10Count, 3);
		walk.array(asset.targetBoneNames, asset.numTargetBones, 3);
	}

	template class walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>;
}
