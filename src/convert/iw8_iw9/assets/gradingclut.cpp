#include <std_include.hpp>

#include "../include.hpp"
#include "gradingclut.hpp"

namespace zonetool::iw8::converter::iw9::gradingclut
{
	zonetool::iw9::GfxGradingClut* convert(GfxGradingClut* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::GfxGradingClut>();
		converted->name = zonetool::iw9::xhash_named(asset->name);
		converted->inputColorimetry = static_cast<zonetool::iw9::GfxHdrGradingClutInputColorimetry>(asset->inputColorimetry);
		converted->outputColorimetry = static_cast<zonetool::iw9::GfxHdrGradingClutOutputColorimetry>(asset->outputColorimetry);
		converted->clutSize = asset->clutSize;
		if (asset->hdrClutImage)
		{
			converted->hdrClutImage = allocator.allocate<zonetool::iw9::GfxImage>();
			converted->hdrClutImage->name = zonetool::iw9::xhash_named(asset->hdrClutImage->name);
		}

		return converted;
	}

	void dump(GfxGradingClut* asset)
	{
		utils::memory::allocator allocator;
		zonetool::iw9::grading_clut::dump(convert(asset, allocator));
		add_csv_row(zonetool::iw9::type_to_string(zonetool::iw9::ASSET_TYPE_GRADING_CLUT), asset->name);
	}
}
