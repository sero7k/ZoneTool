#pragma once

#include "comworld/light_shape.hpp"

namespace zonetool::t7::converter::h1::comworld
{
	struct converted_world
	{
		const ComWorld* source{};
		const GfxWorld* gfx_world{};
		target::ComWorld world{};
		std::string name;
		std::vector<target::ComPrimaryLight> lights;
		std::vector<const ComPrimaryLight*> projectors; // source of a light with an image
		std::vector<std::optional<light_shape::shape_image>> shapes;
		std::vector<target::ComPrimaryLightEnv> envs;
		std::map<std::vector<std::uint16_t>, std::uint16_t> env_lookup;
		std::vector<std::uint16_t> light_remap;
	};

	enum class light_group
	{
		steady,
		flicker,
		projector,
		none,
	};

	target::ComPrimaryLight convert_sun(const GfxWorld* world);
	const target::ComWorld* get(const map_source& source); // light index order of the H1 GfxWorld
	std::uint16_t get_light_env(const map_source& source, std::vector<std::uint16_t> lights); // at most 4 lights
	std::optional<std::uint16_t> find_light(const map_source& source, unsigned int source_light); // H1 index of a T7 primary light
	float get_image_level(std::uint16_t light, const std::array<double, 3>& position); // 1 without an image
	void dump(const map_source& source);
	void clear();
}
