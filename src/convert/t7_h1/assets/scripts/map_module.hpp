#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::map_module // events that only one BO3 map has
{
	struct output
	{
		std::string start; // lines of main()
		std::string functions;
		std::vector<std::string> models;
		std::vector<std::string> anims;
		std::set<std::string> effects;
	};

	struct map_module
	{
		std::string script; // the BO3 map script, custom maps keep its name
		std::unordered_set<std::string> replaced; // its functions, script::function
		output (*make)(const map_source& source);
	};

	const map_module* find(const map_source& source);
	const output& get(const map_source& source); // made once
	void clear();
}
