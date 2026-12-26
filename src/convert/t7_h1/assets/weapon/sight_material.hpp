#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::sight_material // materials of sights with a shader of their own
{
	enum class kind
	{
		screen,
		body,
		picture,
		added_picture,
		solid_picture,
	};

	void dump(const std::string& name, const std::string& techset_name, kind type, const std::string& image);
	void finish();
}
