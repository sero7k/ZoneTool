#pragma once

namespace zonetool::iw7::converter::h1::xsurface
{
	enum class surface_kind
	{
		removed,
		stock,
		native_dynamic,
		native_static,
		native_reactive,
	};

	float get_binormal_sign(std::uint32_t packed_tangent);
	std::uint32_t add_vertex_probe_tuple(const XSurface& surface, int vertex);
	std::string dump(const XModelSurfs* asset, const std::string& suffix, unsigned int vertex_lighting_index,
		const std::vector<surface_kind>& kinds, const zonetool::h1::XSurface* extra_surface = nullptr);
}
