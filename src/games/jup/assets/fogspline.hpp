#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class fog_spline : public walked_asset<fog_spline, GfxFogSpline, ASSET_TYPE_FOG_SPLINE>
	{
	public:
		static constexpr auto folder = "fogspline";
		static constexpr auto extension = ".fogsplineb";

		template <typename Walk>
		static void walk(Walk walk, GfxFogSpline& asset);
	};

	extern template class walked_asset<fog_spline, GfxFogSpline, ASSET_TYPE_FOG_SPLINE>;
}
