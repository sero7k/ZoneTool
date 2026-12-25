#pragma once

#include "../../include.hpp"

#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::xmodel::skeleton
{
	using bone_map = zonetool::t7::converter::iw7::xmodel_mesh::bone_map;

	struct bone_extent
	{
		std::array<float, 3> mins{FLT_MAX, FLT_MAX, FLT_MAX};
		std::array<float, 3> maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
		float radius_squared{};
	};

	bone_map map_bones(const XModel* asset);
	void make_root(const XModel* asset, target::XModel* new_asset, utils::memory::allocator& allocator); // one bone at the origin
	void convert(const XModel* asset, const bone_map& bones, target::XModel* new_asset, utils::memory::allocator& allocator);
}
