#pragma once

namespace zonetool::iw7::converter::h1::dynents
{
	bool is_prop(int index);
	std::uint32_t count();
	void convert(const MapEnts* ents, zonetool::h1::clipMap_t* clipmap, utils::memory::allocator& allocator);
}
