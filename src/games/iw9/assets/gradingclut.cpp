#include <std_include.hpp>
#include "gradingclut.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void grading_clut::walk(Walk walk, GfxGradingClut& asset)
	{
		walk.asset(ASSET_TYPE_IMAGE, asset.hdrClutImage);
	}

	template class walked_asset<grading_clut, GfxGradingClut, ASSET_TYPE_GRADING_CLUT>;
}
