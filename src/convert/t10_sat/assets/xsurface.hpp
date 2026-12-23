#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::xsurface
{
	struct shared_streams
	{
		std::map<unsigned int, unsigned int> sizes;
		std::set<unsigned int> list_starts;
		std::map<unsigned int, unsigned int> second_sizes;
	};

	struct shared_split
	{
		std::string data;
		std::string second_data;
		std::map<unsigned int, unsigned int> offsets;
		std::map<unsigned int, unsigned int> second_offsets;
	};

	void dump(XModelSurfs* asset);
}
