#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::scriptable
{
	struct convert_context
	{
		utils::memory::allocator& allocator;
		std::string name;
		std::int64_t memory_change;
	};

	void dump(ScriptableDef* asset);
}
