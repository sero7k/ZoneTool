#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::minimap
{
	std::optional<int> quarter_turns(const std::string& north_yaw); // of the picture, so that north is yaw 0 as on the BO3 compass
	std::string dump(const map_source& source); // the material
}
