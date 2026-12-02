#pragma once

namespace zonetool::iw9::converter::jup::gfximage
{
	zonetool::jup::GfxImage* convert(GfxImage* asset, utils::memory::allocator& allocator);
	void dump(GfxImage* asset);
}
