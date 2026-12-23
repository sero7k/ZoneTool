#include <std_include.hpp>
#include "converter.hpp"

namespace zonetool::t10::converter::sat
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::unordered_set<std::string> csv_row_names;
		std::filesystem::path target_folder;
		std::string current_map;

		void write_csv(const std::string& zone_name)
		{
			std::string text;
			for (const auto& row : csv_rows)
			{
				text += row + "\n";
			}

			filesystem::file file(zone_name + ".csv");
			file.open("wb");
			file.write(text);
			file.close();
			csv_rows.clear();
			csv_row_names.clear();
		}
	}

	const std::filesystem::path& sat_folder()
	{
		return target_folder;
	}

	const std::string& map_name()
	{
		return current_map;
	}

	void add_csv_row(const target::XAssetType type, const std::string_view name)
	{
		if (auto row = std::format("{},{}", target::type_to_string(type), name); csv_row_names.emplace(row).second)
		{
			csv_rows.emplace_back(std::move(row));
		}
	}
}

namespace zonetool::convert::t10_sat
{
	namespace
	{
		namespace converters = zonetool::t10::converter::sat;

		std::map<std::int32_t, std::size_t> skipped_types;
		std::set<std::int32_t> converted_types;

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::t10;
			namespace target = zonetool::sat;

			converted_types.emplace(type);
			switch (type)
			{
#define CONVERT_SAME_LAYOUT(type_, class_, struct_) \
			case source::type_: \
				converters::same_layout_assets::dump<target::class_, target::struct_>(static_cast<source::struct_*>(header), target::type_); \
				break;
			T10_SAT_SAME_LAYOUT_ASSETS(CONVERT_SAME_LAYOUT)
#undef CONVERT_SAME_LAYOUT
#define CONVERT(type_, namespace_, struct_) \
			case source::type_: \
				converters::namespace_::dump(static_cast<source::struct_*>(header)); \
				break;
			T10_SAT_CONVERTED_ASSETS(CONVERT)
#undef CONVERT
			default:
				skipped_types[type]++;
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			converters::target_folder = target_game_path;
		}

		template <typename Asset, typename T>
		void dump_empty(const zonetool::t10::XAssetType source_type, const zonetool::sat::XAssetType target_type, const std::string& zone_name)
		{
			if (converted_types.contains(source_type))
			{
				return;
			}

			T result{};
			result.name = zonetool::sat::xhash(zone_name);
			converters::dump_target<Asset>(target_type, &result);
		}

		void dump_required_assets(const std::string& zone_name)
		{
			namespace source = zonetool::t10;
			namespace target = zonetool::sat;

			if (!converted_types.contains(source::ASSET_TYPE_GFXWORLD))
			{
				return;
			}

			dump_empty<target::vtm_data, target::VtmData>(source::ASSET_TYPE_VTMDATA, target::ASSET_TYPE_VTMDATA, zone_name);
			dump_empty<target::vhm_data, target::VHMData>(source::ASSET_TYPE_VHMDATA, target::ASSET_TYPE_VHMDATA, zone_name);
			dump_empty<target::world_event_data, target::WorldEventData>(source::ASSET_TYPE_WORLD_EVENT_DATA, target::ASSET_TYPE_WORLD_EVENT_DATA, zone_name);
		}

		void finish(const std::string& zone_name)
		{
			dump_required_assets(zone_name);
			for (const auto& [type, count] : skipped_types)
			{
				ZONETOOL_WARNING("%zu %s assets are not converted to SAT", count, zonetool::t10::type_to_string(static_cast<zonetool::t10::XAssetType>(type)));
			}

			skipped_types.clear();
			converted_types.clear();
			converters::techset_catalog::dump_techsets(zone_name);
			converters::write_csv(zone_name);
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			converters::current_map = zone_name;

			if (zone_name.starts_with("techsets_"))
			{
				return {};
			}

			return {"techsets_" + zone_name, "ww_" + zone_name, "eng_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter t10_sat
		{
			.source = "t10",
			.target = "sat",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t10_sat;
	}
}
