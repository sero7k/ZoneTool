#pragma once

namespace zonetool::iw7::converter::h1::gfxworld
{
	struct vertex_range
	{
		unsigned int surface_count;
		unsigned int vertex_count;
	};

	void join_vertex_ranges(zonetool::h1::GfxWorld* world, utils::memory::allocator& allocator);
}
