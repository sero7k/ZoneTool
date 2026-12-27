#pragma once

#include "../material.hpp"

namespace zonetool::iw7::converter::h1::material
{
	struct stage_layout
	{
		std::vector<std::uint16_t> registers;
		std::uint16_t size;

		auto operator<=>(const stage_layout&) const = default;
	};

	struct buffer_layout
	{
		stage_layout vs;
		stage_layout ps;

		auto operator<=>(const buffer_layout&) const = default;
	};

	struct missing_argument
	{
		std::size_t count;
		std::string material;
	};

	struct native_stats
	{
		std::size_t materials;
		std::size_t source_textures;
		std::size_t map_textures;
		std::size_t source_constants;
		std::size_t map_constants;
		std::map<std::uint32_t, missing_argument> missing_textures;
		std::map<std::uint32_t, missing_argument> missing_constants;
	};

	struct native_material
	{
		std::string name;
		std::uint8_t camera_region;
		std::uint8_t world_vert_format;
		bool occluder;
	};

	std::string get_native_name(const Material* asset, techset::native::usage usage);
	std::optional<native_material> convert_native(const Material* asset, const std::string& name, const material_variant& variant, native_stats& stats);
	native_material dump_scene_copy_request();
	void log_stats(const native_stats& stats);
}
