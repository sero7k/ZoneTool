#pragma once

namespace zonetool::iw8::converter::iw9::scriptable
{
	zonetool::iw9::ScriptableDef* convert(const ScriptableDef* asset, utils::memory::allocator& allocator);
	void dump(const ScriptableDef* asset);
}
