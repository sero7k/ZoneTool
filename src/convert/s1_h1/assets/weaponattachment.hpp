#pragma once

namespace zonetool::s1
{
	namespace converter::h1
	{
		namespace weaponattachment
		{
			zonetool::h1::WeaponAttachment* convert(WeaponAttachment* asset, utils::memory::allocator& allocator);
			void dump(WeaponAttachment* asset);
			const char* convert_name(const char* name, utils::memory::allocator& allocator);
		}
	}
}
