#pragma once

namespace zonetool::t9::converter::t7::shader_patch
{
	// multiplies what a pixel shader reads from the color registers by one more texture, read at the plain uv
	std::optional<std::vector<std::uint8_t>> multiply_textures(std::span<const std::uint8_t> program, std::span<const std::uint32_t> color_registers, std::uint32_t factor_register);
}
