#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class cinematic_motion : public walked_asset<cinematic_motion, CinematicMotionDef, ASSET_TYPE_CINEMATIC_MOTION>
	{
	public:
		static constexpr auto folder = "cinematicmotion";
		static constexpr auto extension = ".cinematicmotionb";

		template <typename Walk>
		static void walk(Walk walk, CinematicMotionDef& asset);
	};

	class moving_platform : public walked_asset<moving_platform, MovingPlatform, ASSET_TYPE_MOVINGPLATFORM>
	{
	public:
		static constexpr auto folder = "movingplatform";
		static constexpr auto extension = ".movingplatformb";

		template <typename Walk>
		static void walk(Walk walk, MovingPlatform& asset);
	};

	extern template class walked_asset<cinematic_motion, CinematicMotionDef, ASSET_TYPE_CINEMATIC_MOTION>;
	extern template class walked_asset<moving_platform, MovingPlatform, ASSET_TYPE_MOVINGPLATFORM>;
}
