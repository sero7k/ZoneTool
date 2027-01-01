#pragma once
#include "entities.hpp"

namespace zonetool::h1::converter::t7::mapents::spawns
{
	std::vector<entity> convert(const std::vector<entity>& entities, const map_source& map);
}
