#pragma once

#include "element.hpp"

namespace zonetool::t7::converter::h1::effects
{
	bool is_light(FxElemType type);
	bool convert_light(const element_context& context, target::FxElemDef& result);
}
