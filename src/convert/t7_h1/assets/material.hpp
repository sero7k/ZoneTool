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
	std::uint8_t find_sampler_state(const Material* asset, const std::string& sampler);
	bool is_srgb_image(const MaterialTextureDef* def);
	std::string use(const Material* asset, const std::string& name, bool model);
	void add_decal_layer(const Material* asset);
	bool dump(const Material* asset, const std::string& name, bool model);
	void finish();
	void clear();
}
