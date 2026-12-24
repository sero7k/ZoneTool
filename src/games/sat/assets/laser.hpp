#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class laser_def : public walked_asset<laser_def, LaserDef, ASSET_TYPE_LASER>
	{
	public:
		static constexpr auto folder = "laser";
		static constexpr auto extension = ".laserb";

		template <typename Walk>
		static void walk(Walk walk, LaserDef& asset);
	};

	extern template class walked_asset<laser_def, LaserDef, ASSET_TYPE_LASER>;
}
