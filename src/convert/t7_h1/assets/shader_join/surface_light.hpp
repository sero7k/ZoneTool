#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	struct light_registers
	{
		std::uint32_t brdf; // alpha, scale and bias of the visibility, specular occlusion
		std::uint32_t surface; // occlusion, 1 - N.V / 2
		std::uint32_t scratch;
	};

	std::optional<std::vector<alys::shader::detail::instruction_t>> use_bo3_light(const std::vector<alys::shader::detail::instruction_t>& light,
		const light_registers& registers);
}
