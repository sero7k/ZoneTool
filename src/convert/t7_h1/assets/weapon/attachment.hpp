#pragma once

#include "parts.hpp"

namespace zonetool::t7::converter::h1::attachment
{
	struct field
	{
		target::WAField value;
		unsigned short offset;
	};

	std::string get_name(const WeaponVariantDef* weapon, const WeaponAttachment* asset);
	std::vector<target::WeaponAttachment*> convert(const WeaponVariantDef* weapon, const target::WeaponDef* base, weapon::anim_set& anims,
		utils::memory::allocator& allocator); // dumps them, returns references
}
