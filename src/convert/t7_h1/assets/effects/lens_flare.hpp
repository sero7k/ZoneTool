#pragma once

#include "element.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct screen_fit
	{
		std::vector<float> axis;
		target::FxFloatRange size{1.0f, 0.0f};
	};

	std::vector<target::FxElemDef> convert_lens_flare(const element_context& context, const target::FxElemDef& base); // one element for each layer
	int lens_flare_size(const target::FxFlareDef* flare);
}
