#pragma once

#include "../../include.hpp"
#include "../xmodel.hpp"

namespace zonetool::t7::converter::h1::camo
{
	std::vector<xmodel::overlay> use(const WeaponCamo* asset); // the overlay surfaces of a model with these camos
	void finish();
}
