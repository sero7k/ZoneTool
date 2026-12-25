#pragma once

#include "stage.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	enum interpolator : std::uint32_t
	{
		TEXCOORD_PROBE = 12,
	};

	struct vertex_stream
	{
		std::uint8_t source;
		std::uint8_t destination;
		std::uint8_t mask;
	};

	struct vertex_layout
	{
		std::vector<vertex_stream> streams;
		std::uint32_t layer_count = 1;
		std::uint32_t transform_mask{};
		std::optional<std::uint32_t> position_output; // register of the camera relative position
		bool reads_probes{};
		std::uint32_t probe_output{}; // register of the ambient color, the tiles follow
		std::uint32_t probe_tiles{};
		bool effect_lightmap{};
	};

	vertex_layout convert_world_vertex(shader_stage& stage, bool lit);
	vertex_layout convert_quad_vertex(shader_stage& stage);
	vertex_layout convert_model_vertex(shader_stage& stage, bool lit, bool instanced, std::uint32_t pixel_tiles, bool vertex_lit = false);

	enum vertex_data_tag : std::uint32_t // address of each array of the surface
	{
		TAG_FRAME = 0x100,
		TAG_LIGHTMAP = 0x200,
		TAG_COLOR = 0x300,
		TAG_TRANSFORMS = 0x400,
		TAG_COORDS = 0x1000,
		TAG_STRIDE = 0x100,
	};

	enum surface_offset : std::uint32_t // GfxWorldSurfData
	{
		SURFACE_LAYER_COUNT = 4,
		SURFACE_POSITIONS = 8,
		SURFACE_FRAME = 12,
		SURFACE_LIGHTMAP = 16,
		SURFACE_COLOR = 20,
		SURFACE_COORDS = 24,
		SURFACE_TRANSFORMS = 28,
	};

	struct input_element
	{
		const char* name;
		std::uint32_t index;
		vertex_stream stream;
	};

	struct vertex_temps
	{
		std::uint32_t value;
		std::uint32_t position;
		std::uint32_t normal;
		std::uint32_t tangent;
		std::uint32_t camera_offset;
		std::uint32_t color;
		std::uint32_t transforms; // 3 temps
	};

	enum input_kind : std::uint32_t
	{
		INPUT_POSITION,
		INPUT_COLOR,
		INPUT_COORDS,
		INPUT_NORMAL,
		INPUT_TANGENT,
		INPUT_LAYER_COORDS,
		INPUT_LAYER_COORDS_3,
		INPUT_TRANSFORM_0,
		INPUT_TRANSFORM_1,
		INPUT_TRANSFORM_2,
		INPUT_SELF_VISIBILITY,
		INPUT_PROBE_INDICES,
		INPUT_PROBE_WEIGHTS,
		INPUT_COUNT,
	};

	struct model_temps
	{
		std::uint32_t scratch;
		std::uint32_t instance; // int position, packed quaternion
		std::uint32_t camera_offset;
		std::uint32_t vertex; // self visibility, frame, coords
		std::uint32_t color;
		std::uint32_t normal;
		std::uint32_t tangent;
		std::uint32_t binormal;
		std::uint32_t rotation;
		std::uint32_t select;
		std::uint32_t probe; // 4 temps, 8 halves each pair
		std::uint32_t coefficients; // 9 temps
		std::uint32_t tiles; // 6 temps
		std::uint32_t world; // 3 temps
		std::uint32_t matrix; // 4 temps
	};

	enum model_buffer : std::uint32_t
	{
		IW7_BUFFER_INSTANCES = 5,
		IW7_BUFFER_INSTANCES_LIGHTING = 8,
		IW7_INSTANCE_ROWS = 512,
		IW7_INSTANCE_LIGHTING_ROWS = 128,
		SCENE_ROW_VOLUME_FADE = 185,
	};
}
