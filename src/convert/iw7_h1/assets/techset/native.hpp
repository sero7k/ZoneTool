#pragma once

namespace zonetool::iw7::converter::h1::techset::native
{
	enum class usage
	{
		world,
		static_model,
		dynamic_model,
		world_model,
		effect,
		effect_emissive,
	};

	bool is_effect(usage target);
	std::vector<usage> get_usages(const MaterialTechniqueSet* asset);

	bool is_supported(const MaterialTechniqueSet* asset);
	usage default_usage(const MaterialTechniqueSet* asset);
	bool reads_probe_tuple(const MaterialTechniqueSet* asset);
	bool has_reactive_motion(const MaterialTechniqueSet* asset);
	const zonetool::h1::MaterialTechniqueSet* convert(const MaterialTechniqueSet* asset, usage target, std::uint8_t camera_region);
	std::int32_t source_slot(const MaterialTechniqueSet* asset, std::int32_t h1_slot);
	bool is_light_slot(std::int32_t h1_slot);
	bool is_velocity_slot(std::int32_t h1_slot);
	void finish();
}
