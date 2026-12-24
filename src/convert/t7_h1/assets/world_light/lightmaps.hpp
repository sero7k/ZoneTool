#pragma once

#include "lightmap_atlas.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	struct baked_light
	{
		vector3 ambient;
		vector3 directional;
		vector3 direction;
	};

	struct surface_point
	{
		vector3 position;
		vector3 normal;
		vector3 tangent;
		vector3 binormal;
	};

	namespace lightmaps
	{
		void bake(gfxworld::world_build& build, const light_scene& scene);
	}
}
