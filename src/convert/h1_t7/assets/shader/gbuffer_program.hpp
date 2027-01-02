#pragma once

#include <formats/shaders/dxbc_analysis.hpp>

namespace zonetool::h1::converter::t7::shader
{
	enum class light_texture
	{
		lightmap, // two reads, the second one has a direction
		light_grid,
		probe,
		fresnel_table,
		screen_reflection,
		scene_depth, // far away
	};

	enum class surface_kind
	{
		lit,
		ambient, // its only light is in TEXCOORD1
		unlit,
		water,
	};

	enum class surface_blend
	{
		none, // not a decal
		solid,
		premultiplied,
		alpha,
		multiply,
		lighten, // twice the product
		additive,
	};

	constexpr bool scales_ground(const surface_blend blend)
	{
		return blend == surface_blend::multiply || blend == surface_blend::lighten;
	}

	struct surface_program // a lit MWR pixel shader without a primary light
	{
		std::string program;
		std::map<std::uint32_t, light_texture> light_textures;
		std::set<std::uint32_t> normal_textures;
		std::map<std::pair<std::uint32_t, std::uint32_t>, dxbc::literal_row> code_constants; // buffer and row
		std::uint32_t material_buffer;
		surface_blend blend;
		std::uint32_t layer_count; // above the first
		surface_kind kind;
		std::set<std::pair<std::uint32_t, std::uint32_t>> time_constants; // buffer and row
		bool lets_light_through; // leaves
		float glow_scale; // light of MWR to the light of BO3, for the kinds with a finished color
	};

	struct vertex_color
	{
		std::string program;
		std::uint32_t output; // register with the color of the vertex
		std::map<std::pair<std::string, std::uint32_t>, std::uint32_t> layer_outputs; // input of the MWR shader, register
	};

	struct vertex_layers
	{
		std::uint32_t uv_count;
		std::uint32_t turn_count;
		bool has_weights;
		std::uint32_t texel_count;
		std::uint32_t picture_width;
	};

	struct gbuffer_program
	{
		std::string program;
		dxbc::resource_usage usage;
		std::optional<std::uint32_t> ground_slot; // normals under a decal, t0 in the stock shader
		std::optional<std::map<std::uint32_t, std::uint32_t>> texture_slots; // of the forward program, slot of MWR
		std::optional<std::map<std::uint32_t, std::uint32_t>> sampler_slots;
	};

	constexpr auto leaf_row = 32u; // of the material constants: part of the light in a leaf that stays on its side, part that comes through
	constexpr auto vertex_color_semantic = 8u;
	constexpr auto layer_semantic = 20u; // and up
	constexpr auto layer_picture_slot = 16u; // the stock shaders read buffers at 4, 5 and 8

	bool has_constant_alpha(const std::string& vertex_program); // the alpha of the vertex is for the vertex shader only
	vertex_color add_vertex_color(const std::string& program, const std::optional<vertex_layers>& layers = {});
	gbuffer_program make_gbuffer_program(const surface_program& surface, const std::string& stock_program, const vertex_color& vertex);
	gbuffer_program make_forward_program(surface_program surface, const std::string& stock_program, const vertex_color& vertex, const std::map<std::string_view, std::uint32_t>& stock_slots);
}
