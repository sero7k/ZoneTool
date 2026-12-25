#pragma once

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

	struct decal_use
	{
		const Material* material;
		std::uint8_t layer;
	};

	void set_effect_world(const std::string& map, const GfxWorld* world);
	effect_material use_effect(const Material* asset, const FxElemDef* elem, float light); // light on its sprites in H1 units
	std::string use_flare(const GfxImage* image);
	void clear_effects();
	const MaterialTextureDef* find_texture(const Material* asset, const std::string& name);
	std::string use_image(const MaterialTextureDef* def);
	std::uint8_t find_sampler_state(const Material* asset, const std::string& sampler);
	bool is_srgb_image(const MaterialTextureDef* def);
	std::string use(const Material* asset, const std::string& name, bool model);
	void add_decal_layers(std::span<const decal_use> decals); // that can lie on each other
	std::string use_layer(const Material* asset, std::uint8_t layer); // the layer of a world surface wins (0x141CF535D)
	bool dump(const Material* asset, const std::string& name, bool model);
	void finish();
	void clear();
}
