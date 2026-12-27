#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class spatial_cinematics : public walked_asset<spatial_cinematics, SpatialCinematics, ASSET_TYPE_SPATIALCINEMATICS>
	{
	public:
		static constexpr auto folder = "spatialcinematics";
		static constexpr auto extension = ".spatialcinematicsb";

		template <typename Walk>
		static void walk(Walk walk, SpatialCinematics& asset);
	};

	extern template class walked_asset<spatial_cinematics, SpatialCinematics, ASSET_TYPE_SPATIALCINEMATICS>;
}
