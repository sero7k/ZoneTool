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

	struct material_instance
	{
		std::span<const std::uint8_t> data;
		dxil::cbuffer layout;
		const MaterialImageSet* images;
	};

	struct color_tint
	{
		std::array<float, 3> value;
		const GfxImage* mask;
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

	struct described_texture
	{
		const GfxImage* image;
		std::uint32_t slot;
		std::array<float, 2> uv_scale;
	};

	struct described_constant
	{
		std::string name;
		std::string type;
		std::vector<std::uint32_t> values;
	};

	struct description
	{
		std::uint32_t techset_flags;
		std::uint32_t surface_type_bits;
		std::vector<described_texture> textures;
		std::vector<described_constant> constants;
	};

	description describe(const Material* source);
	void set_bo3_folder(const std::filesystem::path& folder);
	const zonetool::t7::GfxWorld* find_stock_world();
	void log_mismatches();
	const zonetool::t7::SndAlias* find_stock_sound_alias(std::string_view name, const zonetool::t7::SndAliasList** list);
	std::string dump_lut(const std::string& map_name, const image::display_settings& settings);
	std::string dump_sky(const std::string& map_name, const std::string& image_name);
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
	std::string dump_sky_model(const std::string& map_name, const std::string& material_name);
	world_list get_world_list(const Material* asset);
	bool is_impostor(const Material* asset);
	std::optional<std::array<float, 3>> get_average_color(const Material* asset);
	std::string dump(const Material* asset);
	std::string dump_world(const Material* asset);
	std::string dump_volume_decal(const Material* source);
	std::string dump_effect(const Material* asset, bool cloud);
	const Material* find_terrain_material(const TerrainGfx* terrain);
}
