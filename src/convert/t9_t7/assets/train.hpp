#pragma once
#include "fx.hpp"

namespace zonetool::t9::converter::t7::train
{
	struct scripts
	{
		std::string server;
		std::string client;
	};

	scripts make_scripts(const EntityList* entities, const StaticLevelFxList* effects, const std::string& map_name); // mp_express_rm
	std::string dump_rumble(std::uint64_t hash);
	std::vector<std::string> find_sounds(const EntityList* entities);
}
