#pragma once

namespace zonetool::t9::converter::t7::image
{
	zonetool::t7::GfxImage* convert(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator);
	void dump(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic = zonetool::t7::IMG_SEMANTIC_UNKNOWN);
}
