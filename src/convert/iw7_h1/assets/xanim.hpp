#pragma once

namespace zonetool::iw7
{
	namespace converter::h1
	{
		namespace xanim
		{
			zonetool::h1::XAnimParts* convert(zonetool::iw7::XAnimParts* asset, utils::memory::allocator& allocator);
			void dump(zonetool::iw7::XAnimParts* asset);
		}
	}
}
