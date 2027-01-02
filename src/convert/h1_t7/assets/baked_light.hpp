#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::baked_light
{
	struct light_sample // MWR's light on a small piece of a surface
	{
		geometry::vec3 position;
		geometry::vec3 normal;
		geometry::vec3 light;
		float area;
	};

	std::vector<light_sample> read(const GfxWorld* world, const geometry::box& bounds); // of the lightmaps and the vertices of static models
	float get_dark_share(const GfxWorld* world, const ComWorld* lamps, std::uint32_t lamp_index); // of the lamp's light, in its baked shadow
}
