#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::destructibles
{
	struct stage_sound
	{
		XHash name;
		bool looping;
	};

	bool dump(const mapents::placed_vehicle& vehicle);
	std::vector<mapents::entity> make_entities(const EntityList* entities);
	std::vector<stage_sound> find_sounds(const EntityList* entities);
}
