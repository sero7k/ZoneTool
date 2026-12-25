#pragma once

#include "vertex_depull.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	enum effect_interpolator : std::uint32_t
	{
		TEXCOORD_EFFECT_POSITION = 10,
		TEXCOORD_EFFECT_LIGHTMAP = 11,
	};

	enum effect_quad_row : std::uint32_t // 16 bytes each
	{
		QUAD_POSITION, // w: rotation
		QUAD_NORMAL, // w: flags
		QUAD_RIGHT, // w: frame
		QUAD_UP, // w: lighting scale
		QUAD_EMISSIVE, // w: scale
		QUAD_LIGHTMAP, // xy: base, z: size, w: frame blend
		QUAD_COLOR,
		QUAD_EXTENTS, // z: emitter
		QUAD_ROW_COUNT,
	};

	enum effect_input : std::uint32_t
	{
		EFFECT_INPUT_POSITION, // w: emissive scale and frame blend halves
		EFFECT_INPUT_COLOR,
		EFFECT_INPUT_COORDS,
		EFFECT_INPUT_NORMAL,
		EFFECT_INPUT_TANGENT,
		EFFECT_INPUT_LIGHTMAP,
	};

	struct effect_temps
	{
		std::uint32_t scratch;
		std::uint32_t coords;
		std::uint32_t position;
		std::uint32_t emitter;
		std::uint32_t color;
		std::uint32_t uv;
		std::uint32_t normal;
		std::uint32_t tangent;
		std::uint32_t lightmap;
	};

	void prepare_effect_stage(shader_stage& stage, const Particle_MaterialData& data);
	bool is_unlit_effect(shader_stage& pixel);
	bool is_distortion(const shader_stage& pixel);
	bool blends_frames(shader_stage& pixel);
	bool reads_code_texture(const shader_stage& stage, std::uint32_t index);
	void rename_lightmap_uv(shader_stage& vertex, shader_stage& pixel);
	vertex_layout convert_effect_quad_vertex(shader_stage& stage, bool unlit);
	vertex_layout convert_effect_mesh_vertex(shader_stage& stage, bool unlit);
}
