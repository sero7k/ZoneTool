#pragma once

namespace zonetool::t9::converter::t7::image
{
	using mix_levels = std::array<float, 4>;

	std::uint32_t hash_name(const std::string& name);
	float get_exposure_ratio(); // the T9 meter exposes the mean to 0.5, the BO3 meter to 0.18
	void set_exposure_ratio(float ratio); // a source game with a different meter

	struct display_settings
	{
		const GfxWorldToneTrim* trim;
		const GfxWorldColorRecord* color;
		const GfxImage* output; // PQ light to the screen signal
		std::uint16_t output_record; // page of the output picture
		unsigned int grade_table;
		std::array<float, 3> white_balance;
		zonetool::t7::GfxVBLOOMGPU* bloom;
	};

	struct detail_color
	{
		const GfxImage* map;
		std::array<float, 2> scale;
		bool softlight;
		std::array<float, 3> color; // without a map
		bool color_light; // soft light with the color and the map swapped
		float strength = 1.0f; // of the color over the map
		bool lights_map = false; // soft light of the tinted color over the map
	};

	struct ground_blend // a blade takes the color of the ground at its foot
	{
		std::array<float, 3> color;
		std::size_t size;
		std::vector<float> amounts; // of the picture, size x size texels
	};

	struct opacity_mask
	{
		std::size_t width;
		std::size_t height;
		std::vector<bool> texels;

		bool is_opaque(float u, float v) const;
	};

	struct leaf_scatter
	{
		std::array<float, 3> scale;
		std::optional<std::string> thickness;
	};

	std::string dump_grade_lut(const std::string& name, const GfxImage* grade, display_settings settings);
	unsigned int add_cookie(const std::string& name); // layer + 1, 0 without a picture
	std::array<float, 3> get_cookie_average(const std::string& name);
	zonetool::t7::GfxImage* dump_cookie_array(utils::memory::allocator& allocator);
	std::string dump_texels(const std::string& name, unsigned int width, unsigned int height, const std::vector<std::uint8_t>& texels, DXGI_FORMAT format,
		zonetool::t7::GfxImageSemantic semantic); // RGBA in linear light
	std::string dump_layers(const std::string& name, unsigned int size, const std::vector<std::vector<std::uint8_t>>& layers, DXGI_FORMAT format); // texture array
	std::string dump_channels(const std::string& name, unsigned int size, const std::array<const GfxImage*, 4>& sources); // the red of each picture
	std::optional<std::array<float, 3>> sample_color(const GfxImage* asset, std::size_t width, std::size_t height, float u, float v); // from the first to the last texel
	std::string dump_flat_color(const std::array<float, 3>& color, float alpha);
	zonetool::t7::GfxImage* dump_blank(const std::string& name, DXGI_FORMAT format, unsigned int width, unsigned int height,
		utils::memory::allocator& allocator);
	zonetool::t7::GfxImage* convert(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator);
	std::optional<std::string> dump_with_alpha(const GfxImage* color, const GfxImage* alpha, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_tinted(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, zonetool::t7::GfxImageSemantic semantic,
		float alpha_scale = 1.0f, bool alpha_mask = false, const ground_blend* ground = nullptr, const std::array<float, 2>& alpha_tiling = {1.0f, 1.0f});
	std::optional<std::string> dump_detailed(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, const detail_color& detail,
		zonetool::t7::GfxImageSemantic semantic, float alpha_scale, bool alpha_mask);
	std::optional<std::string> dump_normal(const GfxImage* asset, float roughening, zonetool::t7::GfxImageSemantic semantic, const GfxImage* mask = nullptr);
	std::optional<std::string> dump_reflection(const GfxImage* mask, const std::optional<std::array<float, 3>>& tint); // alpha is what it leaves of the surface colour, without a tint the map is the colour
	std::optional<std::string> dump_wave_normal(const GfxImage* asset, unsigned int repeat, zonetool::t7::GfxImageSemantic semantic); // mean of the picture and its finer copy
	std::optional<std::string> dump_turned(const GfxImage* asset, unsigned int quarters, zonetool::t7::GfxImageSemantic semantic); // reads the picture at the turned uv
	std::optional<std::string> dump_inverted(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_flare(const GfxImage* asset, float desaturation, const std::array<float, 2>& pivot, bool is_mask);
	std::optional<std::string> dump_ramp(const GfxImage* map, const GfxImage* albedo, const GfxImage* emissive, const std::array<float, 3>& color, float alpha_scale,
		float peak, zonetool::t7::GfxImageSemantic semantic, bool whole = false, std::uint32_t rows = 1);
	struct frosted_glass
	{
		const GfxImage* color; // none: the tint alone
		const GfxImage* tint_mask;
		const GfxImage* alpha;
		const GfxImage* thickness;
		std::array<float, 3> tint;
		std::array<float, 3> absorption; // per unit of the thickness map
		float transmittance;
		float alpha_scale;
	};

	std::optional<std::string> dump_frosted(const frosted_glass& glass, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_cut_thickness(const GfxImage* thickness, const GfxImage* opacity, std::uint32_t channel, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_packed_glow(const GfxImage* glow, const GfxImage* opacity, float peak, zonetool::t7::GfxImageSemantic semantic, bool whole = false);
	void keep_whole(const std::string& name);
	bool is_hdr(const GfxImage* asset);
	float get_peak(const GfxImage* asset);
	float roughness_to_gloss(float roughness);
	bool is_empty(const GfxImage* asset); // $black_reveal and black_color of the engine
	std::optional<float> get_average_value(const GfxImage* asset);
	std::optional<std::array<float, 4>> read_color(const GfxImage* asset, float u, float v);
	std::optional<std::array<float, 2>> get_average_flow(const GfxImage* asset);
	float get_normal_variance(const GfxImage* asset);
	std::optional<opacity_mask> read_opacity(const GfxImage* asset, std::size_t channel, float scale);
	std::optional<leaf_scatter> convert_leaf_scatter(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, bool alpha_mask,
		const GfxImage* thickness);
	std::optional<std::string> dump_gloss(const GfxImage* roughness, const std::array<float, 2>& range);
	std::optional<std::string> dump_alpha(const GfxImage* color);
	std::optional<std::string> dump_double_mix(const GfxImage* mix);
	std::optional<std::string> dump_mix(const GfxImage* mix, const mix_levels& levels, const GfxImage* mix1, const mix_levels& levels1);
	bool dump(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic = zonetool::t7::IMG_SEMANTIC_UNKNOWN);
	bool write_picture(const DirectX::Image& picture, const std::filesystem::path& path);
	bool write_picture(const GfxImage* asset, const std::filesystem::path& path);
	void clear();
}
