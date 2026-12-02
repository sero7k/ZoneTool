#pragma once

namespace zonetool::iw8::converter::iw9::edgelist
{
	zonetool::iw9::MapEdgeList* convert(MapEdgeList* asset, utils::memory::allocator& allocator);
	void dump(MapEdgeList* asset);
}
