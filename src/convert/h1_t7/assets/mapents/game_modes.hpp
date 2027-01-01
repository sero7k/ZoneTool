#pragma once
#include "entities.hpp"

namespace zonetool::h1::converter::t7::mapents::game_modes
{
	entity copy_keys(const entity& source, const std::vector<std::string>& keys);
	entity convert_trigger(const entity& source); // without the keys of MWR's editor
	entity convert_model(const entity& source);

	bool is_objective(const entity& source, const std::vector<entity>& entities);
	std::vector<entity> convert(const entity& source, const std::vector<entity>& entities, const map_source& map); // their trigger models keep the number of MWR
	void check(const std::vector<entity>& entities, const std::string& map_name);
}
