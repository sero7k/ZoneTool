#include <std_include.hpp>
#include "proceduralbones.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void procedural_bones::walk(Walk walk, XAnimProceduralBones& asset)
	{
		if (const auto constraints = walk.array(asset.constraints, asset.numConstraints, 7))
		{
			for (auto i = 0u; i < asset.numConstraints; i++)
			{
				auto& constraint = constraints[i];
				if (constraint.type == 5)
				{
					auto& follower = constraint.followerData;
					walk.asset(ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH, follower.graph);
					for (auto& curve : follower.curves)
					{
						walk.array(curve.values, curve.valueCount, 3);
						walk.asset(ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH, curve.graph);
					}
				}
				else if (constraint.type == 0xA)
				{
					walk.array(constraint.unknownA.entries, constraint.unknownA.entryCount, 3);
				}

				walk.asset(ASSET_TYPE_BONETOGGLEPARAMS, constraint.boneToggleParams);
			}
		}

		walk.array(asset.unknown10, asset.unknown10Count, 3);
		walk.array(asset.targetBoneNames, asset.numTargetBones, 7);
		walk.array(asset.unknown30, asset.unknown30Count, 7);
	}

	template <typename Walk>
	void bone_follower_mapping_graph::walk(Walk walk, BoneFollowerMappingGraph& asset)
	{
		walk_keyed_curve(walk, asset.curve);
	}

	template <typename Walk>
	void bone_toggle_params::walk(Walk, BoneToggleParams&)
	{
	}

	template class walked_asset<bone_follower_mapping_graph, BoneFollowerMappingGraph, ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH>;
	template class walked_asset<bone_toggle_params, BoneToggleParams, ASSET_TYPE_BONETOGGLEPARAMS>;
	template class walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>;
}
