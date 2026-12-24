#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::weapon_camo
{
	zonetool::t7::WeaponCamo* convert(const WeaponCamo* source, utils::memory::allocator& allocator);
}
