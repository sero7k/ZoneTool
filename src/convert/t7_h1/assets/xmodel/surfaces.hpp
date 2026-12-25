#pragma once

#include "../../include.hpp"

#include <formats/cast/bone_rig.hpp>

namespace zonetool::t7::converter::h1::xmodel::surfaces
{
	struct surface_piece
	{
		zonetool::iw7::XSurface surface;
		std::uint32_t source; // surface index
	};

	void move(zonetool::iw7::XModelSurfs* surfs, const bone_rig::transform& place);
	std::vector<surface_piece> split(const zonetool::iw7::XModelSurfs* surfs, const std::set<int>& bones, utils::memory::allocator& allocator); // the triangles of each bone
}
