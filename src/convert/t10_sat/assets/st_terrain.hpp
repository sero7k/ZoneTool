#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::st_terrain
{
	struct bc1_block
	{
		std::array<std::uint16_t, 2> colors;
		std::uint32_t indices;
	};

	void dump(StTerrain* asset);
}
