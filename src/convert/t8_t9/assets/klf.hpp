#pragma once
#include "image.hpp"

namespace zonetool::t8::converter::t9::klf
{
	const char* get_name(const Klf* asset, utils::memory::allocator& allocator);
	const Klf* resolve(const Klf* asset);
	zonetool::t9::Klf* convert(const Klf* source, converted_assets& assets);
}
