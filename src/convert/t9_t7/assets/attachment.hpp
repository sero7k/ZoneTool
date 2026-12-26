#pragma once
#include "weapon.hpp"
#include "weapon_anim.hpp"

namespace zonetool::t9::converter::t7::attachment
{
	struct attachment_slot
	{
		std::uint32_t source;
		std::uint32_t target;
		const char* name; // of the BO3 slot
	};

	struct used_attachment
	{
		const AttachmentUnique* unique;
		const Attachment* tunables;
		const attachment_slot* slot;
	};

	std::vector<used_attachment> find_used(const Weapon& source);
	std::vector<const XModel*> find_view_models(const std::vector<used_attachment>& attachments);
	void convert(const Weapon& weapon, const std::vector<used_attachment>& attachments, const weapon_anim::view_rigs& rigs, bool inspect, zonetool::t7::WeaponVariantDef& converted,
		utils::memory::allocator& allocator);
}
