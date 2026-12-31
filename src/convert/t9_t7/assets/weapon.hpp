#pragma once
#include "weapon_anim.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::weapon
{
	constexpr auto target_anim_count = 197u;
	constexpr std::uint32_t attached_model_slots[] = {0, 1, 4}; // sight, sight in aim, clip (sub_1411D3EC0)

	struct anim_slot
	{
		std::uint32_t source;
		std::uint32_t target;
		bool is_sway = false; // a loop on top of the pose in BO3
	};

	zonetool::t7::XModel* convert_model(const XModel* source, utils::memory::allocator& allocator, xmodel::sight_view view = xmodel::sight_view::hip);
	zonetool::t7::FxEffectDef* convert_effect(const FxEffectDef* source, utils::memory::allocator& allocator);
	const FxEffectDef* find_third_flash(const Weapon& weapon, std::uint32_t slot);
	zonetool::t7::FxEffectDef* convert_flash(const std::vector<const FxEffectDef*>& sources, utils::memory::allocator& allocator);
	zonetool::t7::scr_string_t* convert_hide_tags(const scr_string_t* source, utils::memory::allocator& allocator);
	std::vector<const XAnim*> find_anims(const XAnim* const* source);
	const char** convert_anims(const std::vector<const XAnim*>& anims, const weapon_anim::view_rigs& rigs, utils::memory::allocator& allocator);
	std::string dump(const Weapon* asset); // name of its script
}
