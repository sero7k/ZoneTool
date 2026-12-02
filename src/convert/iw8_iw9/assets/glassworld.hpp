#pragma once

namespace zonetool::iw8::converter::iw9::glassworld
{
	zonetool::iw9::GlassWorld* convert(GlassWorld* asset, utils::memory::allocator& allocator);
	void dump(GlassWorld* asset);
}
