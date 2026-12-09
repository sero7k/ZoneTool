#pragma once
#include "../include.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace xmodel
	{
		std::string material_name(const char* name);
		zonetool::h1::XModel* convert(zonetool::iw5::XModel* asset, utils::memory::allocator& allocator);
		void dump(zonetool::iw5::XModel* asset);
	}
}
