#pragma once

#include "stage.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	enum model_draws : std::uint32_t // tables in the draw buffer
	{
		MODEL_DRAWS_SCENE = 0,
		MODEL_DRAWS_COLOR_PAGES = 0x240000, // after the scene or shadow draws
		MODEL_DRAWS_SHADOW = 0x2C0000,
	};

	void convert_vertex_inputs(shader_stage& stage, geometry type, const MaterialVertexDeclaration* decl, std::optional<std::uint32_t> normal_output, model_motion motion,
		model_draws draws);
	void make_precise(instruction_list& instructions);

	enum world_surface_offset : std::uint32_t
	{
		SURFACE_LAYER_COUNT = 4,
		SURFACE_POSITIONS = 8, // tangent frames, lightmap coordinates, colors
		SURFACE_COORDS = 24,
		SURFACE_NORMAL_TRANSFORMS = 28,
		SURFACE_STRIDE = 88,
	};

	enum model_draw : std::uint32_t
	{
		MODEL_DRAW_SKINNED = 0x10000,
		MODEL_BUFFER_ROWS = 1027,
	};

	enum iw7_quad : std::uint32_t
	{
		QUAD_STRIDE = 120,
		QUAD_ROW_COUNT = 8,
	};

	enum quad_row : std::uint32_t // IW7 quad data, 4 dwords each
	{
		QUAD_POSITION, // rotation
		QUAD_NORMAL, // emissive scale
		QUAD_RIGHT, // frame blend
		QUAD_UP, // lightmap size
		QUAD_COORDS, // base, size
		QUAD_FRAME, // next frame offset, lightmap base
		QUAD_COLOR,
		QUAD_EXTENTS,
	};

	struct quad_address // byte offset in a quad, by temp component
	{
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> indices; // factor
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> offsets;
	};

	struct pull_temps
	{
		std::uint32_t position;
		std::uint32_t coords;
		std::uint32_t color;
		std::uint32_t normal;
		std::uint32_t tangent;
		std::uint32_t world; // 3 rows
		std::uint32_t relative;
		std::uint32_t surface;
		std::uint32_t frame;
		std::uint32_t rotation;
		std::uint32_t scratch;
		std::uint32_t products; // 3 rows
		std::uint32_t tables;
		std::uint32_t probe_params;
		std::uint32_t vertex;
		std::uint32_t visibility;
		std::uint32_t probe_indices;
		std::uint32_t probe_weights;
		std::uint32_t layer_coords; // 2 temps, 2 layers each
		std::uint32_t layer_transforms; // 4 temps
		std::uint32_t second_color;
		std::uint32_t lightmap_coords;
	};

	enum effect_input : std::uint32_t // IW8 vertex declaration 22
	{
		EFFECT_INPUT_POSITION = 0,
		EFFECT_INPUT_COLOR = 2,
		EFFECT_INPUT_COORDS = 3,
		EFFECT_INPUT_NORMAL = 4,
		EFFECT_INPUT_TANGENT = 5,
		EFFECT_INPUT_LIGHTING_COORDS = 6,
	};
}
