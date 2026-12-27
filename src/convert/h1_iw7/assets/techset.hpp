#pragma once

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace techset
		{
			extern std::unordered_map <std::int32_t, std::int32_t> technique_index_map;

			void dump(zonetool::h1::ComputeShader* asset);
			void dump(zonetool::h1::MaterialVertexShader* asset);
			void dump(zonetool::h1::MaterialHullShader* asset);
			void dump(zonetool::h1::MaterialDomainShader* asset);
			void dump(zonetool::h1::MaterialPixelShader* asset);

			zonetool::iw7::MaterialTechniqueSet* convert(zonetool::h1::MaterialTechniqueSet* asset, utils::memory::allocator& allocator);
			void dump(zonetool::h1::MaterialTechniqueSet* asset);

			void dump_ocean_techsets();
			void dump_ocean_material_data(const std::string& techset_name, const std::string& mat_name,
				const std::vector<std::pair<std::uint32_t, std::array<float, 4>>>& constants);

			struct native_ocean_layout
			{
				std::map<std::tuple<std::uint8_t, std::uint32_t, std::uint32_t>, std::pair<std::uint32_t, std::uint32_t>> rows;
				std::set<std::tuple<std::uint8_t, std::uint32_t, std::uint32_t>> fog_rows;
				std::vector<std::pair<zonetool::iw7::ShaderCodeConstants, std::uint8_t>> stable;
				std::uint32_t vs_stable_size;
				std::optional<std::uint32_t> sky_intensity;
				std::uint32_t fog;
				std::uint32_t fog_sun_consts;
				std::uint32_t fog_sun_dir;
				std::uint32_t fog_color;
				std::uint32_t fog_sun_color;
				std::map<std::uint32_t, std::uint32_t> texture_slots;
				std::map<std::uint32_t, std::uint32_t> sampler_slots;
			};

			std::string native_ocean_techset_name(const std::string& h1_techset);
			bool dump_native_ocean_techset(zonetool::h1::MaterialTechniqueSet* asset, const std::string& name);
			void dump_native_ocean_material_data(zonetool::h1::Material* material, const std::string& techset_name, const std::string& mat_name,
				const std::vector<std::pair<std::uint32_t, std::array<float, 4>>>& constants);

			struct stock_techsets
			{
				std::set<std::string> zones;
				std::set<std::string> names;
			};

			void use_stock_techset(const std::string& name);
			stock_techsets dump_stock_techsets(const std::filesystem::path& iw7_folder);
		}
	}
}