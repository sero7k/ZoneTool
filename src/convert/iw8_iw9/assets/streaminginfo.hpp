#pragma once

namespace zonetool::iw8::converter::iw9::streaminginfo
{
	zonetool::iw9::StreamingInfo* convert(StreamingInfo* asset, utils::memory::allocator& allocator);
	void dump(StreamingInfo* asset);
}
