#include <std_include.hpp>
#include "xcam.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void xcam::walk(Walk walk, XCam& asset)
	{
		walk.string(asset.parent_scene);
		if (const auto target = walk.array(asset.targetModelBoneRoots, 1, 7))
		{
			walk.string(target->name);
			walk.array(target->animationFrames, target->frames, 3);
		}

		if (const auto cameras = walk.array(asset.cameras, asset.cameraCount, 7))
		{
			for (auto i = 0; i < asset.cameraCount; i++)
			{
				walk.string(cameras[i].name);
				walk.array(cameras[i].animationFrames, cameras[i].frames, 3);
			}
		}

		walk.array(asset.cameraSwitchParams, asset.frames, 3);
		if (const auto names = walk.array(asset.frameNames, asset.frameNameCount, 7))
		{
			for (auto i = 0; i < asset.frameNameCount; i++)
			{
				walk.string(names[i].frameName);
			}
		}

		if (const auto notifies = walk.array(asset.notify, asset.notifyCount, 7))
		{
			for (auto i = 0u; i < asset.notifyCount; i++)
			{
				walk_xanim_notify(walk, notifies[i]);
			}
		}
	}

	template <typename Walk>
	void execution_def::walk(Walk walk, ExecutionDef& asset)
	{
		walk.asset(ASSET_TYPE_XCAM, asset.xcamVictimStand);
		walk.asset(ASSET_TYPE_XCAM, asset.xcamVictimProne);
		walk.asset(ASSET_TYPE_XCAM, asset.xcamVictimLastStand);
		walk.asset(ASSET_TYPE_EXECUTION, asset.unknown68);
		walk.asset(ASSET_TYPE_EXECUTION, asset.unknown70);
		walk.asset(ASSET_TYPE_EXECUTION, asset.unknown78);
	}

	template class walked_asset<xcam, XCam, ASSET_TYPE_XCAM>;
	template class walked_asset<execution_def, ExecutionDef, ASSET_TYPE_EXECUTION>;
}
