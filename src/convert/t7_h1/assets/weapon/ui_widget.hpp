#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::ui_widget
{
	struct picture
	{
		std::uint32_t size = 0;
		std::vector<float> texels;
	};

	std::optional<picture> draw(const std::string& name);
}
