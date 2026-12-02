#pragma once

namespace zonetool::iw9::converter::jup::xsurface
{
	std::string pack_cluster(const std::vector<unsigned int>& indices, std::size_t vert_count);
	zonetool::jup::XModelSurfs* convert(XModelSurfs* asset, utils::memory::allocator& allocator);
	void dump(XModelSurfs* asset);
}
