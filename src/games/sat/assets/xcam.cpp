#include <std_include.hpp>
#include "xcam.hpp"

namespace zonetool::sat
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

		walk_typed_notifies(walk, asset.notify, asset.notifyCount);
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.cinematicMotion);
	}

	template <typename Walk>
	void execution_def::walk(Walk walk, ExecutionDef& asset)
	{
		for (auto& execution : asset.unknown18)
		{
			walk.asset(ASSET_TYPE_EXECUTION, execution);
		}

		for (auto& victim : asset.victims)
		{
			walk.asset(ASSET_TYPE_XCAM, victim.xcam);
			walk.asset(ASSET_TYPE_XANIMPARTS, victim.unknown8);
			for (auto& anim : victim.unknown10)
			{
				walk.asset(ASSET_TYPE_XANIMPARTS, anim);
			}

			walk.asset(ASSET_TYPE_GESTURE, victim.unknown28);
			walk.asset(ASSET_TYPE_XANIMPARTS, victim.unknown30);
			walk.asset(ASSET_TYPE_GESTURE, victim.unknown38);
		}
	}

	template class walked_asset<xcam, XCam, ASSET_TYPE_XCAM>;
	template class walked_asset<execution_def, ExecutionDef, ASSET_TYPE_EXECUTION>;
}
