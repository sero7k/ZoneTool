#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::surface_flags
{
	std::uint32_t get_surface_type(std::uint32_t h1_type);
	std::uint32_t convert_flags(std::uint32_t h1_flags);
	std::uint32_t convert_contents(std::uint32_t h1_contents);
}
