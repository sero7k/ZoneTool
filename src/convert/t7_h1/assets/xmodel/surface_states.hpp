#pragma once

#include "../../include.hpp"

#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::xmodel::surface_states
{
	struct vertex_blend
	{
		std::vector<unsigned short> bones;
		std::vector<unsigned short> data;
		unsigned int level;
	};

	bool is_skinned(XModelMesh* mesh); // false when each vertex follows the bone of its list
	void separate_rigid(zonetool::iw7::XModelSurfs* surfs); // BO3 can store the bones of a surface as lists and as weights
	bool split(zonetool::iw7::XModelSurfs* surfs, std::vector<const Material*>& materials, std::vector<float>& mip_radii, const std::vector<unsigned int>& states,
		utils::memory::allocator& allocator); // H1 skips a surface when one of its bones is hidden (1.4 0x1405B47D7)
	bool take_out(zonetool::iw7::XModelSurfs* surfs, std::vector<const Material*>& materials, std::vector<float>& mip_radii, const std::vector<unsigned int>& states,
		const float* origin, utils::memory::allocator& allocator); // keeps the bones with state 1, on one bone at the origin
}
