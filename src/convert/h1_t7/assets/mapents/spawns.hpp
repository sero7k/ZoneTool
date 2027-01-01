#pragma once
#include "entities.hpp"

namespace zonetool::h1::converter::t7::mapents::spawns
{
	std::vector<entity> convert(const MapEnts* asset, const std::vector<entity>& entities, const std::string& map_name);
}
