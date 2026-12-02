#include <std_include.hpp>
#include "cinematicmotion.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_shake(Walk& walk, CinematicShakeDef& shake)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, shake.moveSpeedModifiers.nonLinearMap);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, shake.viewSpeedModifiers.nonLinearMap);
		}
	}

	template <typename Walk>
	void cinematic_motion::walk(Walk walk, CinematicMotionDef& asset)
	{
		walk_shake(walk, asset.camera_shake_rotation);
		walk_shake(walk, asset.camera_shake_translation);
	}

	template <typename Walk>
	void moving_platform::walk(Walk walk, MovingPlatform& asset)
	{
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.motion);
	}

	template class walked_asset<cinematic_motion, CinematicMotionDef, ASSET_TYPE_CINEMATIC_MOTION>;
	template class walked_asset<moving_platform, MovingPlatform, ASSET_TYPE_MOVINGPLATFORM>;
}
