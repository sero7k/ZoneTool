#pragma once

#include "shader_join.hpp"

namespace zonetool::t7::converter::h1::material
{
	enum class effect_shading
	{
		lit,
		emissive,
		distortion,
		cloud,
	};

	struct effect_material
	{
		std::string name;
		effect_shading shading;
		bool additive;
		float glow;
		bool glow_uses_intensity;
	};

	void set_effect_world(const std::string& map, const GfxWorld* world);
	effect_material use_effect(const Material* asset, const FxElemDef* elem, float light); // light on its sprites in H1 units
	std::string use_flare(const GfxImage* image);
	void clear_effects();
	const MaterialTextureDef* find_texture(const Material* asset, const std::string& name);
	std::string use_image(const MaterialTextureDef* def);
	std::string use_reversed_image(const MaterialTextureDef* def, std::uint32_t columns, std::uint32_t rows);
	std::string use_image(const GfxImage* image); // "" when H1 cannot create it
	std::uint8_t find_sampler_state(const Material* asset, const std::string& sampler);
	bool is_srgb_image(const MaterialTextureDef* def);
	std::string use(const Material* asset, const std::string& name, bool model);

	using weapon_values = std::array<float, shader_join::weapon_value_rows * 4>;
	void use_invisible(const std::string& name);
	bool use_weapon(const Material* asset, const std::string& name, const weapon_values& values);
	bool use_camo_pattern(const Material* asset, const std::string& name, const weapon_values& values); // the pattern comes from the camo row
	void use_scene_glow(); // no map gives the exposure of the scene
	void add_decal_layer(const Material* asset);
	bool dump(const Material* asset, const std::string& name, bool model);
	void use_map_probes(); // the shaders know that the cubes are made by this converter
	void finish();
	void clear();
}
