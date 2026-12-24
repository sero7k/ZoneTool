#pragma once

#include <iw7/zone/loader.hpp>

namespace zonetool::iw8::converter::iw7::techset_catalog
{
	struct template_source
	{
		std::string zone;
		std::string material;
	};

	struct catalog_entry
	{
		std::string zone;
		std::array<template_source, 2> templates; // opaque or blended, decal
	};

	struct opened_zone
	{
		std::shared_ptr<database> assets;
		std::unique_ptr<zonetool::iw7::loaded_zone> zone;
	};

	struct techset_template
	{
		std::string zone;
		bool in_common_zone;
		const opened_zone* source;
		zonetool::iw7::Material* material;
	};

	struct world_layer
	{
		bool uses_mask;
		bool uses_height;
		bool multiplies_color;
		bool adds_normal;

		auto operator<=>(const world_layer&) const = default;
	};

	void set_iw7_folder(const std::filesystem::path& folder);
	opened_zone open_zone(const std::string& name);
	std::string get_layered_world_name(const std::vector<world_layer>& layers, bool is_decal);
	const techset_template* find(const std::string& name, bool is_decal);
	void dump_states(const techset_template& stock, const std::string& material_name, unsigned char state_flags);
	void release();
}
