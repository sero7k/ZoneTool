#pragma once

namespace zonetool::t9::converter::t7::shader_patch
{
	// multiplies what a pixel shader reads from the color registers by one more texture, read at the plain uv times the scale; strength fades the colour, not the texture, to white
	std::optional<std::vector<std::uint8_t>> multiply_textures(std::span<const std::uint8_t> program, std::span<const std::uint32_t> color_registers, std::uint32_t factor_register, bool with_alpha = false,
		const std::array<float, 2>& scale = {1.0f, 1.0f}, float strength = 1.0f);

	// reads the gloss of a layer from a texture at the uv of its colour, stock shaders take the high end of the range
	std::optional<std::vector<std::uint8_t>> read_gloss(std::span<const std::uint8_t> program, std::uint32_t color_register, std::uint32_t gloss_register, std::uint32_t range_offset);

	// reads the occlusion that stock shaders without the map write as 1, at the plain uv
	std::optional<std::vector<std::uint8_t>> read_occlusion(std::span<const std::uint8_t> program, std::uint32_t occlusion_register);

	// lays the colour over a base picture, read at the plain uv, by soft light
	std::optional<std::vector<std::uint8_t>> soft_light(std::span<const std::uint8_t> program, std::uint32_t base_register);

	struct specular_layer
	{
		std::uint32_t color_register;
		std::uint32_t specular_register;
	};

	// takes the reflection colour of one layer, or of two that a mix map weighs, from textures whose alpha is what they leave of the surface colour
	std::optional<std::vector<std::uint8_t>> read_specular(std::span<const std::uint8_t> program, std::span<const specular_layer> layers, std::optional<std::uint32_t> mix_register = {});

	// gives the pixel shader of a model (mc/) the inputs of a world shader (wc/), whose vertex colour multiplies the layers
	std::optional<std::vector<std::uint8_t>> make_world(std::span<const std::uint8_t> program, std::span<const std::uint8_t> world_program, std::span<const std::uint32_t> color_registers);

	bool has_same_outputs(std::span<const std::uint8_t> program, std::span<const std::uint8_t> other_program);

	// turns the picture of a volume decal by the cosine and sine in uvScroll
	std::optional<std::vector<std::uint8_t>> turn_decal(std::span<const std::uint8_t> program);

	// gives a transparent surface the opacity law of T9 glass, for the blend by source alpha
	std::optional<std::vector<std::uint8_t>> fade_decal(std::span<const std::uint8_t> program, std::uint32_t color_register);
	std::optional<std::vector<std::uint8_t>> cut_out(std::span<const std::uint8_t> program, std::uint32_t color_register);
	std::optional<std::vector<std::uint8_t>> glaze(std::span<const std::uint8_t> program);

	// multiplies the glow of a sprite, not its light, by a constant colour
	std::optional<std::vector<std::uint8_t>> tint_glow(std::span<const std::uint8_t> program, std::uint32_t tint_offset);
}
