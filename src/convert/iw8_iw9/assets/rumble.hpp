#pragma once

namespace zonetool::iw8::converter::iw9::rumble
{
	zonetool::iw9::RumbleGraph* convert(RumbleGraph* asset, utils::memory::allocator& allocator);
	zonetool::iw9::RumbleInfo* convert(RumbleInfo* asset, utils::memory::allocator& allocator);
	void dump(RumbleGraph* asset);
	void dump(RumbleInfo* asset);
}
