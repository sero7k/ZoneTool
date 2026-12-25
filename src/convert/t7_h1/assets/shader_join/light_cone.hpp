#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	void read_light_cones(std::vector<alys::shader::detail::instruction_t>& light, std::uint32_t work); // the alpha of a light image, it does not move with the color
}
