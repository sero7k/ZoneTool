#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::bone_names
{
	void resolve(const std::set<scr_string_t>& used);
	void resolve_body(const std::set<scr_string_t>& used);
	void clear();
	const std::string* find(scr_string_t id);
	bool is_target_bone(const std::string& name);
}
