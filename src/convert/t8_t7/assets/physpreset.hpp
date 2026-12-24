#pragma once
#include "../include.hpp"

namespace zonetool::t8::converter::t7::physpreset
{
	zonetool::t7::PhysPreset* convert(const PhysPreset* asset, utils::memory::allocator& allocator);
	void dump(const PhysPreset* asset);
}
