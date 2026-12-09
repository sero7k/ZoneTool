#pragma once
#include "../include.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace xanim_parts
	{
		zonetool::h1::XAnimParts* convert(zonetool::iw5::XAnimParts* asset, utils::memory::allocator& allocator);
		void dump(zonetool::iw5::XAnimParts* asset);
	}
}
