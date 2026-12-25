#pragma once

#include "techset_catalog.hpp"

namespace zonetool::t10::converter::sat::material
{
	target::Material convert(Material* asset, const techset_catalog::techset* techset, utils::memory::allocator& allocator);
	void dump(Material* asset);
}
