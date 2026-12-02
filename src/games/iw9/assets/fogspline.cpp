#include <std_include.hpp>
#include "fogspline.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void fog_spline::walk(Walk walk, GfxFogSpline& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<fog_spline, GfxFogSpline, ASSET_TYPE_FOG_SPLINE>;
}
