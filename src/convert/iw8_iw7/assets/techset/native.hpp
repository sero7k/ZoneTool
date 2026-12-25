#pragma once

#include "effect.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	enum class pass_role : std::uint8_t
	{
		prepass,
		shadow,
		lit,
		emissive,
	};

	enum class techset_variant : std::uint8_t
	{
		standard,
		decal_volume, // a world decal with a second mask in decal coordinates
		vertex_lit, // a model with probe weights in the vertices
	};

	struct texture_binding
	{
		std::uint32_t index; // in the IW8 texture table
		std::uint32_t sampler;
		std::string name;
	};

	struct native_pass
	{
		pass_role role;
		bool instanced;
		const MaterialTechnique* source;
		std::shared_ptr<shader_stage> vertex;
		std::shared_ptr<shader_stage> pixel;
		vertex_layout layout;
		std::optional<std::uint32_t> output_transform;
		std::uint32_t table_index; // of the source technique in the techset
	};

	struct native_techset
	{
		std::string name;
		geometry type;
		bool sky;
		techset_variant variant;
		std::vector<texture_binding> textures;
		std::vector<native_pass> passes;
		std::map<std::uint32_t, std::uint32_t> slots; // pass by IW7 technique
		bool alpha_test;
		bool distortion;
		bool frame_blend;
		bool effect_lit; // reads the effect lightmap
		bool effect_directional; // reads the effect lightmap SH
		bool effect_unlit;
	};

	struct state_definition
	{
		std::array<std::uint32_t, 6> load_bits;
		std::array<std::uint64_t, 14> depth_stencil_bits;
		std::array<std::uint32_t, 4> blend_bits;
		std::uint8_t rasterizer_state;
	};

	const native_techset* convert(const Material* asset, const Particle_MaterialData* emitter = nullptr, techset_variant variant = techset_variant::standard);
	std::string get_emitter_suffix(const Particle_MaterialData* emitter);
	std::string get_constant_name(std::uint32_t index);
	state_definition make_state(const native_pass& pass, bool effect);

	struct packed_constants
	{
		std::map<std::uint32_t, constant_row> rows; // by IW7 code constant row
		std::uint16_t stable_rows;
	};
}
