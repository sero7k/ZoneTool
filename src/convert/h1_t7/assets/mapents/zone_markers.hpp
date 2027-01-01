#pragma once
#include "entities.hpp"

namespace zonetool::h1::converter::t7::mapents::zone_markers
{
	std::vector<entity> make(const entity& center, const std::vector<entity>& entities, const map_source& map); // edge of a hardpoint zone
}
