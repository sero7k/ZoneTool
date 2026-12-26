#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::ui_sight // sights that BO3 draws with a widget
{
	bool is_sight(const Material* asset);
	void set_widget(const char* name); // of the gun that is converted
	void use(const Material* asset, const std::string& name);
	void finish();
}
