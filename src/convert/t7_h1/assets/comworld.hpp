#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::comworld
{
	struct converted_world
	{
		const ComWorld* source{};
		target::ComWorld world{};
		std::string name;
		std::vector<target::ComPrimaryLight> lights;
		std::vector<float> image_brightness; // mean of the projected image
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
	float get_image_brightness(std::uint16_t light);
	void dump(const map_source& source);
	void clear();
}
