#pragma once

#include "entities.hpp"

namespace zonetool::t7::converter::h1::mapents::client_triggers
{
	struct client_trigger
	{
		int type;
		std::string lightset;
		std::string audio;
		std::array<float, 3> origin;
		std::vector<target::TriggerHull> hulls;
		float delay;
		int priority;
	};

	void convert(const map_source& source, target::MapEnts* converted, utils::memory::allocator& allocator);
}
