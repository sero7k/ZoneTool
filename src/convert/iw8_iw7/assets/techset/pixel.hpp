#pragma once

#include "stage.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	struct pixel_options
	{
		std::optional<std::uint32_t> position_input; // register of the camera relative position
		std::uint32_t probe_input;
		std::uint32_t probe_tiles;
		bool fogged;
		std::optional<std::uint32_t> output_transform; // of a 2D material
		bool sky;
		std::uint32_t position_semantic = 5;
	};

	void apply_decal_mask(shader_stage& stage);
	void bind_engine_textures(shader_stage& stage);
	std::uint32_t count_volume_tiles(shader_stage& stage);
	void convert_pixel(shader_stage& stage, const pixel_options& options);
	void convert_alpha_test(shader_stage& stage);

	enum pixel_texture : std::uint32_t
	{
		IW8_TEXTURE_LIGHTMAP_SURFACES = 0,
		IW8_TEXTURE_DECAL_VOLUMES = 56,
		IW8_TEXTURE_DECAL_VOLUME_MASKS = 57,
		IW8_TEXTURE_MODEL_DECAL_VOLUMES = 59, // 4 slots
		IW8_TEXTURE_LIGHTMAP_RATIO = 113,
		IW8_TEXTURE_LIGHTMAP_COLOR = 114,
		IW8_TEXTURE_LIGHTMAP_DIRECTION = 115,
		PROBE_GRID_ELEMENT = 64, // after the 64 probes
		SPOT_SHADOW_ATLAS_SIZE = 1024,
	};

	struct pixel_temps
	{
		std::uint32_t value;
		std::uint32_t scratch;
		std::uint32_t coord;
		std::uint32_t next;
		std::uint32_t cell;
		std::uint32_t ambient;
		std::uint32_t directional;
		std::uint32_t direction;
		std::uint32_t output;
	};

	struct buffer_dword
	{
		std::uint32_t slot;
		std::uint32_t offset;
	};

	struct engine_texture
	{
		std::uint32_t slot;
		std::uint32_t source;
	};
}
