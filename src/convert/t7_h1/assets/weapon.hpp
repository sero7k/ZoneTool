#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::weapon
{
	std::string get_name(const WeaponVariantDef* asset);
	const WeaponVariantDef* find_dual_wield(const WeaponVariantDef* asset);
	void add(const WeaponVariantDef* asset);
	bool is_empty();
	void dump(const std::string& zone); // the weapons added so far
}
