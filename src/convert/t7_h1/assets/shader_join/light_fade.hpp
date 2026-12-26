#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	constexpr std::uint32_t lights_per_pass = 4;

	struct light_rows // of the first light of a pass with several
	{
		std::uint32_t position;
		std::uint32_t fade;
		std::uint32_t direction;
		std::uint32_t types;
	};

	std::uint32_t fade_lights(std::vector<alys::shader::detail::instruction_t>& light, const light_rows& rows, std::uint32_t work); // returns the number of lights
}
