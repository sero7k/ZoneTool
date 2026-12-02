#pragma once

namespace zonetool::iw8::converter::iw9::rawfile
{
	zonetool::iw9::RawFile* convert(RawFile* asset, utils::memory::allocator& allocator);
	void dump(RawFile* asset);
}
