#pragma once

#include "collision_tree.hpp"
#include "surface_flags.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	struct static_collision
	{
		std::vector<shared::collision_triangle> world;
		std::vector<shared::collision_triangle> instanced; // the same triangles as the placed models
		std::vector<placed_collision_model> models;
	};

	using world_check = std::function<bool(const std::vector<shared::collision_triangle>&)>; // whether the clipmap can hold them

	static_collision make_static_models(const map_source& source, material_table& materials, const world_check& fits);
	placed_collision_model place_collision_model(const shared::collision_model& model);
}
