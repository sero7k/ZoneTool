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
	void add_part_bit(zonetool::iw7::XSurface& surface, const std::vector<int>& bones, int added); // when it has one of the bones
	void make_rigid(zonetool::iw7::XSurface& surface, utils::memory::allocator& allocator); // when each triangle follows one bone
	std::vector<surface_piece> split(const zonetool::iw7::XModelSurfs* surfs, const std::set<int>& bones, utils::memory::allocator& allocator); // the triangles of each bone
}
