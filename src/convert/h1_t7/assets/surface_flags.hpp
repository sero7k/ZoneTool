#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::surface_flags
{
	constexpr auto physics_prop_contents = 0x20000400u; // item clip and the bit that stock models set with it

	std::uint32_t get_surface_type(std::uint32_t h1_type);
	std::uint32_t convert_flags(std::uint32_t h1_flags);
	std::uint32_t convert_contents(std::uint32_t h1_contents);
}
