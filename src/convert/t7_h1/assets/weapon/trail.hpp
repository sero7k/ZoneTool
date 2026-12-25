#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::weapon::trail
{
	target::FxEffectDef* convert_flash(const FxEffectDef* flash, const TracerDef* tracer, utils::memory::allocator& allocator); // with the trail of a beam tracer
}
