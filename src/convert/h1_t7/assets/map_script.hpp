#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::map_script
{
	std::string read(const std::string& name); // source text of a MWR script, empty without it
	void dump(const map_source& map);
}
