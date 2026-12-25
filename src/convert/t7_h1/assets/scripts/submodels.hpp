#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::submodels
{
	std::string functions();
	std::string make(const map_source& source); // "" when no placed object has parts
}
