#pragma once
#include "material.hpp"

namespace zonetool::iw8::converter::iw7::xsurface
{
	struct tangent_frame
	{
		std::array<float, 3> normal;
		std::array<float, 3> tangent;
		float binormal_sign;
	};

	struct surface_point
	{
		std::array<float, 3> position;
		std::array<float, 3> normal;
	};

	tangent_frame unpack_tangent_frame(std::uint32_t packed);
	std::array<float, 3> unpack_unit_vec(std::uint32_t packed);
	std::uint32_t pack_unit_vec(const std::array<float, 3>& value, std::uint32_t alpha);

	std::vector<surface_point> sample_points(const XModelSurfs* asset, std::size_t max_count);
	using probe_weights = std::function<zonetool::iw7::SHProbeSimplexData1(const std::array<float, 3>& position)>;
	zonetool::iw7::XModelSurfs* convert(const XModelSurfs* asset, utils::memory::allocator& allocator, const probe_weights& get_weights = {});
	void dump(XModelSurfs* asset);
	void dump_vertex_lit(const XModelSurfs* asset, const std::string& name, const probe_weights& get_weights);
}
