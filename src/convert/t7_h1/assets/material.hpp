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

	struct cloud_size
	{
		std::uint32_t particles;
		std::uint32_t shape; // H1 draws 1024 >> shape (0x14063A516)
	};

	cloud_size get_cloud_size(const FxElemDef* elem);

	void set_effect_world(const std::string& map, const GfxWorld* world);
	effect_material use_effect(const Material* asset, const FxElemDef* elem, float light); // light on its sprites in H1 units
	std::string use_flare(const GfxImage* image);
	void clear_effects();
	const MaterialTextureDef* find_texture(const Material* asset, const std::string& name);
	std::string use_image(const MaterialTextureDef* def);
	std::string use_image(const GfxImage* image); // "" when H1 cannot create it
	std::string use_reversed_image(const MaterialTextureDef* def, std::uint32_t columns, std::uint32_t rows);
	std::uint8_t find_sampler_state(const Material* asset, const std::string& sampler);
	bool is_srgb_image(const MaterialTextureDef* def);
	std::uint32_t count_digits(const Material* asset); // of the number that a BO3 script shows with it
	std::string use(const Material* asset, const std::string& name, bool model, int digit = 0);
	bool is_decal(const Material* asset); // that H1 draws
	bool dump(const Material* asset, const std::string& name, bool model, int digit = 0);
	void use_map_probes(); // the shaders know that the cubes are made by this converter
	void use_weather(const GfxWorld* world); // the snow or sand that BO3 puts on its materials

	using weapon_values = std::array<float, shader_join::weapon_value_rows * 4>;
	void set_dumped(const std::string& name); // another converter writes it
	void use_invisible(const std::string& name);
	bool use_weapon(const Material* asset, const std::string& name, const weapon_values& values);
	bool use_camo_pattern(const Material* asset, const std::string& name, const weapon_values& values); // the pattern comes from the camo row
	bool use_over_gun(const Material* asset, const std::string& name, const weapon_values& values); // the client fills the gun's own textures in
	void use_scene_glow(); // no map gives the exposure of the scene
	void finish();
	void clear();
}
