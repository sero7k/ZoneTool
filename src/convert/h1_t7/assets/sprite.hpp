#pragma once
#include "material.hpp"

namespace zonetool::h1::converter::t7::sprite
{
	std::string dump(const Material* asset, material::effect_shape shape, const material::effect_light& light); // throws if it cannot be converted
}
