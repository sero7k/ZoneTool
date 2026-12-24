#pragma once
#include "../include.hpp"

namespace zonetool::t8::converter::t7::mapents
{
	zonetool::t7::MapEnts* convert(const EntityList* entities, const TriggerList* triggers, const std::string& map_name, utils::memory::allocator& allocator);
	void dump(const EntityList* entities, const TriggerList* triggers, const std::string& map_name);
}
