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

	std::vector<collision_model> dump_collision_models(const std::string& prefix, std::vector<collision_triangle> triangles,
		const std::vector<collision_material>& materials);
}
