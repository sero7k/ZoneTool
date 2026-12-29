#include <std_include.hpp>
#include "t7.hpp"
#include "xpak.hpp"
#include "zone/loader.hpp"
#include "describe.hpp"

#include <game.hpp>
#include <io/game_files.hpp>
#include <io/output_cache.hpp>
#include <utils/flags.hpp>

#include <future>

namespace zonetool::t7
{
	namespace
	{
		constexpr const char* asset_type_names[]
		{
			"physpreset",
			"physconstraints",
			"destructibledef",
			"xanimparts",
			"xmodel",
			"xmodelmesh",
			"material",
			"compute_shader_set",
			"technique_set",
			"image",
			"sound",
			"sound_patch",
			"clipmap",
			"comworld",
			"gameworld",
			"map_ents",
			"gfxworld",
			"light_def",
			"lensflare_def",
			"ui_map",
			"font",
			"fonticon",
			"localize_entry",
			"weapon",
			"weapondef",
			"weapon_variant",
			"weapon_full",
			"cgmedia",
			"playersounds",
			"playerfx",
			"sharedweaponsounds",
			"attachment",
			"attachment_unique",
			"weapon_camo",
			"customization_table",
			"customization_table_fe_images",
			"customization_table_color",
			"snddriver_globals",
			"fx",
			"tagfx",
			"new_lensflare_def",
			"impact_fx",
			"impact_sound",
			"player_character",
			"aitype",
			"character",
			"xmodelalias",
			"rawfile",
			"stringtable",
			"structured_table",
			"leaderboard",
			"ddl",
			"glasses",
			"texturelist",
			"scriptparsetree",
			"keyvaluepairs",
			"vehicledef",
			"addon_map_ents",
			"tracer",
			"slug",
			"surfacefx_table",
			"surfacesounddef",
			"footstep_table",
			"entityfximpacts",
			"entitysoundimpacts",
			"zbarrier",
			"vehiclefxdef",
			"vehiclesounddef",
			"typeinfo",
			"scriptbundle",
			"scriptbundlelist",
			"rumble",
			"bulletpenetration",
			"locdmgtable",
			"aimtable",
			"animselectortableset",
			"animmappingtable",
			"animstatemachine",
			"behaviortree",
			"behaviorstatemachine",
			"ttf",
			"sanim",
			"light_description",
			"shellshock",
			"xcam",
			"bg_cache",
			"texture_combo",
			"flametable",
			"bitfield",
			"attachment_cosmetic_variant",
			"maptable",
			"maptable_loading_images",
			"medal",
			"medaltable",
			"objective",
			"objective_list",
			"umbra_tome",
			"navmesh",
			"navvolume",
			"binaryhtml",
			"laser",
			"beam",
			"streamer_hint"
		};

		static_assert(std::size(asset_type_names) == ASSET_TYPE_COUNT);

		std::string asset_csv(const std::vector<loaded_asset>& assets)
		{
			std::string text;
			for (const auto& asset : assets)
			{
				text += std::format("{},{}\n", type_to_string(asset.type), get_asset_name(asset.type, asset.header));
			}

			return text;
		}

		void write_text_file(const std::string& path, const std::string& text)
		{
			filesystem::file file(path);
			file.open("wb");
			file.write(text);
			file.close();
		}

		std::unordered_set<const void*> get_list_headers(const loaded_zone& zone)
		{
			std::unordered_set<const void*> headers;
			for (auto i = 0; i < zone.list.assetCount; i++)
			{
				headers.insert(zone.list.assets[i].header);
			}

			return headers;
		}

		void write_binary_asset(const loaded_zone& zone, const XAsset& asset, const std::unordered_set<const void*>& list_headers,
			const std::string& name)
		{
			try
			{
				write_text_file(get_asset_file_path(asset.type, name), write_asset_file(zone, asset, list_headers));
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("Failed to write the asset file of %s \"%s\": %s", type_to_string(asset.type), name.data(), e.what());
			}
		}

		void write_script_strings(const loaded_zone& zone)
		{
			auto strings = json::array();
			for (auto i = 0; i < zone.list.stringList.count; i++)
			{
				const auto string = zone.list.stringList.strings[i];
				strings.emplace_back(string ? json(utils::string::dump_hex(string, "")) : json(nullptr));
			}

			write_text_file(std::format("scriptstrings/{}.json", zone.name), strings.dump(1, '\t'));
		}

		void write_depends(const loaded_zone& zone, std::string& csv)
		{
			for (auto i = 0; i < zone.list.dependCount; i++)
			{
				csv += std::format("depend,{}\n", zone.list.depends[i] ? zone.list.depends[i] : "");
			}
		}

		void write_binary_zone(const loaded_zone& zone)
		{
			const auto list_headers = get_list_headers(zone);
			std::unordered_set<const void*> written_headers;
			std::unordered_set<std::string> written_paths;

			auto csv = std::format("scriptstrings,{}\n", zone.name);
			write_depends(zone, csv);
			for (auto i = 0; i < zone.list.assetCount; i++)
			{
				const auto& asset = zone.list.assets[i];
				if (!written_headers.insert(asset.header).second)
				{
					continue;
				}

				auto name = get_asset_name(asset.type, asset.header);
				if (name.empty())
				{
					name = std::format("#{}", i);
				}

				csv += std::format("{},{}\n", type_to_string(asset.type), name);
				if (!written_paths.insert(get_asset_file_path(asset.type, name)).second)
				{
					ZONETOOL_WARNING("%s \"%s\" has the same asset file as an asset before it", type_to_string(asset.type), name.data());
					continue;
				}

				write_binary_asset(zone, asset, list_headers, name);
			}

			write_script_strings(zone);
			write_text_file(zone.name + ".csv", csv);
		}

		void prepare_paths(const std::filesystem::path& zone_folder, const std::string& fastfile)
		{
			filesystem::set_zone_folder(zone_folder);
			filesystem::set_fastfile(fastfile);
			filesystem::set_language("english", "eng");
		}

		struct zone_load_result
		{
			std::vector<std::unique_ptr<loaded_zone>> required;
			std::unique_ptr<loaded_zone> target;
		};

		zone_load_result load_zones_pipelined(const converter* converter, const std::filesystem::path& zone_path)
		{
			xpak::add_folder(zone_path.parent_path());

			struct pending_zone
			{
				std::string name;
				std::filesystem::path path;
				bool required;
			};

			std::vector<pending_zone> plan;
			const auto zone_name = zone_path.stem().string();
			if (converter && converter->required_zones)
			{
				for (const auto& name : converter->required_zones(zone_name))
				{
					if (name == zone_name)
					{
						continue;
					}

					const auto sibling = zone_path.parent_path() / (name + ".ff");
					const auto path = std::filesystem::is_regular_file(sibling)
						? std::optional{sibling}
						: game_files::find_zone(name);
					if (!path)
					{
						ZONETOOL_WARNING("Required zone \"%s\" not found", name.data());
						continue;
					}

					plan.push_back({name, *path, true});
				}
			}
			plan.push_back({zone_name, zone_path, false});

			zone_load_result result{};
			const auto& fmt = get_xfile_format();
			auto start_read = [&](const std::filesystem::path& p)
			{
				return std::async(std::launch::async, [p, &fmt]()
				{
					return xfile::read(p, fmt);
				});
			};

			std::future<xfile::fastfile> next_file;
			if (!plan.empty())
			{
				next_file = start_read(plan[0].path);
			}

			for (std::size_t i = 0; i < plan.size(); i++)
			{
				auto ff = next_file.get();
				if (i + 1 < plan.size())
				{
					next_file = start_read(plan[i + 1].path);
				}

				if (plan[i].required)
				{
					ZONETOOL_INFO("Loading required zone \"%s\"...", plan[i].name.data());
					result.required.emplace_back(load_zone(plan[i].name, std::move(ff), true));
				}
				else
				{
					ZONETOOL_INFO("Loading zone \"%s\"...", plan[i].name.data());
					result.target = load_zone(plan[i].name, std::move(ff), false);
				}
			}

			return result;
		}
	}

	const char* type_to_string(const XAssetType type)
	{
		return type >= 0 && type < ASSET_TYPE_COUNT ? asset_type_names[type] : "unknown";
	}

	std::int32_t type_to_int(const std::string& type)
	{
		for (std::int32_t i = 0; i < ASSET_TYPE_COUNT; i++)
		{
			if (asset_type_names[i] == type)
			{
				return i;
			}
		}

		return -1;
	}

	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter)
	{
		prepare_paths(zone_folder, zone_path.stem().string());
		const dump_cache_scope cache(filesystem::get_dump_path());
		const auto loaded = load_zones_pipelined(converter, zone_path);
		const auto& zone = loaded.target;

		if (utils::flags::has_flag("describe"))
		{
			describe_zone(*zone);
			return;
		}

		if (converter)
		{
			ZONETOOL_INFO("Converting %zu assets...", zone->assets.size());
			for (const auto& asset : zone->assets)
			{
				try
				{
					converter->dump_asset(asset.type, asset.header);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_ERROR("Failed to convert %s \"%s\": %s", type_to_string(asset.type),
						get_asset_name(asset.type, asset.header).data(), e.what());
				}
			}

			if (converter->finish)
			{
				converter->finish(zone->name);
			}
		}
		else
		{
			ZONETOOL_INFO("Dumping %d assets...", zone->list.assetCount);
			write_binary_zone(*zone);
		}

		ZONETOOL_INFO("Zone \"%s\" dumped to %s", zone->name.data(), filesystem::get_dump_path().data());
	}

	void dump_asset(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const std::string& type_name,
		const std::string& name, const converter* converter)
	{
		const auto type = type_to_int(type_name);
		if (type < 0)
		{
			throw std::runtime_error(std::format("unknown asset type \"{}\"", type_name));
		}

		prepare_paths(zone_folder, zone_path.stem().string());
		const dump_cache_scope cache(filesystem::get_dump_path());
		const auto loaded = load_zones_pipelined(converter, zone_path);
		const auto& zone = loaded.target;

		filesystem::set_dump_folder("assets");
		const auto list_headers = get_list_headers(*zone);
		const auto names = utils::string::split(name, '+');
		auto found = false;
		for (const auto& asset : zone->assets)
		{
			if (asset.type != type || (name != "*" && !std::ranges::contains(names, get_asset_name(asset.type, asset.header))))
			{
				continue;
			}

			if (converter)
			{
				converter->dump_asset(asset.type, asset.header);
			}
			else if (const auto asset_name = get_asset_name(asset.type, asset.header); !asset_name.empty())
			{
				write_binary_asset(*zone, XAsset{asset.type, asset.header}, list_headers, asset_name);
			}

			found = true;
		}

		if (!found)
		{
			throw std::runtime_error(std::format("{} \"{}\" is not in zone \"{}\"", type_name, name, zone->name));
		}

		if (converter && converter->finish)
		{
			converter->finish(name == "*" || names.size() > 1 ? zone->name : name);
		}

		ZONETOOL_INFO("%s \"%s\" dumped to %s", type_name.data(), name.data(), filesystem::get_dump_path().data());
	}

	void verify_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		prepare_paths(zone_folder, zone_path.stem().string());
		load_zone(zone_path);
	}

	std::string list_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		prepare_paths(zone_folder, zone_path.stem().string());
		return asset_csv(load_zone(zone_path)->assets);
	}

	std::string inspect_zone([[maybe_unused]] const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto zone = open_zone(zone_path);

		std::array<std::size_t, ASSET_TYPE_COUNT> counts{};
		for (auto i = 0; i < zone->list.assetCount; i++)
		{
			const auto type = zone->list.assets[i].type;
			if (type < 0 || type >= ASSET_TYPE_COUNT)
			{
				throw std::runtime_error(std::format("asset {} has type {}", i, static_cast<int>(type)));
			}

			counts[type]++;
		}

		auto text = std::format("strings: {}\ndepends: {}\nassets: {}\n", zone->list.stringList.count, zone->list.dependCount,
			zone->list.assetCount);
		for (auto i = 0; i < zone->list.dependCount; i++)
		{
			const auto depend = zone->list.depends[i];
			text += std::format("  depend {}\n", depend ? depend : "");
		}

		for (std::size_t type = 0; type < counts.size(); type++)
		{
			if (counts[type])
			{
				text += std::format("  {:>3} {}: {}\n", type, asset_type_names[type], counts[type]);
			}
		}

		return text;
	}
}
