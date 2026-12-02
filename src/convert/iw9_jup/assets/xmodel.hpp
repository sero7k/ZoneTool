#pragma once

namespace zonetool::iw9::converter::jup::xmodel
{
	zonetool::jup::XModel* convert(XModel* asset, utils::memory::allocator& allocator);
	void dump(XModel* asset);
}
