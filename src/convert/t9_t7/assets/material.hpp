#pragma once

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

	void set_bo3_folder(const std::filesystem::path& folder);
	const zonetool::t7::GfxWorld* find_stock_world();
	const zonetool::t7::SndAlias* find_stock_sound_alias(std::string_view name, const zonetool::t7::SndAliasList** list);
	std::string dump_lut(const std::string& map_name, unsigned int table);
	std::string dump_sky(const std::string& map_name, const std::string& image_name);
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
	std::string dump_sky_model(const std::string& map_name, const std::string& material_name);
	world_list get_world_list(const Material* asset);
	bool is_impostor(const Material* asset);
	std::optional<std::array<float, 3>> get_average_color(const Material* asset);
	std::string dump(const Material* asset);
	std::string dump_world(const Material* asset);
	std::string dump_effect(const Material* asset, bool cloud);
	const Material* find_terrain_material(const TerrainGfx* terrain);
}
