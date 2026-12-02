#pragma once

namespace zonetool::t9::converter::iw8::gfximage
{
	struct color_tint
	{
		std::array<float, 3> value;
		const GfxImage* mask;
	};

	struct color_layer
	{
		const GfxImage* color;
		color_tint tint;
		std::array<float, 2> scale;
	};

	struct layer_mix
	{
		const GfxImage* map;
		std::array<float, 2> scale;
		std::array<float, 4> levels;
		std::uint8_t channel = 0;
	};

	struct softlight_detail
	{
		const GfxImage* map;
		std::array<float, 2> scale;
	};

	struct layered_color
	{
		std::vector<color_layer> layers;
		std::vector<layer_mix> mixes;
		softlight_detail softlight;
		softlight_detail detail_color;
		const GfxImage* base_color = nullptr;
	};

	zonetool::iw8::GfxImage* dump_color(const GfxImage* asset, const color_tint* tint = nullptr);
	zonetool::iw8::GfxImage* dump_layered_color(const layered_color& asset);
	zonetool::iw8::GfxImage* dump_color_specular(const GfxImage* color, const GfxImage* specular, const color_tint* tint = nullptr,
		bool use_color_spec = true, const std::array<float, 3>& spec_tint = {1.0f, 1.0f, 1.0f});
	zonetool::iw8::GfxImage* dump_normal_gloss(const GfxImage* normal, const GfxImage* roughness, const GfxImage* occlusion,
		const std::array<float, 2>& roughness_range = {0.0f, 1.0f});
	zonetool::iw8::GfxImage* dump_opacity(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_2d(const GfxImage* asset, bool square_pad = false);
	zonetool::iw8::GfxImage* dump_reveal_opacity(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_emissive(const GfxImage* emissive, const GfxImage* mask = nullptr,
		unsigned int cols = 1, unsigned int rows = 1);
	zonetool::iw8::GfxImage* dump_emissive_opacity(const GfxImage* emissive, unsigned int cols = 1, unsigned int rows = 1);
	zonetool::iw8::GfxImage* dump_alpha_transmission(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_identity_grading_clut(const std::string& name, std::size_t size);
	zonetool::iw8::GfxImage* dump_ies_lookup();
	zonetool::iw8::GfxImage* dump_uniform_reflection_probe(const std::string& name, const std::array<float, 3>& color);
	zonetool::iw8::GfxImage* dump_sky(const GfxImage* asset);
	bool is_code_image(const GfxImage* asset);
	bool is_white_diffuse(const GfxImage* asset);
	bool is_transparent_color(const GfxImage* asset);
	bool is_black_color(const GfxImage* asset);
	bool is_white_reveal(const GfxImage* asset);
	const char* get_color_reference(const GfxImage* asset);
}
