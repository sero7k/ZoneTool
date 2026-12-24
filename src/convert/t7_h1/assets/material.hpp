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

	effect_material use_effect(const Material* asset, const FxElemDef* elem);
	std::string use_flare(const GfxImage* image);
	std::string use(const Material* asset, const std::string& name, bool model);
	void add_decal_layer(const Material* asset);
	bool dump(const Material* asset, const std::string& name, bool model);
	void finish();
}
