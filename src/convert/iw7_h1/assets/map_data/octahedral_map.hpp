#pragma once

#include "vector3.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	struct cube_texel
	{
		std::uint32_t face;
		std::uint32_t x;
		std::uint32_t y;
		float weight;
	};

	using cube_taps = std::array<cube_texel, 4>;

	void write_probe_maps(const GfxImage* cube_array);
}
