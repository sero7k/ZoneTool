#pragma once

namespace zonetool::iw8::converter::iw7::gfximage
{
	struct opacity_blend
	{
		bool uses_mask;
		bool uses_height;
		unsigned char weight{255};
		unsigned char sharpness{255};
	};

	bool dump(GfxImage* asset);
	std::optional<std::string> dump_grading_clut(const GfxGradingClut* clut, const std::array<std::array<float, 3>, 3>& white_balance);
	std::optional<std::string> dump_color(const GfxImage* asset);
	std::optional<std::string> dump_color_specular(const GfxImage* asset, unsigned char scale, unsigned char offset,
		const GfxImage* tint_mask = nullptr, const std::array<float, 3>& tint = {1.0f, 1.0f, 1.0f});
	std::optional<std::string> dump_emissive(const GfxImage* asset, const std::array<float, 3>& tint);
	std::optional<std::string> dump_normal_gloss(const GfxImage* asset, unsigned char gloss_scale, unsigned char gloss_offset, unsigned char normal_scale);
	std::string dump_layer_reveal(GfxImage* mask, bool use_coverage, bool use_height);
	std::optional<std::string> dump_opacity(GfxImage* mask, const opacity_blend& blend);
	std::optional<std::string> dump_glass_opacity(const GfxImage* transmission, const std::array<float, 3>& tint, const GfxImage* mask);
	std::optional<std::string> dump_color_coverage(const GfxImage* asset, const GfxImage* mask);
	std::optional<std::array<float, 3>> get_mean_color(const GfxImage* asset, const GfxImage* mask);
	std::optional<std::string> dump_sky_cubemap(const GfxImage* asset, const std::array<float, 4>& sky_params, float& out_sky_intensity);
	void dump_sun_images();
	void dump_reflection_probe_array(const GfxImage* octahedron, const GfxSH3Vec* luminance, std::size_t luminance_count, const char* name);
	std::optional<std::array<std::string, 3>> dump_lightmap(const GfxLightmapRaw& lightmap, const std::string& name, float scale);
}
