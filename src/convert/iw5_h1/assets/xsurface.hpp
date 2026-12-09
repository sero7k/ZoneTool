#pragma once
#include "../include.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace xsurface
	{
		zonetool::h1::XModelSurfs* convert(zonetool::iw5::XModelSurfs* asset, utils::memory::allocator& allocator);
		void dump(zonetool::iw5::XModelSurfs* asset);
	}
}
