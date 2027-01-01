#pragma once

#include "../include.hpp"
#include "shader_join.hpp"
#include "shader_join/vertex_wind.hpp"

#include <t7_iw7/assets/light_cookies.hpp>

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
		bool dense_center;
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
	std::string use(const Material* asset, const std::string& name, bool model, int digit = 0, const shader_join::vertex_wind* sway = nullptr);
	bool is_decal(const Material* asset); // that H1 draws
	bool has_cutouts(const Material* asset);
	struct probe_fade
	{
		std::string image; // cube of the second probe
		std::array<std::array<float, 4>, shader_join::probe_fade_rows> planes; // product of the first half: weight of the first probe
	};

	bool use_faded(const Material* asset, const std::string& from, const std::string& name, const probe_fade& fade); // false when it reflects no cube
	bool dump(const Material* asset, const std::string& name, bool model, int digit = 0, const shader_join::vertex_wind* sway = nullptr);
	void use_map_probes(); // the shaders know that the cubes are made by this converter
	void use_cloud_shadows(const t7::converter::iw7::light_cookies::sun_clouds& clouds, const std::string& map_name);
	void use_weather(const map_source& source); // the snow or sand that BO3 puts on its materials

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
