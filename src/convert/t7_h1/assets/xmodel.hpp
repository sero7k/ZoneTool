#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::xmodel
{
	std::string use(const XModel* asset, float mesh_scale = 1.0f, int digit = 0); // dumps it once, returns the H1 name
	std::vector<std::string> use_digits(const XModel* asset); // one model for each value, empty when it shows no number
	std::string use_bones(const XModel* asset, const std::set<std::string>& bones, const std::string& origin_bone, const PhysPreset* preset); // a part that falls off, empty without a mesh
	void finish(const map_source& source);
	void clear();
}
