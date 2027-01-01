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
	};

	enum class surface_blend
	{
		none, // not a decal
		solid,
		premultiplied,
		alpha,
		multiply,
	};

	struct surface_program // a lit MWR pixel shader without a primary light
	{
		std::string program;
		std::map<std::uint32_t, light_texture> light_textures;
		std::set<std::uint32_t> normal_textures;
		std::map<std::pair<std::uint32_t, std::uint32_t>, dxbc::literal_row> code_constants; // buffer and row
		std::uint32_t material_buffer;
		surface_blend blend;
	};

	struct vertex_color
	{
		std::string program;
		std::uint32_t output; // register with the color of the vertex
	};

	struct gbuffer_program
	{
		std::string program;
		dxbc::resource_usage usage;
		std::optional<std::uint32_t> ground_slot; // normals under a decal, t0 in the stock shader
	};

	constexpr auto vertex_color_semantic = 8u;

	vertex_color add_vertex_color(const std::string& program);
	gbuffer_program make_gbuffer_program(const surface_program& surface, const std::string& stock_program, const vertex_color& vertex);
}
