#pragma once

namespace zonetool::t9::converter::t7::image
{
	using mix_levels = std::array<float, 4>;

	std::uint32_t hash_name(const std::string& name);
	struct display_settings
	{
		const GfxWorldToneTrim* trim;
		const GfxWorldColorRecord* color;
		unsigned int grade_table;
		zonetool::t7::GfxVBLOOMGPU* bloom;
	};

	struct detail_color
	{
		const GfxImage* map;
		std::array<float, 2> scale;
		bool softlight;
		std::array<float, 3> color; // without a map
		bool color_light; // soft light with the color and the map swapped
	};

	struct normal_variance // blue channel of the T9 normal maps
	{
		const GfxImage* map;
		float scale;
		float minimum;
	};

	std::string dump_grade_lut(const std::string& name, const GfxImage* grade, display_settings settings);
	zonetool::t7::GfxImage* dump_white_cookie_array(utils::memory::allocator& allocator);
	std::string dump_flat_color(const std::array<float, 3>& color, float alpha);
	zonetool::t7::GfxImage* dump_blank(const std::string& name, DXGI_FORMAT format, unsigned int width, unsigned int height,
		utils::memory::allocator& allocator);
	zonetool::t7::GfxImage* convert(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator);
	std::optional<std::string> dump_with_alpha(const GfxImage* color, const GfxImage* alpha, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_tinted(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, zonetool::t7::GfxImageSemantic semantic,
		float alpha_scale = 1.0f);
	std::optional<std::string> dump_detailed(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, const detail_color& detail,
		zonetool::t7::GfxImageSemantic semantic, float alpha_scale);
	std::optional<std::string> dump_inverted(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_ramp(const GfxImage* map, const GfxImage* albedo, const GfxImage* emissive, const std::array<float, 3>& color, float alpha_scale,
		zonetool::t7::GfxImageSemantic semantic);
	float roughness_to_gloss(float roughness);
	std::optional<float> get_average_value(const GfxImage* asset);
	float get_average_variance(const GfxImage* asset);
	float widen_roughness(float value, float variance);
	std::optional<std::string> dump_gloss(const GfxImage* roughness, const std::array<float, 2>& range, const normal_variance& variance);
	std::optional<std::string> dump_mix(const GfxImage* mix, const mix_levels& levels, const GfxImage* mix1, const mix_levels& levels1);
	bool dump(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic = zonetool::t7::IMG_SEMANTIC_UNKNOWN);
	bool write_picture(const DirectX::Image& picture, const std::filesystem::path& path);
	bool write_picture(const GfxImage* asset, const std::filesystem::path& path);
	void clear();
}
