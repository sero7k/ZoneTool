#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::thermal
{
	bool is_screen(const Material* asset);
	bool has_screen(const XModel* asset);
	void use_screen(const Material* asset, const std::string& name);
	void finish();
}
