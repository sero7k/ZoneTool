#pragma once

namespace zonetool::jup::converter::t10::xsurface
{
	using triangle = std::array<unsigned int, 3>;

	std::optional<std::vector<triangle>> unpack_cluster(const std::string& data, std::size_t offset, unsigned int vert_count, unsigned int tri_count);
	std::string pack_cluster(std::vector<triangle> triangles, unsigned int vert_count, unsigned int& delta_bits);

	zonetool::t10::XModelSurfs* convert(XModelSurfs* asset, utils::memory::allocator& allocator);
	void dump(XModelSurfs* asset);
}
