#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::xanim
{
	std::string use(const XAnimParts* asset, bool loop = false); // the first use decides the loop
	void clear();
}
