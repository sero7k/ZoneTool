#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::pool_limits
{
	struct pool
	{
		std::string_view type;
		unsigned int size;
		unsigned int others; // the most that all other zones use in a match
	};

	void check(const std::string& zone_name); // the assets that the csv of the zone lists
}
