#pragma once

#include "../include.hpp"
#include "xmodel/skeleton.hpp"

namespace zonetool::t7::converter::h1::xmodel
{
	struct part
	{
		const XModel* model;
		std::string bone; // "" is the root
		skeleton::placement place;
	};

	std::string use(const XModel* asset); // dumps it once, returns the H1 name
	std::string use_merged(const std::string& name, const XModel* base, const std::vector<part>& parts);
	std::string use_attached(const std::string& name, const std::string& root, const std::vector<part>& parts); // on a root bone without surfaces
	bool has_physics(const std::string& name); // a phys_collmap of that name
	void finish(const map_source& source);
}
