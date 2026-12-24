#pragma once

namespace zonetool::iw7::converter::iw8::gfximage
{
	struct lightmap_texels
	{
		std::size_t width;
		std::size_t height;
		std::vector<std::array<float, 3>> top;
		std::vector<std::array<float, 3>> bottom;
		std::vector<std::array<float, 3>> direction;
	};

	zonetool::iw8::GfxImage* dump_color(const GfxImage* asset, const std::array<float, 3>& tint = {1.0f, 1.0f, 1.0f});
	zonetool::iw8::GfxImage* dump_color_premultiplied(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_detail_color(const GfxImage* color, const GfxImage* detail, bool mask_alpha,
		const std::function<zonetool::iw8::GfxImage*(const GfxImage*)>& dump);
	zonetool::iw8::GfxImage* dump_decal_color(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_alpha(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_opacity(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_masked_emissive(const GfxImage* color, const GfxImage* mask);
	zonetool::iw8::GfxImage* dump_transmission(const GfxImage* coverage, bool coverage_in_alpha);
	zonetool::iw8::GfxImage* dump_layer_mask(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_layer_mask(const GfxImage* coverage, const GfxImage* reveal);
	zonetool::iw8::GfxImage* dump_2d(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_distortion(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_color_specular(const GfxImage* asset, const std::array<float, 3>& tint = {1.0f, 1.0f, 1.0f});
	zonetool::iw8::GfxImage* dump_color_specular(const GfxImage* color, const GfxImage* specular_gloss, const std::array<float, 3>& tint,
		bool premultiply_alpha = false);
	zonetool::iw8::GfxImage* dump_normal_gloss(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_normal_gloss(const GfxImage* normal, const GfxImage* specular_gloss, const GfxImage* occlusion);
	zonetool::iw8::GfxImage* dump_sky(const GfxImage* asset, const std::array<float, 3>& rotation_angles, const std::array<float, 3>& color_scale);
	zonetool::iw8::GfxImage* dump_generated(const GfxImage* asset, zonetool::iw8::GfxPixelFormat format);
	zonetool::iw8::GfxImage* dump_grading_clut(const GfxImage* asset, const std::string& name, std::size_t size, std::uint64_t settings,
		const std::function<std::vector<std::uint16_t>(const std::vector<std::uint8_t>& texels, std::size_t source_size)>& convert_texels);
	zonetool::iw8::GfxImage* dump_reflection_probes(const GfxImage* asset, std::size_t probe_count);
	void dump_preview(const GfxImage* asset);
	std::optional<zonetool::iw8::GfxLightmapRaw> convert_lightmap(const GfxLightMap* lightmap, std::size_t target_width, std::size_t target_height,
		utils::memory::allocator& allocator);
	std::optional<lightmap_texels> read_lightmap(const GfxLightMap* lightmap);
}
