#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::dynents
{
	std::uint32_t count(const clipMap_t* clip_map); // the same number in the clip map and in the world
	zonetool::t7::PhysPreset* convert_preset(const PhysPreset* preset, utils::memory::allocator& allocator); // reference to the written one
	void convert(const clipMap_t* source, zonetool::t7::clipMap_t& converted, utils::memory::allocator& allocator);
}
