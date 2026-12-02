#pragma once

namespace zonetool::iw8::converter::iw9::xanim
{
	zonetool::iw9::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator);
	void dump(XAnimParts* asset);
}
