#pragma once
#include "mapents/entities.hpp"

namespace zonetool::h1::converter::t7::scriptables // cars, lamps and props of MWR
{
	constexpr auto targetname = "mwr_scriptable";

	std::vector<const ScriptableDef*> find_definitions(const map_source& map);
	std::vector<mapents::entity> make_entities(const map_source& map);
	std::string make_script(const map_source& map); // the states of those that change by themselves
}
