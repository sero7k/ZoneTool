#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light::surface_lights
{
	constexpr std::size_t max_lights_in_sun = 3; // the sun has the fourth place

	float get_level(const target::ComPrimaryLight& light, const vector3& position, const vector3& normal);
	bool is_shadowed(const target::ComPrimaryLight& light, const light_scene& scene, const vector3& position, const vector3& normal);
	float get_visible_level(const target::ComWorld* world, std::uint16_t index, const light_scene& scene, const vector3& position, const vector3& normal,
		bool is_transmitting);
	void add_light(const target::ComWorld* world, std::uint16_t index, const light_scene& scene, const vector3& position, const vector3& normal,
		std::span<const vector3> normals, std::span<vector3> result); // what arrives at each of the normals
	float get_visibility(const std::vector<std::uint16_t>& lights, const light_scene& scene, const target::ComWorld* world, const vector3& position,
		const vector3& normal, bool is_transmitting); // share of their light that arrives
	void assign(gfxworld::world_build& build, const light_scene& scene); // splits surfaces with too many lights
}
