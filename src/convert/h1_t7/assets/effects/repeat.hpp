#pragma once
#include "../effects.hpp"

namespace zonetool::h1::converter::t7::effects
{
	std::string dump_repeated(const std::string& name, int interval); // started again every <interval> milliseconds until it is stopped
}
