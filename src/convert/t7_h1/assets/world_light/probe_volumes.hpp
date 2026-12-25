#pragma once

#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	struct probe_plane
	{
		vector3 normal;
		float distance;
	};

	using convex_volume = std::vector<probe_plane>; // inside: dot(normal, position) <= distance

	std::vector<convex_volume> get_probe_volumes(const GfxReflectionProbeArray& array, const GfxReflectionProbe& probe);
}
