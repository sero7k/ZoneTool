#pragma once

namespace zonetool::s2::converter::h1::weapon_models
{
	WeaponCompleteDef* apply_default_attachments(const WeaponCompleteDef* asset, utils::memory::allocator& allocator);
	void finish_weapon(const WeaponCompleteDef* source, const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon,
		utils::memory::allocator& allocator);
	std::optional<std::string> open_behind_lens(const WeaponCompleteDef* source, const WeaponAttachment* scope, utils::memory::allocator& allocator);
	zonetool::h1::XModel* convert_model(XModel* model, utils::memory::allocator& allocator);
	std::unordered_set<unsigned char> default_indices(const WeaponCompleteDef* asset);
}
