#pragma once

namespace zonetool::iw8::converter::iw9::navmesh
{
	zonetool::iw9::NavMeshData* convert(NavMeshData* asset, utils::memory::allocator& allocator);
	void dump(NavMeshData* asset);
}
