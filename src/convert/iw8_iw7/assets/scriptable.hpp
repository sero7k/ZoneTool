#pragma once
#include "../include.hpp"

namespace zonetool::iw8::converter::iw7::scriptable
{
	const ScriptableDef* find_supported(const ScriptableDef* asset);
	std::unordered_set<std::string> find_sound_aliases();
	zonetool::iw7::ScriptableDef* dump(const ScriptableDef* asset, utils::memory::allocator& allocator);
	void dump_animation_tree(const std::string& map);
}
