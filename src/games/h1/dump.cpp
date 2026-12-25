#include <std_include.hpp>
#include "h1.hpp"
#include "zone/loader.hpp"
#include <zone/reference_zone.hpp>

#include <game.hpp>
#include <parallel.hpp>
#include <timing.hpp>
#include <utils/flags.hpp>

namespace zonetool::h1
{
	std::unordered_set<std::pair<std::uint32_t, std::string>, pair_hash<std::uint32_t, std::string>> ignore_assets;

	namespace
	{
		constexpr const char* asset_type_names[]
		{
			"physpreset",
			"phys_collmap",
			"physwaterpreset",
			"phys_worldmap",
			"physconstraint",
			"xanim",
			"xmodelsurfs",
			"xmodel",
			"material",
			"computeshader",
			"vertexshader",
			"hullshader",
			"domainshader",
			"pixelshader",
			"vertexdecl",
			"techset",
			"image",
			"sound",
			"soundsubmix",
			"sndcurve",
			"lpfcurve",
			"reverbsendcurve",
			"sndcontext",
			"loaded_sound",
			"col_map_mp",
			"com_map",
			"glass_map",
			"aipaths",
			"vehicle_track",
			"map_ents",
			"fx_map",
			"gfx_map",
			"lightdef",
			"ui_map",
			"menufile",
			"menu",
			"animclass",
			"localize",
			"attachment",
			"weapon",
			"snddriverglobals",
			"fx",
			"impactfx",
			"surfacefx",
			"aitype",
			"mptype",
			"character",
			"xmodelalias",
			"rawfile",
			"scriptfile",
			"stringtable",
			"leaderboarddef",
			"virtualleaderboarddef",
			"structureddatadef",
			"ddl",
			"proto",
			"tracer",
			"vehicle",
			"addon_map_ents",
			"netconststrings",
			"reverbpreset",
			"luafile",
			"scriptable",
			"equipsndtable",
			"vectorfield",
			"dopplerpreset",
			"particlesimanimation",
			"laser",
			"skeletonscript",
			"clut",
			"ttf",
		};

		static_assert(std::size(asset_type_names) == ASSET_TYPE_COUNT);

		void dump_asset(const loaded_asset& asset)
		{
			switch (asset.type)
			{
#define DUMP_ASSET(type, asset_class, struct_name) \
			case type: \
				asset_class::dump(static_cast<struct_name*>(asset.header)); \
				break;
				H1_ASSETS(DUMP_ASSET)
#undef DUMP_ASSET
			default:
				break;
			}
		}

		bool is_dumped_type(const XAssetType type)
		{
			return type != ASSET_TYPE_VERTEXDECL;
		}

		enum class map_zone_dump
		{
			none,
			referenced,
			all,
		};

		struct map_zone
		{
			std::string name;
			map_zone_dump dump;
		};

		struct map_asset_list
		{
			std::vector<loaded_asset> assets;
			std::unordered_map<std::pair<std::uint32_t, std::string>, std::size_t, pair_hash<std::uint32_t, std::string>> indices;

			void add(const loaded_asset& asset)
			{
				const auto [entry, inserted] = this->indices.try_emplace({asset.type, get_asset_name(asset.type, asset.header)},
					this->assets.size());
				if (inserted)
				{
					this->assets.emplace_back(asset);
				}
				else if (!asset.referenced)
				{
					this->assets[entry->second] = asset;
				}
			}

			bool is_last_copy(const loaded_asset& asset) const
			{
				const auto entry = this->indices.find({asset.type, get_asset_name(asset.type, asset.header)});
				return entry != this->indices.end() && this->assets[entry->second].header == asset.header;
			}
		};

		std::vector<map_zone> map_zones(const std::string& map, const converter* converter)
		{
			const std::string suffix = map.starts_with("mp_") ? "_mp" : "";
			std::vector<map_zone> zones
			{
				{"code_post_gfx" + suffix, map_zone_dump::referenced},
				{"techsets_common" + suffix, map_zone_dump::referenced},
				{"common" + suffix, map_zone_dump::referenced},
				{"patch_common" + suffix, map_zone_dump::referenced},
				{"techsets_common_core_mp", map_zone_dump::referenced},
				{"techsets_" + map, map_zone_dump::all},
				{"eng_" + map, map_zone_dump::all},
				{map + "_path", map_zone_dump::all},
				{map + "_load", map_zone_dump::all},
				{map, map_zone_dump::all},
				{"eng_patch_" + map, map_zone_dump::all},
				{"patch_" + map, map_zone_dump::all},
			};

			if (!converter || !converter->required_zones)
			{
				return zones;
			}

			std::vector<map_zone> required_zones;
			for (auto& name : converter->required_zones(map))
			{
				if (std::ranges::find(zones, name, &map_zone::name) == zones.end())
				{
					required_zones.emplace_back(std::move(name), map_zone_dump::none);
				}
			}

			const auto map_start = std::ranges::find(zones, map_zone_dump::all, &map_zone::dump);
			zones.insert(map_start, required_zones.begin(), required_zones.end());
			return zones;
		}

		bool is_map_vision(const loaded_asset& asset, const std::string& map)
		{
			return asset.type == ASSET_TYPE_RAWFILE && !asset.referenced
				&& get_asset_name(asset.type, asset.header) == "vision/" + map + ".vision";
		}

		std::unordered_set<const void*> collect_map_references(const std::vector<std::pair<std::unique_ptr<loaded_zone>, map_zone_dump>>& zones)
		{
			std::unordered_set<const void*> references;
			for (const auto& [zone, dump] : zones)
			{
				for (const auto& asset : zone->assets)
				{
					if (dump == map_zone_dump::all && asset.referenced)
					{
						references.insert(asset.header);
					}
				}
			}

			return references;
		}

		bool is_map_zone_asset(const loaded_asset& asset, const map_zone_dump dump, const std::unordered_set<const void*>& references)
		{
			if (asset.referenced || !is_dumped_type(asset.type))
			{
				return false;
			}

			return dump == map_zone_dump::all || (dump == map_zone_dump::referenced && references.contains(asset.header));
		}

		void dump_zone_asset(const loaded_asset& asset, const converter* converter)
		{
			try
			{
				if (converter)
				{
					converter->dump_asset(asset.type, asset.header);
				}
				else
				{
					dump_asset(asset);
				}
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("Failed to dump %s \"%s\": %s", type_to_string(asset.type),
					get_asset_name(asset.type, asset.header), e.what());
			}
		}

		std::string asset_csv(const std::vector<loaded_asset>& assets)
		{
			std::string text;
			for (const auto& asset : assets)
			{
				text += std::format("{},{}{}\n", type_to_string(asset.type),
					asset.referenced ? "," : "", get_asset_name(asset.type, asset.header));
			}

			return text;
		}

		void write_asset_csv(const std::string& name, const std::vector<loaded_asset>& assets, const converter* converter)
		{
			const auto text = asset_csv(assets);

			const auto write = [&](const std::string& file_name)
			{
				filesystem::file csv(file_name);
				csv.open("wb");
				csv.write(text);
				csv.close();
			};

			write(name + ".csv");
			if (converter)
			{
				write(std::format("{}.{}.csv", name, converter->source));
			}
		}

		std::vector<std::unique_ptr<loaded_zone>> load_required_zones(const converter* converter, const std::filesystem::path& zone_path)
		{
			std::vector<std::unique_ptr<loaded_zone>> zones;
			if (!converter)
			{
				return zones;
			}

			const auto zone_name = zone_path.stem().string();
			const auto names = converter->required_zones ? converter->required_zones(zone_name) : std::vector<std::string>{};
			for (const auto& name : names)
			{
				if (name == zone_name)
				{
					continue;
				}

				const auto path = game_files::find_zone(name);
				if (!path)
				{
					ZONETOOL_WARNING("Required zone \"%s\" not found", name.data());
					continue;
				}

				ZONETOOL_INFO("Loading required zone \"%s\"...", name.data());
				zones.emplace_back(load_zone(*path));
			}

			reference_zone::load(zones, zone_name, [](const std::string& name) { return game_files::find_zone(name); },
				[](const std::filesystem::path& path) { return load_zone(path); });

			return zones;
		}

		std::unordered_set<const void*> collect_techset_zone_headers(const std::vector<std::unique_ptr<loaded_zone>>& zones,
			const std::filesystem::path& zone_path)
		{
			std::unordered_set<const void*> headers;
			const auto techset_zone = std::ranges::find(zones, "techsets_" + zone_path.stem().string(), [](const auto& zone)
			{
				return zone->name;
			});

			if (techset_zone == zones.end())
			{
				return headers;
			}

			for (const auto& asset : (*techset_zone)->assets)
			{
				if (!asset.referenced)
				{
					headers.insert(asset.header);
				}
			}

			return headers;
		}

		bool is_weapon_model_zone(const std::string& zone_name)
		{
			return zone_name.starts_with("mp_vm_") || zone_name.starts_with("mp_wm_");
		}

		bool is_dumped_reference(const loaded_asset& asset, const std::string& zone_name,
			const std::unordered_set<const void*>& techset_zone_headers, const converter* converter)
		{
			if (techset_zone_headers.contains(asset.header))
			{
				return true;
			}

			return converter && asset.type == ASSET_TYPE_MATERIAL && is_weapon_model_zone(zone_name);
		}

		void dump_assets_batched(const std::vector<const loaded_asset*>& items, const converter* converter,
			timing::accumulator& asset_acc, const timing::scoped_timer& total_timer)
		{
			const bool verbose_timings = utils::flags::has_flag("timings");
			auto last_progress = timing::clock::now();
			const auto total_assets = items.size();

			std::vector<const loaded_asset*> image_items;
			std::vector<const loaded_asset*> material_items;
			std::vector<const loaded_asset*> comworld_items;
			std::vector<const loaded_asset*> gfxworld_items;
			std::vector<const loaded_asset*> xmodel_items;
			std::vector<const loaded_asset*> xsurf_items;
			std::vector<const loaded_asset*> other_items;
			image_items.reserve(total_assets / 4);
			material_items.reserve(total_assets / 4);
			xmodel_items.reserve(total_assets / 8);
			xsurf_items.reserve(total_assets / 4);
			other_items.reserve(total_assets / 4);
			for (const auto* asset : items)
			{
				if (converter)
				{
					if (asset->type == ASSET_TYPE_IMAGE)
					{
						image_items.push_back(asset);
						continue;
					}
					if (asset->type == ASSET_TYPE_MATERIAL)
					{
						material_items.push_back(asset);
						continue;
					}
					if (asset->type == ASSET_TYPE_COMWORLD)
					{
						comworld_items.push_back(asset);
						continue;
					}
					if (asset->type == ASSET_TYPE_GFXWORLD)
					{
						gfxworld_items.push_back(asset);
						continue;
					}
					if (asset->type == ASSET_TYPE_XMODEL)
					{
						xmodel_items.push_back(asset);
						continue;
					}
					if (asset->type == ASSET_TYPE_XMODEL_SURFS)
					{
						xsurf_items.push_back(asset);
						continue;
					}
				}
				other_items.push_back(asset);
			}

			const auto run_parallel_type = [&](const std::vector<const loaded_asset*>& list, const char* type_name, const std::size_t grain)
			{
				if (list.empty())
				{
					return;
				}
				const timing::scoped_bucket b(asset_acc, type_name);
				zonetool::parallel::for_each(list.size(), grain, [&](const std::size_t begin, const std::size_t end)
				{
					for (auto i = begin; i < end; i++)
					{
						dump_zone_asset(*list[i], converter);
					}
				});
			};

			run_parallel_type(image_items, "image", 1);

			for (const auto* asset : comworld_items)
			{
				const timing::scoped_bucket ab(asset_acc, type_to_string(asset->type));
				dump_zone_asset(*asset, converter);
			}

			std::exception_ptr gfx_exception;
			std::thread gfx_thread;
			if (!gfxworld_items.empty())
			{
				gfx_thread = std::thread([&]()
				{
					try
					{
						for (const auto* asset : gfxworld_items)
						{
							const timing::scoped_bucket ab(asset_acc, type_to_string(asset->type));
							dump_zone_asset(*asset, converter);
						}
					}
					catch (...)
					{
						gfx_exception = std::current_exception();
					}
				});
			}

			run_parallel_type(material_items, "material", 1);

			for (std::size_t pos = 0; pos < other_items.size(); pos++)
			{
				const auto* asset = other_items[pos];
				{
					const timing::scoped_bucket ab(asset_acc, type_to_string(asset->type));
					dump_zone_asset(*asset, converter);
				}

				if (verbose_timings)
				{
					const auto now = timing::clock::now();
					if (std::chrono::duration_cast<std::chrono::seconds>(now - last_progress).count() >= 15)
					{
						last_progress = now;
						ZONETOOL_INFO("timing: dumped %zu/%zu other assets (last: %s \"%s\", %.1fs elapsed)",
							pos + 1, other_items.size(), type_to_string(asset->type),
							get_asset_name(asset->type, asset->header), total_timer.elapsed_seconds());
					}
				}
			}

			run_parallel_type(xmodel_items, "xmodel", 1);
			run_parallel_type(xsurf_items, "xmodelsurfs", 4);

			if (gfx_thread.joinable())
			{
				gfx_thread.join();
			}
			if (gfx_exception)
			{
				std::rethrow_exception(gfx_exception);
			}
		}

		void prepare_paths(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
		{
			filesystem::set_zone_folder(zone_folder);
			filesystem::set_fastfile_folder(zone_path.parent_path());
			filesystem::set_fastfile(zone_path.stem().string());
			filesystem::set_language("english", "eng");
		}
	}

	const char* type_to_string(const XAssetType type)
	{
		return asset_type_names[type];
	}

	std::int32_t type_to_int(const std::string& type)
	{
		if (type == "col_map_sp")
		{
			return ASSET_TYPE_CLIPMAP;
		}

		for (std::int32_t i = 0; i < ASSET_TYPE_COUNT; i++)
		{
			if (asset_type_names[i] == type)
			{
				return i;
			}
		}

		return -1;
	}

	bool is_valid_asset_type(const std::string& type)
	{
		return type_to_int(type) >= 0;
	}

	XAssetHeader db_find_x_asset_header(const XAssetType type, const char* name, const int create_default)
	{
		return zonetool::db_find_x_asset_header<XAssetHeader>(type, name, create_default);
	}

	XAssetHeader db_find_x_asset_header_safe(const XAssetType type, const std::string& name)
	{
		return zonetool::db_find_x_asset_header_safe<XAssetHeader, XAssetEntry>(type, name);
	}

	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter)
	{
		const auto _ = gsl::finally(db_clear);
		const timing::scoped_timer total_timer("dump_zone");
		timing::accumulator phase_acc;
		timing::accumulator asset_acc;

		prepare_paths(zone_folder, zone_path);
		std::vector<std::unique_ptr<loaded_zone>> required_zones;
		{
			const timing::scoped_bucket b(phase_acc, "load_required_zones");
			required_zones = load_required_zones(converter, zone_path);
		}
		const auto techset_zone_headers = collect_techset_zone_headers(required_zones, zone_path);
		ZONETOOL_INFO("Loading zone \"%s\"...", zone_path.stem().string().data());
		std::unique_ptr<loaded_zone> zone;
		{
			const timing::scoped_bucket b(phase_acc, "load_zone");
			zone = load_zone(zone_path);
		}

		const auto total_assets = zone->assets.size();

		ZONETOOL_INFO("Dumping %zu assets...", total_assets);
		{
			const timing::scoped_bucket dump_loop_b(phase_acc, "dump_assets_loop");
			std::vector<const loaded_asset*> items;
			items.reserve(total_assets);
			for (const auto& asset : zone->assets)
			{
				if ((asset.referenced && !is_dumped_reference(asset, zone->name, techset_zone_headers, converter)) || !is_dumped_type(asset.type))
				{
					continue;
				}
				items.push_back(&asset);
			}
			dump_assets_batched(items, converter, asset_acc, total_timer);
		}

		{
			const timing::scoped_bucket b(phase_acc, "write_asset_csv");
			write_asset_csv(zone->name, zone->assets, converter);
		}
		if (converter && converter->finish)
		{
			const timing::scoped_bucket b(phase_acc, "converter_finish");
			converter->finish(zone->name);
		}
		phase_acc.print_summary("h1 dump_zone phases");
		asset_acc.print_summary("h1 dump_zone by asset type");
		ZONETOOL_INFO("Zone \"%s\" dumped to %s (total %.2fs)", zone->name.data(), filesystem::get_dump_path().data(), total_timer.elapsed_seconds());
	}

	void dump_map(const std::filesystem::path& zone_folder, const std::string& map, const converter* converter, const bool skip_common)
	{
		const auto _ = gsl::finally(db_clear);
		const timing::scoped_timer total_timer("dump_map");
		timing::accumulator phase_acc;
		timing::accumulator asset_acc;

		prepare_paths(zone_folder, map);

		std::vector<std::pair<std::unique_ptr<loaded_zone>, map_zone_dump>> zones;
		{
			const timing::scoped_bucket b(phase_acc, "load_zones");
			for (const auto& [name, dump] : map_zones(map, converter))
			{
				const auto path = game_files::find_zone(name);
				if (!path)
				{
					ZONETOOL_INFO("Zone \"%s\" not found, skipping", name.data());
					continue;
				}

				if (name == map)
				{
					filesystem::set_fastfile_folder(path->parent_path());
				}

				ZONETOOL_INFO("Loading zone \"%s\"...", name.data());
				zones.emplace_back(load_zone(*path), skip_common && dump != map_zone_dump::all ? map_zone_dump::none : dump);
			}
		}

		const auto references = collect_map_references(zones);
		const auto is_dumped = [&](const loaded_asset& asset, const map_zone_dump dump)
		{
			return is_map_vision(asset, map) || is_map_zone_asset(asset, dump, references);
		};

		map_asset_list map_assets;
		for (const auto& [zone, dump] : zones)
		{
			for (const auto& asset : zone->assets)
			{
				if (is_dumped(asset, dump) || dump == map_zone_dump::all)
				{
					map_assets.add(asset);
				}
			}
		}

		std::vector<const loaded_asset*> items;
		for (const auto& [zone, dump] : zones)
		{
			for (const auto& asset : zone->assets)
			{
				if (is_dumped(asset, dump) && map_assets.is_last_copy(asset))
				{
					items.push_back(&asset);
				}
			}
		}

		ZONETOOL_INFO("Dumping %zu map assets...", items.size());
		{
			const timing::scoped_bucket b(phase_acc, "dump_assets_loop");
			dump_assets_batched(items, converter, asset_acc, total_timer);
		}

		{
			const timing::scoped_bucket b(phase_acc, "write_asset_csv");
			write_asset_csv(map, map_assets.assets, converter);
		}
		if (converter && converter->finish)
		{
			const timing::scoped_bucket b(phase_acc, "converter_finish");
			converter->finish(map);
		}
		phase_acc.print_summary("h1 dump_map phases");
		asset_acc.print_summary("h1 dump_map by asset type");
		ZONETOOL_INFO("Map \"%s\" dumped to %s (total %.2fs)", map.data(), filesystem::get_dump_path().data(), total_timer.elapsed_seconds());
	}

	void dump_asset(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const std::string& type_name,
		const std::string& name, const converter* converter)
	{
		const auto type = type_to_int(type_name);
		if (type < 0)
		{
			throw std::runtime_error(std::format("unknown asset type \"{}\"", type_name));
		}

		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		const auto required_zones = load_required_zones(converter, zone_path);
		const auto techset_zone_headers = collect_techset_zone_headers(required_zones, zone_path);
		const auto zone = load_zone(zone_path);

		std::vector<const loaded_asset*> assets;
		for (const auto& entry : zone->assets)
		{
			const auto held = !entry.referenced || techset_zone_headers.contains(entry.header);
			if (entry.type == type && held && (name == "*" || name == get_asset_name(entry.type, entry.header)))
			{
				assets.emplace_back(&entry);
			}
		}

		if (assets.empty())
		{
			throw std::runtime_error(std::format("{} \"{}\" is not in zone \"{}\"", type_name, name, zone->name));
		}

		filesystem::set_dump_folder("assets");
		for (const auto* asset : assets)
		{
			if (converter)
			{
				converter->dump_asset(asset->type, asset->header);
			}
			else
			{
				dump_asset(*asset);
			}
		}

		if (converter && converter->finish)
		{
			converter->finish(zone->name);
		}

		ZONETOOL_INFO("%s \"%s\" dumped to %s", type_name.data(), name.data(), filesystem::get_dump_path().data());
	}

	void verify_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		load_zone(zone_path);
	}

	std::string list_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		return asset_csv(load_zone(zone_path)->assets);
	}
}
