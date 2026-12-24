#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::xanim
{
	struct weapon_options // the bones of the BO3 arms and of the gun are kept
	{
		std::set<scr_string_t> gun_bones;
	};

	bool has_root_motion(const XAnim* asset);
	std::string get_bone_name(scr_string_t name);
	bool dump(const XAnim* asset, const weapon_options* weapon = nullptr);
}
