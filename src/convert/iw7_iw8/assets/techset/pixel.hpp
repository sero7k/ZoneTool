#pragma once

#include "stage.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	inline constexpr auto lightmap_names = std::to_array<const char*>({"iw7LightmapPrimary", "iw7LightmapSecondary", "iw7LightmapNormal"});

	struct pixel_options
	{
		bool fogged;
		bool exposed; // the output needs the IW8 exposure
		bool lightmapped;
	};

	void bind_vertex_resources(shader_stage& stage, const std::map<std::uint32_t, std::uint8_t>& sampler_states);
	void bind_pixel_resources(shader_stage& stage, const std::map<std::uint32_t, std::uint8_t>& sampler_states, const pixel_options& options);
	void convert_lighting(shader_stage& stage, const pixel_options& options);
	std::optional<std::uint32_t> add_atmosphere(shader_stage& stage); // temps of the result and of the mode
	void append_multiply_pass(shader_stage& stage, const shader_stage& multiply); // dual source blend
	void convert_outputs(shader_stage& stage, const pixel_options& options);
	void convert_interface_output(shader_stage& stage);
	void write_prepass(shader_stage& stage, std::uint32_t input, const prepass_options& options);
	shader_stage make_prepass_pixel();

	struct buffer_dword
	{
		std::uint32_t slot;
		std::uint32_t offset;
	};

	struct pixel_temps
	{
		std::uint32_t value;
		std::uint32_t scratch;
		std::uint32_t coord;
		std::uint32_t next;
		std::uint32_t cluster;
	};
}
