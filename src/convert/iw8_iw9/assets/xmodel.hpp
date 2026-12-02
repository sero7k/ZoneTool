#pragma once

namespace zonetool::iw8::converter::iw9::xmodel
{
	zonetool::iw9::XModel* convert(const XModel* asset, utils::memory::allocator& allocator);
	zonetool::iw9::XModel* reference(const XModel* asset, utils::memory::allocator& allocator);
	void dump(XModel* asset);
}
