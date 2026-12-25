#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	struct light_registers
	{
		std::uint32_t brdf; // alpha, scale and bias of the visibility, specular occlusion
		std::uint32_t surface; // occlusion, 1 - N.V / 2
		std::uint32_t scratch;
		std::uint32_t probe; // light at the probe, luminance of the ambient light
		std::uint32_t limit; // of the reflection: at the surface, at the probe
		std::uint32_t work;
		std::uint32_t ray; // from the probe to the reflected point
		std::uint32_t offset; // of the pixel from the probe
		std::uint32_t view; // input, from the eye
		alys::shader::detail::operand_t eye;
		bool map_probes; // the last cube level holds the light at the probe
		bool wraps_diffuse; // not for light that passes through (82db4d2327)
	};

	std::optional<std::vector<alys::shader::detail::instruction_t>> use_bo3_light(const std::vector<alys::shader::detail::instruction_t>& light,
		const light_registers& registers);
}
