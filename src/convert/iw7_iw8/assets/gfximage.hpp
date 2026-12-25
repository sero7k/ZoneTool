#pragma once

namespace zonetool::iw7::converter::iw8::gfximage
{
	inline constexpr auto lightmap_array_names = std::to_array<const char*>({"iw7_lightmap_primary", "iw7_lightmap_secondary", "iw7_lightmap_normal"});

	inline constexpr auto model_data_name = "iw7_static_model_data";

	struct lightmap_texels
	{
		std::size_t width;
		std::size_t height;
		std::vector<std::array<float, 3>> top;
		std::vector<std::array<float, 3>> bottom;
		std::vector<std::array<float, 3>> direction;
	};

	zonetool::iw8::GfxImage* dump_decal_color(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_opacity(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_normal_gloss(const GfxImage* asset);
	zonetool::iw8::GfxImage* dump_normal_gloss(const GfxImage* normal, const GfxImage* specular_gloss, const GfxImage* occlusion);
	zonetool::iw8::GfxImage* dump_native(const GfxImage* asset, bool force_srgb = false);
	zonetool::iw8::GfxImage* dump_native_sky(const GfxImage* asset);
	std::array<std::array<float, 3>, 3> get_sky_axis(const std::array<float, 3>& rotation_angles);
	zonetool::iw8::GfxImage* dump_native_array(const std::string& name, const std::vector<const GfxImage*>& slices);
	zonetool::iw8::GfxImage* dump_data(const std::string& name, std::vector<std::array<std::uint32_t, 4>> texels, std::size_t width);
	zonetool::iw8::GfxImage* dump_generated(const GfxImage* asset, zonetool::iw8::GfxPixelFormat format);
	zonetool::iw8::GfxImage* dump_grading_clut(const GfxImage* asset, const std::string& name, std::size_t size, std::uint64_t settings,
		const std::function<std::vector<std::uint16_t>(const std::vector<std::uint8_t>& texels, std::size_t source_size)>& convert_texels);
	zonetool::iw8::GfxImage* dump_reflection_probes(const GfxImage* asset, const GfxReflectionProbeSampleData* samples, std::size_t probe_count);
	void dump_preview(const GfxImage* asset);
	std::optional<zonetool::iw8::GfxLightmapRaw> convert_lightmap(const GfxLightMap* lightmap, std::size_t target_width, std::size_t target_height,
		utils::memory::allocator& allocator);
	std::optional<lightmap_texels> read_lightmap(const GfxLightMap* lightmap);
}
