#pragma once

namespace zonetool::t7::converter::h1::effect_shader
{
	enum material_row : std::uint32_t
	{
		row_look = 8, // desaturation, glow share, 1 / (glow share + 1), alpha dissolve
		row_levels, // input min, input scale, output range, output min
		row_count,
	};

	struct reflection_example // a stock shader with a cube map
	{
		std::string bytecode;
		std::uint32_t cube_slot;
	};

	struct reflection_options
	{
		std::uint32_t normal_slot;
		std::uint32_t cube_slot;
		std::uint32_t row; // 2 ^ (-17 * gloss), reflectance, light limit
		std::optional<reflection_example> example; // when the stock shader has no reflection
	};

	struct sprite_options
	{
		std::uint32_t color_slot;
		std::optional<std::uint32_t> mask_slot;
		std::uint32_t hdr_row;
		std::optional<std::uint32_t> color_row; // vertex color when empty
		bool srgb_color;
		bool srgb_mask;
		bool levels;
		bool dissolve;
		bool additive;
		bool trail_fade; // the vertex shader gives the fades of both ends
		std::optional<reflection_options> reflection;
	};

	struct distortion_options
	{
		std::uint32_t offset_slot;
		std::uint32_t scene_slot;
		std::uint32_t limits_row;
		std::uint32_t target_size_row;
		bool srgb_offset;
	};

	std::string make_sprite(const std::string& stock, const sprite_options& options);
	std::string make_flare(const std::string& stock, const sprite_options& options);
	std::string make_distortion(const std::string& stock, const distortion_options& options);
	std::string make_distortion_vertex(const std::string& stock);
	std::string make_cloud_vertex(const std::string& stock, float share); // hides the other particles
	std::string make_reflecting_vertex(const std::string& stock); // also returns the position from the eye
}
