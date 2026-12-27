#pragma once

#include <h1/zone/loader.hpp>

namespace zonetool::iw7::converter::h1
{
	namespace techset
	{
		struct stock_techset
		{
			std::string zone;
			std::vector<std::uint16_t> techniques;
		};

		struct stock_material
		{
			std::string zone;
			std::string name;
			std::vector<std::uint16_t> blends;
			std::vector<std::uint16_t> techniques;
		};

		struct stock_catalog
		{
			std::unordered_map<std::string, stock_techset> techsets;
			std::unordered_map<std::string, std::string> shaders;
			std::unordered_map<std::string, std::vector<stock_material>> materials;
		};

		struct used_material
		{
			std::string techset;
			std::vector<std::uint16_t> blends;
		};

		struct techset_name
		{
			std::string prefix;
			std::string kind;
			std::unordered_set<std::string> features;
		};

		struct material_state
		{
			std::string techset;
			std::string material;
			std::string stock_material;
		};

		struct world_layers
		{
			std::uint8_t layer_count;
			std::uint8_t normal_count;
		};

		world_layers get_world_layers(const std::string& iw7_techset);
		void set_h1_folder(const std::filesystem::path& folder);
		std::optional<std::string> read_h1_rawfile(const std::string& zone_name, const std::string& name);
		std::string read_h1_pixel_shader(const std::string& name);
		void read_h1_zone(const std::string& zone_name, const std::function<void(const zonetool::h1::loaded_zone&)>& callback);
		void use(const std::string& techset, const std::string& material, const std::vector<std::uint16_t>& source_blends);
		void dump_used(const std::function<void(const std::string&, const zonetool::h1::Material*)>& convert);
		std::optional<std::string> select(const std::string& iw7_techset);
	}
}
