#pragma once

namespace zonetool::iw7::converter::h1::xanim_retarget
{
	struct layered_anim
	{
		XAnimParts* base;
		XAnimParts* motion;
		XAnimParts* additive;
		float additive_start;
		float additive_end;
	};

	bool retarget(const XAnimParts* source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator);
	bool bake(const layered_anim& source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator);
}
