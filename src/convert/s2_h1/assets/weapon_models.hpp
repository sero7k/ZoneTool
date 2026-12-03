#pragma once

namespace zonetool::s2::converter::h1::weapon_models
{
	WeaponCompleteDef* apply_default_attachments(const WeaponCompleteDef* asset, utils::memory::allocator& allocator);
	void finish_weapon(const WeaponCompleteDef* source, const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon,
		utils::memory::allocator& allocator);
}
