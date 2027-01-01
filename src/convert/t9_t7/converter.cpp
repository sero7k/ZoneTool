#include <std_include.hpp>
#include "converter.hpp"
#include "assets/bone_names.hpp"

#include <t7/zone/loader.hpp>
#include <t9/zone/loader.hpp>

#include <game.hpp>
#include <io/game_files.hpp>
#include <io/output_cache.hpp>
#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace zonetool::t9::converter::t7
{
	namespace
	{
		struct written_asset
		{
			zonetool::t7::XAssetType type;
			std::string name;
			std::vector<std::string> references;
		};

		std::vector<written_asset> written_assets;
		std::set<std::string> run_time_models;
		std::set<std::pair<zonetool::t7::BGCacheTypes, std::string>> stock_run_time_assets;
		std::unordered_set<std::string> written;
		native_collision collision;
		std::string source_game = "Black Ops Cold War";

		std::vector<std::string> find_names(const std::string& data)
		{
			std::vector<std::string> names;
			std::size_t start = 0;
			for (auto i = 0u; i <= data.size(); i++)
			{
				if (i < data.size() && data[i] >= ' ' && data[i] <= '~' && data[i] != '"')
				{
					continue;
				}

				if (i - start >= 3)
				{
					auto name = data.substr(start, i - start);
					names.emplace_back(name.starts_with(',') ? name.substr(1) : name);
				}

				start = i + 1;
			}

			return names;
		}

		bool is_filtered_type(const zonetool::t7::XAssetType type)
		{
			return type == zonetool::t7::ASSET_TYPE_IMAGE || type == zonetool::t7::ASSET_TYPE_XMODELMESH || type == zonetool::t7::ASSET_TYPE_MATERIAL
				|| type == zonetool::t7::ASSET_TYPE_XMODEL;
		}

		int get_csv_order(const zonetool::t7::XAssetType type) // the T7 writer inlines a referenced asset listed after its user
		{
			switch (type)
			{
			case zonetool::t7::ASSET_TYPE_TECHNIQUE_SET: return 0;
			case zonetool::t7::ASSET_TYPE_IMAGE: return 1;
			case zonetool::t7::ASSET_TYPE_XMODELMESH: return 2;
			case zonetool::t7::ASSET_TYPE_MATERIAL: return 3;
			case zonetool::t7::ASSET_TYPE_XMODEL: return 4;
			case zonetool::t7::ASSET_TYPE_KEYVALUEPAIRS: return 5;
			case zonetool::t7::ASSET_TYPE_SANIM: return 5;
			case zonetool::t7::ASSET_TYPE_LOCALIZE_ENTRY: return 6;
			case zonetool::t7::ASSET_TYPE_MAP_ENTS: return 7;
			case zonetool::t7::ASSET_TYPE_COMWORLD: return 8;
			case zonetool::t7::ASSET_TYPE_CLIPMAP: return 9;
			case zonetool::t7::ASSET_TYPE_GAMEWORLD: return 10;
			case zonetool::t7::ASSET_TYPE_GFXWORLD: return 11;
			default: return 12;
			}
		}

		bool is_root(const written_asset& asset)
		{
			if (!is_filtered_type(asset.type))
			{
				return true;
			}

			return asset.name.starts_with("mc/mtl_skybox_") || asset.name.starts_with("compass_map_") || asset.name.starts_with("skybox_");
		}
	}

	void set_native_collision(native_collision source)
	{
		collision = std::move(source);
	}

	const native_collision& get_native_collision()
	{
		return collision;
	}

	void set_source_game(const std::string& name)
	{
		source_game = name;
	}

	bool mark_written(const zonetool::t7::XAssetType type, const std::string& name)
	{
		return written.emplace(std::format("{},{}", static_cast<int>(type), name)).second;
	}

	namespace
	{
		std::string lost_parts;

		bool is_map_part(const zonetool::t7::XAssetType type) // a zone without one of them still builds
		{
			return type == zonetool::t7::ASSET_TYPE_GFXWORLD || type == zonetool::t7::ASSET_TYPE_CLIPMAP || type == zonetool::t7::ASSET_TYPE_COMWORLD
				|| type == zonetool::t7::ASSET_TYPE_GAMEWORLD || type == zonetool::t7::ASSET_TYPE_MAP_ENTS;
		}
	}

	void write_asset(const zonetool::t7::XAssetType type, void* header, const std::string& name)
	{
		try
		{
			const auto data = zonetool::t7::write_converted_asset_file({type, header});

			filesystem::file file(zonetool::t7::get_asset_file_path(type, name));
			file.open("wb");
			file.write(data);
			file.close();

			written_assets.emplace_back(type, name, type == zonetool::t7::ASSET_TYPE_IMAGE ? std::vector<std::string>{} : find_names(data));
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("Failed to write %s \"%s\": %s", zonetool::t7::type_to_string(type), name.data(), e.what());
			lost_parts += is_map_part(type) ? std::format(" {}", zonetool::t7::type_to_string(type)) : "";
		}
	}

	bool reuse_asset(const zonetool::t7::XAssetType type, const std::string& name, const std::uint64_t source)
	{
		if (!is_dump_current(filesystem::get_dump_path() + zonetool::t7::get_asset_file_path(type, name), source))
		{
			return false;
		}

		written_assets.emplace_back(type, name);
		return true;
	}

	void cache_asset(const zonetool::t7::XAssetType type, const std::string& name, const std::uint64_t source)
	{
		update_dump_cache(filesystem::get_dump_path() + zonetool::t7::get_asset_file_path(type, name), source);
	}

	void write_stream(const std::uint64_t key, const std::string& data)
	{
		filesystem::file file(std::format("streams/{:016x}.bin", key));
		file.open("wb");
		file.write(data);
		file.close();
	}

	void dump_xpak_list(const std::string& zone_name)
	{
		utils::memory::allocator allocator;
		auto* pairs = allocator.allocate<zonetool::t7::KeyValuePairs>();
		pairs->name = allocator.duplicate_string(zone_name);
		pairs->numVariables = 1;
		pairs->keyValuePairs = allocator.allocate_array<zonetool::t7::KeyValuePair>(1);
		pairs->keyValuePairs[0].unknown0 = 0x1C4D6; // xpak_read (sub_14264DA10)
		pairs->keyValuePairs[0].value = pairs->name;
		write_asset(zonetool::t7::ASSET_TYPE_KEYVALUEPAIRS, pairs, zone_name);
	}

	void dump_display_name(const std::string& zone_name)
	{
		const auto display_name = utils::flags::get_flag("display_name").value_or(zone_name);
		const auto upper = utils::string::to_upper(zone_name);
		const std::pair<std::string, std::string> entries[] =
		{
			{upper, display_name},
			{upper + "_CAPS", utils::string::to_upper(display_name)},
			{"MPUI_" + upper, display_name},
			{"MPUI_" + upper + "_CAPS", utils::string::to_upper(display_name)},
		};

		for (const auto& [name, value] : entries)
		{
			utils::memory::allocator allocator;
			auto* entry = allocator.allocate<zonetool::t7::LocalizeEntry>();
			entry->name = allocator.duplicate_string(name);
			entry->value = allocator.duplicate_string(value);
			write_asset(zonetool::t7::ASSET_TYPE_LOCALIZE_ENTRY, entry, name);
		}
	}

	void dump_vision(const std::string& zone_name) // the grade is in the LUT, stock maps hold the same neutral vision
	{
		const std::string text = R"(vkTT "6500.000000"
vkTS "0.000000"
vkTC "1.000000 1.000000 1.000000 0.000000"
vkTO "0.000000 0.000000 0.000000"
vkRGB0 "0.000000 0.000000 0.000000"
vkL0 "0.000000"
vkM0 "0.500000"
vkRGB1 "0.229575 0.229575 0.229575"
vkL1 "0.250000"
vkM1 "0.500000"
vkRGB2 "0.464734 0.464734 0.464734"
vkL2 "0.500000"
vkRGB3 "0.722482 0.722482 0.722482"
vkL3 "0.750000"
vkM3 "0.500000"
vkRGB4 "1.000000 1.000000 1.000000"
vkL4 "1.000000"
vkM4 "0.500000"
vkRM "0.000000"
)";
		const auto name = std::format("vision/{}.vision", zone_name);
		zonetool::t7::RawFile vision{name.data(), static_cast<std::int32_t>(text.size()), text.data()};
		write_asset(zonetool::t7::ASSET_TYPE_RAWFILE, &vision, name);
	}

	void dump_language_zone(const std::string& zone_name)
	{
		const auto name = "en_" + zone_name;
		utils::memory::allocator allocator;
		auto* pairs = allocator.allocate<zonetool::t7::KeyValuePairs>();
		pairs->name = allocator.duplicate_string(name);
		write_asset(zonetool::t7::ASSET_TYPE_KEYVALUEPAIRS, pairs, name);

		filesystem::file csv(std::format("zone_source/{}.csv", name));
		csv.open("wb");
		csv.write(std::format("template,en_mp_sector\nkeyvaluepairs,{}\n", name));
		csv.close();
	}

	void dump_workshop_json(const std::string& zone_name)
	{
		const auto title = utils::flags::get_flag("display_name").value_or(zone_name);
		filesystem::file json(std::format("zone_source/{}.workshop.json", zone_name));
		json.open("wb");
		json.write(std::format("{{\n    \"Description\": \"Converted from {} with ZoneTool\",\n    \"FolderName\": \"{}\",\n"
			"    \"PublisherID\": \"{}\",\n    \"Tags\": \"Map,Multiplayer\",\n    \"Title\": \"{}\",\n    \"Type\": \"map\"\n}}\n", source_game, zone_name, xhash(zone_name).value, title)); // BOIII finds a map by this number
		json.close();
	}

	void dump_loading_image(const std::string& zone_name)
	{
		const auto* entry = static_cast<const MapTableEntry*>(db_find_asset(ASSET_TYPE_MAPTABLEENTRY, zone_name));
		if (!entry || !entry->previewImages[1])
		{
			ZONETOOL_WARNING("map table \"%s\": no loading picture", zone_name.data());
			return;
		}

		const auto* picture = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(entry->previewImages[1]->name)));
		const auto folder = std::filesystem::path(filesystem::get_dump_path()) / "zone_source";
		if (!image::write_picture(picture, folder / (zone_name + ".loadingimage.png")) || !image::write_picture(picture, folder / (zone_name + ".previewimage.png")))
		{
			ZONETOOL_WARNING("map table \"%s\": the loading picture cannot be written", zone_name.data());
		}
	}

	void add_run_time_model(const std::string& name)
	{
		run_time_models.emplace(name);
	}

	void add_run_time_asset(const zonetool::t7::BGCacheTypes type, const std::string& name)
	{
		stock_run_time_assets.emplace(type, name);
	}

	std::vector<zonetool::t7::BGCacheInfo> find_run_time_assets(const std::vector<bool>& used)
	{
		std::set<std::string> names[2];
		for (auto i = 0u; i < written_assets.size(); i++)
		{
			const auto type = written_assets[i].type;
			const auto has_effects = type == zonetool::t7::ASSET_TYPE_DESTRUCTIBLEDEF || type == zonetool::t7::ASSET_TYPE_GLASSES;
			if (used[i] && (has_effects || type == zonetool::t7::ASSET_TYPE_MAP_ENTS || type == zonetool::t7::ASSET_TYPE_SCRIPTBUNDLE))
			{
				names[has_effects].insert(written_assets[i].references.begin(), written_assets[i].references.end());
			}
		}

		auto found = stock_run_time_assets;
		for (auto i = 0u; i < written_assets.size(); i++)
		{
			const auto& [type, name, references] = written_assets[i];
			if (!used[i])
			{
				continue;
			}

			if (type == zonetool::t7::ASSET_TYPE_DESTRUCTIBLEDEF)
			{
				found.emplace(zonetool::t7::BGCACHE_DESTRUCTIBLEDEF, name);
			}
			else if (type == zonetool::t7::ASSET_TYPE_FX && names[true].contains(name))
			{
				found.emplace(zonetool::t7::BGCACHE_CLIENT_FX, name);
			}
			else if (type == zonetool::t7::ASSET_TYPE_XMODEL && (names[false].contains(name) || names[true].contains(name) || run_time_models.contains(name)))
			{
				found.emplace(zonetool::t7::BGCACHE_XMODEL, name);
			}
		}

		std::vector<zonetool::t7::BGCacheInfo> result;
		for (const auto& [type, name] : found)
		{
			auto& entry = result.emplace_back();
			entry.type = type;
			name.copy(entry.name, sizeof(entry.name) - 1);
		}

		return result;
	}

	void warn_full_pools(const std::string& zone_name, const std::vector<bool>& used) // a full pool hangs the loading screen
	{
		constexpr std::array<std::pair<zonetool::t7::XAssetType, std::size_t>, 6> free_entries // pools at 0x1493887D8, less what the stock zones of a match hold
		{{
			{zonetool::t7::ASSET_TYPE_XMODEL, 3500},
			{zonetool::t7::ASSET_TYPE_XMODELMESH, 22800},
			{zonetool::t7::ASSET_TYPE_MATERIAL, 5800},
			{zonetool::t7::ASSET_TYPE_TECHNIQUE_SET, 400},
			{zonetool::t7::ASSET_TYPE_IMAGE, 11500},
			{zonetool::t7::ASSET_TYPE_FX, 900},
		}};

		for (const auto& [type, count] : free_entries)
		{
			auto written_count = 0u;
			for (auto i = 0u; i < written_assets.size(); i++)
			{
				written_count += used[i] && written_assets[i].type == type;
			}

			if (type == zonetool::t7::ASSET_TYPE_XMODELMESH && written_count > 10000) // 65536 vertex and index buffers without a check (0x141CE2CE0), 3 or 4 of each mesh
			{
				ZONETOOL_WARNING("zone \"%s\": %u model meshes, BO3 can run out of buffers over 10000", zone_name.data(), written_count);
			}

			if (written_count > count)
			{
				ZONETOOL_WARNING("zone \"%s\": %u assets of type %s, BO3 has room for about %zu", zone_name.data(), written_count, zonetool::t7::type_to_string(type), count);
			}
		}
	}

	void write_csv(const std::string& zone_name)
	{
		if (written_assets.empty())
		{
			return;
		}

		if (!lost_parts.empty())
		{
			throw std::runtime_error(std::format("zone \"{}\" is not usable, not written:{}", zone_name, std::exchange(lost_parts, {})));
		}

		ZONETOOL_INFO("zone \"%s\": %zu materials share an equal one", zone_name.data(), material::count_merged());
		std::unordered_map<std::string, std::vector<std::size_t>> by_name;
		for (auto i = 0u; i < written_assets.size(); i++)
		{
			by_name[written_assets[i].name].push_back(i);
		}

		std::vector<bool> used(written_assets.size());
		std::vector<std::size_t> queue;
		for (auto i = 0u; i < written_assets.size(); i++)
		{
			if (is_root(written_assets[i]))
			{
				used[i] = true;
				queue.push_back(i);
			}
		}

		while (!queue.empty())
		{
			const auto index = queue.back();
			queue.pop_back();
			for (const auto& reference : written_assets[index].references)
			{
				const auto found = by_name.find(reference);
				if (found == by_name.end())
				{
					continue;
				}

				for (const auto target : found->second)
				{
					if (!used[target])
					{
						used[target] = true;
						queue.push_back(target);
					}
				}
			}
		}

		std::vector<std::pair<int, std::string>> rows;
		for (auto i = 0u; i < written_assets.size(); i++)
		{
			if (used[i])
			{
				rows.emplace_back(get_csv_order(written_assets[i].type), std::format("{},{}", zonetool::t7::type_to_string(written_assets[i].type), written_assets[i].name));
			}
		}

		auto run_time_assets = find_run_time_assets(used);
		if (!run_time_assets.empty())
		{
			zonetool::t7::BGCache cache{zone_name.data(), run_time_assets.data(), static_cast<std::int32_t>(run_time_assets.size())};
			write_asset(zonetool::t7::ASSET_TYPE_BG_CACHE, &cache, zone_name);
			rows.emplace_back(get_csv_order(zonetool::t7::ASSET_TYPE_BG_CACHE), std::format("{},{}", zonetool::t7::type_to_string(zonetool::t7::ASSET_TYPE_BG_CACHE), zone_name));
			ZONETOOL_INFO("zone \"%s\": %zu models, effects and destructibles for the running game", zone_name.data(), run_time_assets.size());
		}

		warn_full_pools(zone_name, used);
		std::ranges::stable_sort(rows, {}, &std::pair<int, std::string>::first);
		auto text = std::string("template,mp_nuketown_x\n");
		for (const auto& row : rows)
		{
			text += row.second + "\n";
		}

		filesystem::file csv(std::format("zone_source/{}.csv", zone_name));
		csv.open("wb");
		csv.write(text);
		csv.close();

		ZONETOOL_INFO("zone \"%s\": %zu of %zu written assets reach the map", zone_name.data(), rows.size(), written_assets.size());
		written_assets.clear();
		run_time_models.clear();
		written.clear();
	}
}

namespace zonetool::convert::t9_t7
{
	namespace
	{
		const zonetool::t9::Districts* zone_districts = nullptr;
		const zonetool::t9::ClipMap* zone_clip_map = nullptr;
		const zonetool::t9::EntityList* zone_entities = nullptr;
		const zonetool::t9::TriggerList* zone_triggers = nullptr;
		const zonetool::t9::TerrainGfx* zone_terrain = nullptr;
		const zonetool::t9::Glasses* zone_glasses = nullptr;
		const zonetool::t9::NavMesh* zone_navmesh = nullptr;
		const zonetool::t9::NavVolume* zone_navvolume = nullptr;
		const zonetool::t9::StaticLevelFxList* zone_effects = nullptr;
		std::vector<const zonetool::t9::SndBank*> zone_sound_banks;
		std::vector<zonetool::t9::GfxImage*> zone_images;
		std::vector<zonetool::t9::XModel*> zone_models;
		std::vector<const zonetool::t9::Weapon*> zone_weapons;
		std::vector<const zonetool::t9::XAnim*> zone_animations;
		std::vector<const zonetool::t9::XCam*> zone_cameras;

		void dump_listed_assets()
		{
			for (auto* image : zone_images)
			{
				zonetool::t9::converter::t7::image::dump(image);
			}

			for (auto* model : zone_models)
			{
				zonetool::t9::converter::t7::xmodel::dump(model);
			}

			for (const auto* animation : zone_animations)
			{
				zonetool::t9::converter::t7::xanim::dump_body(animation);
			}

			for (const auto* camera : zone_cameras)
			{
				zonetool::t9::converter::t7::xcam::dump(camera);
			}
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case zonetool::t9::ASSET_TYPE_IMAGE:
				zone_images.push_back(static_cast<zonetool::t9::GfxImage*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_MATERIAL:
				if (utils::flags::has_flag("test_material"))
				{
					zonetool::t9::converter::t7::material::dump(static_cast<zonetool::t9::Material*>(header));
				}
				if (utils::flags::has_flag("test_siege"))
				{
					zonetool::t9::converter::t7::material::dump_siege(static_cast<zonetool::t9::Material*>(header));
				}
				break;
			case zonetool::t9::ASSET_TYPE_XMODEL:
				zone_models.push_back(static_cast<zonetool::t9::XModel*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_WEAPON:
				zone_weapons.push_back(static_cast<const zonetool::t9::Weapon*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_XANIM:
				zone_animations.push_back(static_cast<const zonetool::t9::XAnim*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_XCAM:
				zone_cameras.push_back(static_cast<const zonetool::t9::XCam*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_DISTRICTS:
				zone_districts = static_cast<zonetool::t9::Districts*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_CLIP_MAP:
				zone_clip_map = static_cast<zonetool::t9::ClipMap*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_TERRAINGFX:
				zone_terrain = static_cast<zonetool::t9::TerrainGfx*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_ENTITYLIST:
				zone_entities = static_cast<zonetool::t9::EntityList*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_TRIGGERLIST:
				zone_triggers = static_cast<zonetool::t9::TriggerList*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_SOUND_BANK:
				zone_sound_banks.push_back(static_cast<zonetool::t9::SndBank*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_NAVMESH:
				zone_navmesh = static_cast<zonetool::t9::NavMesh*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_NAVVOLUME:
				zone_navvolume = static_cast<zonetool::t9::NavVolume*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_GLASSES:
				zone_glasses = static_cast<zonetool::t9::Glasses*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_STATICLEVELFXLIST:
				zone_effects = static_cast<zonetool::t9::StaticLevelFxList*>(header);
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::t9::converter::t7::material::set_bo3_folder(target_game_path);
		}

		void find_wanted_weapons() // -weapons <name>+<name>
		{
			for (const auto& name : utils::string::split(utils::flags::get_flag("weapons").value_or(""), '+'))
			{
				const auto* weapon = static_cast<const zonetool::t9::Weapon*>(zonetool::db_find_asset(zonetool::t9::ASSET_TYPE_WEAPON, name));
				if (weapon)
				{
					zone_weapons.push_back(weapon);
				}
				else if (!name.empty())
				{
					ZONETOOL_WARNING("weapon \"%s\" is in no loaded zone", name.data());
				}
			}
		}

		void dump_wanted_effects() // -effects <name>+<name>, played by scripts only
		{
			for (const auto& name : utils::string::split(utils::flags::get_flag("effects").value_or(""), '+'))
			{
				const auto* effect = static_cast<const zonetool::t9::FxEffectDef*>(zonetool::db_find_asset(zonetool::t9::ASSET_TYPE_FX, name));
				if (effect)
				{
					zonetool::t9::converter::t7::fx::dump_weapon(effect);
				}
				else if (!name.empty())
				{
					ZONETOOL_WARNING("fx \"%s\" is in no loaded zone", name.data());
				}
			}
		}

		std::vector<std::string> dump_weapons()
		{
			dump_wanted_effects();
			std::vector<std::string> scripts;
			for (const auto* weapon : zone_weapons)
			{
				const zonetool::t9::script_string_scope strings(weapon);
				if (auto script = zonetool::t9::converter::t7::weapon::dump(weapon); !script.empty())
				{
					scripts.emplace_back(std::move(script));
				}
			}

			zonetool::t9::converter::t7::bone_names::clear();
			zone_weapons.clear();
			return scripts;
		}

		void finish(const std::string& zone_name)
		{
			if (zone_districts) // a map takes only the named weapons
			{
				zone_weapons.clear();
			}

			find_wanted_weapons();
			if (!zone_weapons.empty() && !zone_districts)
			{
				dump_weapons();
				zonetool::t9::converter::t7::voice::dump();
				zonetool::t9::converter::t7::sound::dump({}, nullptr, nullptr, nullptr, zone_name);
				zonetool::t9::converter::t7::dump_xpak_list(zone_name);
				zonetool::t9::converter::t7::fx::log_missing_sprites();
				zonetool::t9::converter::t7::write_csv(zone_name);
				zonetool::t9::converter::t7::image::clear();
				return;
			}

			if (!zone_districts) // a map converts what it uses
			{
				dump_listed_assets();
			}

			std::vector<const zonetool::t9::XModel*> models(zone_models.begin(), zone_models.end());
			if (models.empty())
			{
				db_enum_assets(zonetool::t9::ASSET_TYPE_XMODEL, [&](void* header) { models.push_back(static_cast<const zonetool::t9::XModel*>(header)); });
			}

			zonetool::t9::converter::t7::xmodel::check_skeletons(models);
			zonetool::t9::converter::t7::xmodel::limit_lods(models);
			zone_images.clear();
			zone_models.clear();
			zone_animations.clear();
			zone_cameras.clear();
			zonetool::t9::converter::t7::map_rules::set_map(zone_name, zone_districts ? zonetool::t9::converter::t7::gfxworld::find_world(zone_districts) : nullptr);
			const auto& native = zonetool::t9::converter::t7::get_native_collision();
			const auto panes = native.build ? native.panes : zonetool::t9::converter::t7::glasses::find_panes(zone_glasses, zone_clip_map, zone_name);
			std::vector<const zonetool::t9::ClipMapMesh*> submodels;
			for (const auto& pane : panes)
			{
				submodels.push_back(pane.mesh);
			}

			const auto brush_entities = native.build ? native.brush_entities : zonetool::t9::converter::t7::mapents::find_brush_entities(zone_entities, zone_clip_map,
				static_cast<std::uint32_t>(submodels.size() + 1), zone_name);
			std::vector<const zonetool::t9::ClipMapMesh*> brush_meshes;
			for (const auto& model : native.brush_models)
			{
				brush_meshes.push_back(&model);
			}

			for (const auto& brush : native.build ? std::vector<zonetool::t9::converter::t7::mapents::brush_entity>{} : brush_entities)
			{
				if (brush.brush_model == submodels.size() + 1)
				{
					submodels.push_back(brush.mesh);
					brush_meshes.push_back(brush.mesh);
				}
			}

			std::vector<zonetool::t9::converter::t7::navmesh::jump> jumps;
			if (zone_districts)
			{
				zonetool::t9::converter::t7::prop_list::dump(zone_districts, zone_entities);
				zonetool::t9::converter::t7::sea::set_world(zone_districts);
				zonetool::t9::converter::t7::fx::set_world(zonetool::t9::converter::t7::gfxworld::find_world(zone_districts));
				const auto light_count = zonetool::t9::converter::t7::comworld::dump(zone_districts, zone_effects, zone_name);
				zonetool::t9::converter::t7::gfxworld::dump(zone_districts, zone_name, light_count, zone_clip_map ? zone_clip_map->regionList : nullptr, zone_terrain, zone_clip_map, zone_entities, zone_navmesh, panes, brush_meshes);
				zonetool::t9::converter::t7::minimap::dump(zone_districts, zone_entities, zone_clip_map ? zone_clip_map->regionList : nullptr,
					zonetool::t9::converter::t7::material::find_terrain_material(zone_terrain), zone_name);
				zonetool::t9::converter::t7::navmesh::dump(zone_navvolume, zone_name);
			}

			std::optional<zonetool::t9::converter::t7::clipmap::ground_query> ground;
			if (native.build)
			{
				ground = native.build(zone_name);
			}
			else if (zone_clip_map)
			{
				ground = zonetool::t9::converter::t7::clipmap::dump(zone_clip_map, zone_terrain, submodels,
					zonetool::t9::converter::t7::placed_models::find_all(zone_districts, zone_entities),
					zonetool::t9::converter::t7::mapents::find_minimap_frame(zone_entities), zone_name);
			}

			const auto reference = ground ? zonetool::t9::converter::t7::reference_map::load(
				zonetool::t9::converter::t7::mapents::find_objectives(zone_entities, zone_triggers), *ground, zone_name) : std::nullopt;
			if (zone_districts)
			{
				zonetool::t9::converter::t7::script::dump(native.build ? native.ladders : zonetool::t9::converter::t7::clipmap::find_ladders(zone_clip_map),
					zonetool::t9::converter::t7::mapents::find_flag_rings(zone_triggers),
					reference ? reference->end_camera : zonetool::t9::converter::t7::reference_map::dump_end_camera("mp_sector"),
					!zonetool::t9::converter::t7::mapents::find_destructible_vehicles(zone_entities).empty(),
					zonetool::t9::converter::t7::train::make_scripts(zone_entities, zone_effects, zone_name),
					zonetool::t9::converter::t7::scene_props::find_event_script(), zonetool::t9::converter::t7::mapents::find_zip_lines(zone_entities),
					dump_weapons(), zonetool::t9::converter::t7::voice::dump(), zone_name);
				jumps = zonetool::t9::converter::t7::navmesh::dump(zone_navmesh, reference ? reference->climbs : std::vector<zonetool::t9::converter::t7::navmesh::climb>{}, zone_name);
				zonetool::t9::converter::t7::navmesh::dump_path_nodes(jumps, reference ? reference->path_nodes : std::vector<zonetool::t9::converter::t7::navmesh::path_node>{}, zone_name);
			}

			if (zone_entities)
			{
				auto effects = zonetool::t9::converter::t7::fx::dump_placed(zone_effects, zone_name);
				const auto lights = zonetool::t9::converter::t7::light_effects::dump_flickering(zonetool::t9::converter::t7::comworld::find_lighting(zone_districts), zone_effects, zone_name);
				effects.insert(effects.end(), lights.begin(), lights.end());
				const auto animated_scenes = zonetool::t9::converter::t7::scene_props::dump(zone_entities);
				zonetool::t9::converter::t7::mapents::dump(zone_entities, zone_triggers, ground ? &*ground : nullptr, panes, brush_entities, effects, jumps, animated_scenes, reference ? &*reference : nullptr,
					zonetool::t9::converter::t7::lens_flare::dump_sun(zone_districts), zone_name);
			}

			zonetool::t9::converter::t7::glasses::dump(zone_glasses, panes, zone_name);
			zonetool::t9::converter::t7::sound::dump(zone_sound_banks, zone_entities, zone_triggers, zone_glasses, zone_name);
			zone_sound_banks.clear();
			zone_districts = nullptr;
			zone_clip_map = nullptr;
			zone_glasses = nullptr;
			zone_navmesh = nullptr;
			zone_navvolume = nullptr;
			zone_effects = nullptr;
			zone_entities = nullptr;
			zone_triggers = nullptr;
			zone_terrain = nullptr;
			zonetool::t9::converter::t7::dump_xpak_list(zone_name);
			zonetool::t9::converter::t7::fx::log_missing_sprites();
			zonetool::t9::converter::t7::dump_display_name(zone_name);
			zonetool::t9::converter::t7::dump_vision(zone_name);
			zonetool::t9::converter::t7::write_csv(zone_name);
			zonetool::t9::converter::t7::dump_language_zone(zone_name);
			zonetool::t9::converter::t7::dump_workshop_json(zone_name);
			zonetool::t9::converter::t7::dump_loading_image(zone_name);
			zonetool::t9::converter::t7::image::clear();
			zonetool::t9::converter::t7::material::log_mismatches();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			std::vector<std::string> zones{"core_bootstrap", "core_common", "mp_common", "ww_core_bootstrap", "ww_core_common", "ww_mp_common", "ww_" + zone_name, "techset_core_bootstrap",
				"techset_core_common", "1080_core_common", "techset_" + zone_name};
			if (const auto lines = "en_" + zone_name; game_files::find_zone(lines)) // spoken lines of the map
			{
				zones.emplace_back(lines);
			}

			if (utils::flags::has_flag("voices"))
			{
				zones.emplace_back("en_core_common");
			}

			return zones;
		}
	}

	const converter& definition()
	{
		static const converter t9_t7
		{
			.source = "t9",
			.target = "t7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t9_t7;
	}
}
