#pragma once

#include "parts.hpp"

namespace zonetool::t7::converter::h1::attachment
{
	struct field
	{
		target::WAField value;
		unsigned short offset;
	};

	constexpr auto model_slots = 5;

	xmodel::skeleton::shown find_state(XModel* const* models, int slot); // BO3 swaps the scope at the ADS fraction 0.9
	std::string get_name(const WeaponVariantDef* weapon, const WeaponAttachment* asset);
	std::set<std::string> find_display_names(const WeaponVariantDef* weapon);
	std::set<std::string> find_hidden_bones(const WeaponVariantDef* weapon); // with any attachment
	std::map<std::string, std::set<std::string>> find_tag_groups(const WeaponVariantDef* weapon); // H1 changes 4 tags at most
	std::vector<target::WeaponAttachment*> convert(const WeaponVariantDef* weapon, const target::WeaponDef* base, weapon::anim_set& anims,
		utils::memory::allocator& allocator); // dumps them, returns references
}
