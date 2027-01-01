#pragma once
#include "image.hpp"

#include <formats/shaders/dxil.hpp>

namespace zonetool::t9::converter::t7::material
{
	enum class world_list
	{
		hidden,
		opaque,
		decal,
		forward,
		trans,
		water,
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

	struct shader_reflection // for shaders without names in their container
	{
		std::vector<dxil::cbuffer> constant_buffers;
		std::vector<std::string> texture_names;
		std::uint32_t color_mask;
	};

	using override_list = std::span<const GfxWorldMaterialOverride>;

	struct effect_settings
	{
		bool has_ramp = false;
		bool has_packed_glow = false;
		bool is_distortion = false;
		float peak = 1.0f;
	};

	enum class effect_shape
	{
		sprite,
		cloud,
		line,
		tracer
	};

	struct effect_sprite
	{
		std::array<float, 3> color;
		std::optional<float> hdr_scale; // empty: the value of the material
		effect_shape shape;
		float peak = 1.0f;
		bool whole_pictures = false;
		std::array<float, 3> glow_tint{1.0f, 1.0f, 1.0f};
		float alpha_dissolve = 1.0f; // clouds read it from the material, the others from the element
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
		target_slot_tint_blend_mask = 0xF7C2DB12,
		target_slot_gloss_map_detail3 = 0x56B697BA,
		target_slot_tint_mask2 = 0x4CDA7E01,
	};

	struct gloss_layer
	{
		std::uint32_t slot;
		const char* range;
		std::uint32_t target_slot;
		const char* target_range;
	};

	enum sea_texture_slot : std::uint32_t
	{
		sea_slot_foam_ramp = 0xBC2B7332,
		sea_slot_foam_color_ramp = 0xF3340171,
	};

	inline constexpr std::array<std::uint32_t, 4> sea_foam_slots{0xC209D474, 0xC209D476, 0xC209D477, 0xD76C43B0};

	struct wave_layers // two moving copies of a normal map, read by the world position
	{
		const GfxImage* map;
		std::array<float, 4> coarse; // tiles per unit, direction
		std::array<float, 4> fine;
		float speed; // of the fine copy
		std::array<float, 2> range; // scale and bias of a copy
	};

	struct sea_material
	{
		std::array<float, 4> normal_scale; // of the wave cascades
		std::array<float, 4> reflection; // roughness of the probe, then of the screen
		std::array<float, 4> highlights; // two GGX alphas and their weights
		bool has_foam;
		std::array<std::array<float, 4>, 4> foam_layers; // velocity, share, tiles per unit
		std::array<float, 3> foam_color;
		std::array<const GfxImage*, 4> foam_maps;
		const GfxImage* foam_ramp;
		const GfxImage* foam_color_ramp;
	};

	void set_reflection(const std::uint8_t* bytecode, shader_reflection reflection);
	std::size_t count_merged();
	void set_bo3_folder(const std::filesystem::path& folder);
	const zonetool::t7::GfxWorld* find_stock_world();
	void log_mismatches();
	const std::filesystem::path& get_bo3_folder();
	std::string find_stock_sound_name(XHash hash);
	std::vector<const void*> find_stock_assets(zonetool::t7::XAssetType type);

	template <typename T>
	T* find_stock_asset(const zonetool::t7::XAssetType type, const XHash hash) // the asset of the same name in BO3
	{
		for (const auto* header : hash.value ? find_stock_assets(type) : std::vector<const void*>{})
		{
			auto* asset = static_cast<T*>(const_cast<void*>(header));
			if (asset->name && xhash(asset->name).value == (hash.value & 0x7FFFFFFFFFFFFFFFull))
			{
				return asset;
			}
		}

		return nullptr;
	}

	const zonetool::t7::SndAlias* find_stock_sound_alias(std::string_view name, const zonetool::t7::SndAliasList** list);
	std::string dump_lut(const std::string& map_name, const std::string& source_name, const image::display_settings& settings);
	float get_sky_scale(const XModel* model);
	std::string dump_sky(const std::string& map_name, const std::string& image_name, const XModel* model);
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
	std::string dump_sky_model(const std::string& map_name, const std::string& material_name);
	world_list get_world_list(const Material* asset);
	bool is_lens_distortion(const Material* source);
	bool is_thermal_screen(const Material* source);
	std::string dump_thermal_screen(const Material* source);
	bool is_sticker_place(const Material* source);
	std::uint8_t get_decal_sort(const Material* source);
	std::vector<std::uint64_t> get_draw_rank(const Material* source); // order of surfaces with the same decal sort (sub_7FF6E4262EB0)
	bool is_impostor(const Material* asset);
	bool is_sea(const Material* source);
	std::optional<sea_material> read_sea(const Material* source);
	std::optional<wave_layers> read_wave_layers(const Material* source);
	std::string dump_coast(const Material* source, const std::map<std::string, std::vector<float>, std::less<>>& constants, const std::map<std::uint32_t, std::string>& images);
	std::string dump_sea(const Material* source, const std::map<std::string, std::vector<float>, std::less<>>& constants, const std::map<std::uint32_t, std::string>& images,
		std::string_view pixel_shader = {}); // empty: the stock one
	glass_kind get_glass_kind(const Material* source);
	bool has_unused_colors(const Material* source, std::string_view kind);
	std::optional<std::array<float, 3>> get_average_color(const Material* asset);
	std::optional<image::opacity_mask> read_opacity(const Material* source);
	override_list get_overrides(const GfxWorld* world, std::uint32_t first);
	const Material* apply_overrides(const Material* source, override_list overrides);
	const Material* apply_place_tint(const Material* source, const float* origin);
	std::string dump(const Material* asset);
	std::string dump_siege(const Material* asset);
	std::string dump_world(const Material* asset);
	std::optional<std::array<float, 3>> get_layer_color(const TerrainLayer& layer); // mean of its picture with its tint
	std::string dump_terrain(const TerrainLayer& layer, const std::optional<std::array<float, 3>>& ground_color, bool overlay);
	bool is_terrain_grass(const Material* source);
	std::optional<std::array<float, 2>> read_ground_tint_height(const Material* source);
	void set_ground_blend(const Material* source, const image::ground_blend& blend);
	std::string dump_cable();
	std::string dump_camo(const Material* source);
	std::string dump_volume_decal(const Material* source, float degrees = 0.0f);
	effect_settings get_effect_settings(const Material* source);
	std::string dump_effect(const Material* source, const effect_sprite& sprite);
	std::string dump_effect_decal(const Material* source, bool deferred);
	const Material* find_terrain_material(const TerrainGfx* terrain);
}
