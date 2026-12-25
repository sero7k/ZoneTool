#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light::surface_lights
{
	constexpr std::size_t max_local_lights = 3; // the sun has the fourth place

	float get_level(const target::ComPrimaryLight& light, const vector3& position, const vector3& normal);
	bool is_shadowed(const target::ComPrimaryLight& light, const light_scene& scene, const vector3& position, const vector3& normal);
	void assign(gfxworld::world_build& build, const light_scene& scene); // splits surfaces with too many lights
}
