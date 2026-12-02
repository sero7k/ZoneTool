#pragma once

namespace zonetool::iw8::converter::iw9::mapents
{
	zonetool::iw9::MapEnts* convert(MapEnts* asset, utils::memory::allocator& allocator);
	void dump(MapEnts* asset);
}
