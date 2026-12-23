#pragma once
#include "image.hpp"

#include <formats/dxil.hpp>

namespace zonetool::t9::converter::t7::material
{
	enum class world_list
	{
		hidden,
		opaque,
		decal,
		forward,
		trans,
	};

	enum class shader_stage
	{
		vertex,
		pixel,
	};

	enum class glass_kind
	{
		none,
		plain,
		reveal,
	};

	struct material_instance
	{
		std::span<const std::uint8_t> data;
		dxil::cbuffer layout;
		const MaterialImageSet* images;
	};

	struct material_variant
	{
		Material material;
		MaterialImageSet images;
		std::vector<std::uint32_t> instance_data;
		std::vector<std::uint8_t> physical_data;
	};

	using override_list = std::span<const GfxWorldMaterialOverride>;

	struct effect_settings
	{
		bool has_ramp = false;
		bool has_packed_glow = false;
		bool is_distortion = false;
		float peak = 1.0f;
	};

	struct effect_sprite
	{
		std::array<float, 3> color;
		float hdr_scale;
		bool is_cloud;
		float peak = 1.0f;
	};

	struct color_tint
	{
		std::array<float, 3> value;
		const GfxImage* mask;
		bool alpha_mask; // alpha of the colour map
	};

	enum target_texture_slot : std::uint32_t
	{
		target_slot_gloss_map = 0x6D0A6C98,
		target_slot_gloss_map_detail2 = 0x56B697BB,
	};

	struct gloss_layer
	{
		std::uint32_t slot;
		const char* range;
		std::uint32_t target_slot;
		const char* target_range;
	};

	void set_bo3_folder(const std::filesystem::path& folder);
	const zonetool::t7::GfxWorld* find_stock_world();
	void log_mismatches();
	const std::filesystem::path& get_bo3_folder();
	std::string find_stock_sound_name(XHash hash);
	std::vector<const void*> find_stock_assets(zonetool::t7::XAssetType type);
	const zonetool::t7::SndAlias* find_stock_sound_alias(std::string_view name, const zonetool::t7::SndAliasList** list);
	std::string dump_lut(const std::string& map_name, const image::display_settings& settings);
	std::string dump_sky(const std::string& map_name, const std::string& image_name, const XModel* model);
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
	std::string dump_sky_model(const std::string& map_name, const std::string& material_name);
	world_list get_world_list(const Material* asset);
	std::uint8_t get_decal_sort(const Material* source);
	bool is_impostor(const Material* asset);
	glass_kind get_glass_kind(const Material* source);
	bool has_motion_colors(const Material* source, std::string_view kind);
	std::optional<std::array<float, 3>> get_average_color(const Material* asset);
	std::optional<image::opacity_mask> read_opacity(const Material* source);
	override_list get_overrides(const GfxWorld* world, std::uint32_t first);
	const Material* apply_overrides(const Material* source, override_list overrides);
	std::string dump(const Material* asset);
	std::string dump_siege(const Material* asset);
	std::string dump_world(const Material* asset);
	std::string dump_terrain(const TerrainLayer& layer, const std::optional<std::array<float, 3>>& ground_color, bool overlay);
	bool is_terrain_grass(const Material* source);
	std::optional<std::array<float, 2>> read_ground_tint_height(const Material* source);
	void set_ground_blend(const Material* source, const image::ground_blend& blend);
	std::string dump_cable();
	std::string dump_volume_decal(const Material* source);
	effect_settings get_effect_settings(const Material* source);
	std::string dump_effect(const Material* source, const effect_sprite& sprite);
	std::string dump_glow(GfxImage* image, const effect_sprite& sprite);
	const Material* find_terrain_material(const TerrainGfx* terrain);
}
