#pragma once

#include "techset/native.hpp"

namespace zonetool::iw7::converter::h1::material
{
	struct conversion_stats
	{
		std::size_t converted;
		std::size_t source_textures;
		std::size_t fallback_textures;
		std::size_t source_constants;
		std::size_t stock_constants;
		std::unordered_map<std::string, std::size_t> fallback_names;
	};

	struct custom_material
	{
		std::string techset;
		std::function<void(zonetool::h1::Material*, utils::memory::allocator&)> fill;
	};

	struct material_constant
	{
		std::string name;
		std::array<float, 4> value;
	};

	struct material_variant
	{
		techset::native::usage usage;
		std::vector<material_constant> constants;
	};

	struct pending_material
	{
		const Material* asset;
		std::map<std::string, material_variant> variants; // by h1 name
	};

	struct used_material
	{
		std::string name;
		bool native;
	};

	void dump(Material* asset);
	void dump_used(const std::string& name);
	used_material use(const Material* asset, techset::native::usage usage);
	bool is_refracting_effect(const std::string& name);
	bool has_refracting_effect();
	used_material use_scene_copy_request();
	std::string use_effect(const std::string& name, const material_variant& variant);
	bool has_native_effect(const std::string& name);
	bool refracts_scene(const std::string& name);
	bool has_h1_techset(const std::string& name);
	void dump_custom(const std::string& name, const std::string& techset, const std::function<void(zonetool::h1::Material*, utils::memory::allocator&)>& fill);
	void dump_load_zone(const std::string& map_name, const GfxImage* load_image);
	void finish();
	std::array<float, 3> get_sky_rotation_angles();
	std::optional<std::string> dump_sky_image(const GfxImage* image);
	std::optional<std::uint8_t> find_camera_region(const std::string& name);
	std::uint8_t find_world_vert_format(const std::string& name);
	bool is_occluder(const std::string& name);
	std::uint64_t convert_surface_type_bits(std::uint64_t iw7_bits);
}
