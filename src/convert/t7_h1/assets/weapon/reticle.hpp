#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::reticle
{
	bool is_reticle(const Material* asset);
	void use(const Material* asset, const std::string& name); // on H1's reflex sight technique
	void finish();
}
