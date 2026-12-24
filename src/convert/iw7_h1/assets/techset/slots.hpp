#pragma once

namespace zonetool::iw7::converter::h1::techset::native
{
	enum class light_type
	{
		omni,
		spot,
		spot_shadow,
	};

	enum class velocity_type
	{
		rigid,
		skinned,
	};

	const MaterialTechnique* find_technique(const MaterialTechniqueSet* asset, std::int32_t slot);
	std::int32_t find_source_slot(const MaterialTechniqueSet* asset, std::int32_t h1_slot);
	bool is_lit_slot(std::int32_t h1_slot);
	bool refracts_scene(const MaterialTechniqueSet* asset);
	bool is_refracting_effect(const MaterialTechniqueSet* asset);
	std::optional<light_type> get_light_type(std::int32_t h1_slot);
	std::optional<velocity_type> get_velocity_type(std::int32_t h1_slot);
}
