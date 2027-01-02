#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::material
{
	enum class world_list
	{
		hidden,
		opaque,
		decal,
		forward,
		trans,
		water,
	};

	enum class effect_shape
	{
		sprite,
		cloud,
		tail,
		decal,
		model,
	};

	struct effect_light // for the color of a particle
	{
		std::array<float, 3> ambient; // light around it
		float glow_scale; // of its own
	};

	world_list get_world_list(const Material* asset);
	bool has_constant_vertex_alpha(const Material* asset);
	std::uint8_t get_decal_sort(const Material* asset);
	float get_mean_albedo(const Material* asset); // luminance of the first layer
	std::string dump(const Material* asset); // on a model, name of the written material
	std::string dump_skinned(const Material* asset);
	std::string dump_world(const Material* asset);
	std::string dump_effect(const Material* asset, effect_shape shape, const effect_light& light); // empty if it cannot be converted
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
}
