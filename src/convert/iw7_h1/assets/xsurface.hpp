#pragma once

namespace zonetool::iw7::converter::h1::xsurface
{
	zonetool::h1::XModelSurfs* convert(const XModelSurfs* asset, unsigned int vertex_lighting_index, const std::vector<bool>& drawn,
		const zonetool::h1::XSurface* extra_surface, utils::memory::allocator& allocator);
	void dump(const XModelSurfs* asset, unsigned int vertex_lighting_index, const std::vector<bool>& drawn,
		const zonetool::h1::XSurface* extra_surface = nullptr);
	bool is_dumped(const std::string& name);
}
