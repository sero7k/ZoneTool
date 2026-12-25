#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join::back_light
{
	struct term
	{
		std::size_t dot; // dp3_sat of the normal and the direction to the light
		std::size_t product; // of it and the light color
		std::size_t factor; // operands of the product
		std::size_t color;
	};

	std::vector<term> find_terms(const std::vector<alys::shader::detail::instruction_t>& light, std::uint32_t light_buffer);
}
