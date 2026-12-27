#pragma once

namespace zonetool::t9::converter::t7::shader_patch
{
	// multiplies what a pixel shader reads from the color registers by one more texture, read at the plain uv
	std::optional<std::vector<std::uint8_t>> multiply_textures(std::span<const std::uint8_t> program, std::span<const std::uint32_t> color_registers, std::uint32_t factor_register);

	// turns the picture of a volume decal by the cosine and sine in uvScroll
	std::optional<std::vector<std::uint8_t>> turn_decal(std::span<const std::uint8_t> program);

	// gives a transparent surface the opacity law of T9 glass, for the blend by source alpha
	std::optional<std::vector<std::uint8_t>> fade_decal(std::span<const std::uint8_t> program, std::uint32_t color_register);
	std::optional<std::vector<std::uint8_t>> cut_out(std::span<const std::uint8_t> program, std::uint32_t color_register);
	std::optional<std::vector<std::uint8_t>> glaze(std::span<const std::uint8_t> program);
}
