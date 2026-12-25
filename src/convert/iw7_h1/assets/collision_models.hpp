#pragma once

#include "collision_geometry.hpp"

namespace zonetool::iw7::converter::h1::clipmap
{
	struct collision_model
	{
		std::string name;
		vec3 origin;
		box bounds;
	};

	struct surface_tree
	{
		std::vector<box> bounds;
		std::vector<zonetool::h1::XSurfaceCollisionNode> nodes;
		std::vector<zonetool::h1::XSurfaceCollisionLeaf> leafs;
	};

	struct collision_level // the mesh of a model that only traces hit
	{
		zonetool::h1::XModelSurfs* surfs;
		std::vector<zonetool::h1::XModelCollSurf_s> coll_surfs; // one for each surface
		box bounds;
		int contents;
	};

	collision_level dump_collision_level(const std::string& name, std::span<collision_triangle> triangles, const std::vector<collision_material>& materials,
		utils::memory::allocator& allocator);
	std::vector<collision_model> dump_collision_models(const std::string& prefix, std::vector<collision_triangle> triangles,
		const std::vector<collision_material>& materials);
}
