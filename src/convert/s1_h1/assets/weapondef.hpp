#pragma once

namespace zonetool::s1
{
	namespace converter::h1
	{
		namespace weapondef
		{
			zonetool::h1::WeaponDef* convert(WeaponDef* asset, utils::memory::allocator& allocator);
			void dump(WeaponDef* asset);
			zonetool::h1::weapAnimFiles_t convert_anim_index(weapAnimFiles_t index);
		}
	}
}
