#pragma once

namespace zonetool::iw8::converter::iw9::pathdata
{
	zonetool::iw9::PathData* convert(PathData* asset, utils::memory::allocator& allocator);
	void dump(PathData* asset);
}
