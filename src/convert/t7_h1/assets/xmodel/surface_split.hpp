#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::xmodel::surface_split
{
	struct split_surfaces
	{
		const zonetool::iw7::XModelSurfs* surfs;
		std::vector<int> sources; // surface before the split
	};

	split_surfaces split(const zonetool::iw7::XModelSurfs* asset, const std::vector<int>& bone_states, utils::memory::allocator& allocator);
}
