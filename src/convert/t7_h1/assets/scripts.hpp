#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::scripts
{
	void dump(const map_source& source); // map scripts and minimap
	void finish(const map_source& source); // the load screen zone, after the csv of the map
	void clear();
}
