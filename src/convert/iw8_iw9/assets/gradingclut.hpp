#pragma once

namespace zonetool::iw8::converter::iw9::gradingclut
{
	zonetool::iw9::GfxGradingClut* convert(GfxGradingClut* asset, utils::memory::allocator& allocator);
	void dump(GfxGradingClut* asset);
}
