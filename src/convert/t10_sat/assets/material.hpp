#pragma once

#include "techset_features.hpp"

namespace zonetool::t10::converter::sat::material
{
	target::Material convert(Material* asset, const techset_features* techset, utils::memory::allocator& allocator);
	void dump(Material* asset);
}
