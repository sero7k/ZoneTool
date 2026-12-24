#pragma once

#include "../gfxworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	bool reaches(const target::ComPrimaryLight& light, const target::Bounds& bounds);
	std::uint16_t find_light_env(const map_source& source, const target::Bounds& bounds); // the sun and the 3 brightest local lights
}
