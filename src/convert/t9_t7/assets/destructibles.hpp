#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::destructibles
{
	bool dump(const mapents::placed_vehicle& vehicle);
	std::vector<mapents::entity> make_entities(const EntityList* entities);
	std::vector<XHash> find_sounds(const EntityList* entities);
}
