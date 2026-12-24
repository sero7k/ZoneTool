#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::xanim
{
	bool has_root_motion(const XAnim* asset);
	std::string get_bone_name(scr_string_t name);
	bool dump(const XAnim* asset, bool loops = true);
}
