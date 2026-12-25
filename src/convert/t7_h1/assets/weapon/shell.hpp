#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::weapon::shell
{
	target::FxEffectDef* convert(const FxEffectDef* effect, const char* sound, utils::memory::allocator& allocator); // the shells make the sound where they fall
}
