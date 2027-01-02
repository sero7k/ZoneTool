#pragma once
#include "mapents/entities.hpp"

namespace zonetool::h1::converter::t7::scriptables // cars and lamps of MWR, the map script of BO3 runs them
{
	constexpr auto targetname = "mwr_scriptable";

	std::vector<mapents::entity> make_entities(const map_source& map);
	std::string make_script(const map_source& map); // the body of the function that lists their states
}
