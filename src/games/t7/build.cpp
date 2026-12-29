#include <std_include.hpp>
#include "t7.hpp"
#include "zone/loader.hpp"
#include "xpak.hpp"
#include "sound_files.hpp"
#include "world_cut.hpp"

#include <game.hpp>
#include <formats/csv.hpp>

#include <charconv>
#include <functional>

namespace zonetool::t7
{
	const game& definition();

	namespace
	{
		constexpr std::uint64_t xpak_read_key = 0x1C4D6;

		struct build_context
		{
			std::vector<std::unique_ptr<loaded_zone>> source_zones;
			std::vector<asset_file> asset_files;
			std::vector<const char*> strings;
			std::string strings_zone;
			std::string template_zone;
			std::vector<const char*> depends;
			std::vector<XAsset> assets;
			std::set<std::pair<std::string, std::string>> rows;
			std::string level_name;
			std::string mesh_folder;
			std::vector<world_cut::view> cut_views;
			std::optional<std::size_t> first_optional;
			std::map<std::pair<std::int32_t, std::string>, const void*> named_assets;
			std::unordered_set<const void*> references;
			std::unordered_set<const void*> inserted;
			std::unordered_set<const void*> listed;
			std::unordered_set<const void*> written;
			std::map<std::string, std::uint64_t> source_zone_ids;
			std::map<std::uint64_t, address_range> identities;
			std::map<std::uint64_t, address_range> addresses;
			std::vector<std::filesystem::path> follow_folders;
			std::set<std::pair<std::int32_t, std::string>> stock_assets;
			std::map<std::string, std::string> weapon_names;
			std::map<std::string, std::string> display_names;
			std::string bank_name;
			std::string bank_source;
			std::vector<std::string> bank_users;
			std::optional<std::set<std::string>> strings_used;
			std::vector<XAsset> stream_files;
			std::map<std::pair<std::int32_t, std::string>, void*> stock_stubs;
			utils::memory::allocator allocator;
		};

		std::uint64_t make_identity(const std::uint64_t zone_id, const std::uint64_t block, const std::uint64_t offset)
		{
			return zone_id << 48 | block << 44 | offset;
		}

		std::optional<std::uint64_t> find_target(const std::map<std::uint64_t, address_range>& ranges, const std::uint64_t key)
		{
			auto range = ranges.upper_bound(key);
			if (range == ranges.begin())
			{
				return {};
			}

			--range;
			if (key >= range->second.end)
			{
				return {};
			}

			return range->second.target + (key - range->first);
		}

		std::vector<std::uint8_t> read_source_file(const std::string& path)
		{
			filesystem::file file(path);
			if (!file.exists())
			{
				throw std::runtime_error(std::format("\"{}\" not found", path));
			}

			file.open("rb");
			auto bytes = file.read_bytes(file.size());
			file.close();
			return bytes;
		}

		std::optional<std::filesystem::path> find_follow_file(const build_context& context, const XAssetType type, const std::string& name)
		{
			for (const auto& folder : context.follow_folders)
			{
				if (const auto path = folder / get_asset_file_path(type, name); std::filesystem::is_regular_file(path))
				{
					return path;
				}
			}

			return {};
		}

		std::string read_asset_file(const build_context& context, const XAssetType type, const std::string& name)
		{
			const auto path = get_asset_file_path(type, name);
			if (const auto follow = !filesystem::file(path).exists() ? find_follow_file(context, type, name) : std::nullopt)
			{
				std::ifstream stream(*follow, std::ios::binary);
				return {std::istreambuf_iterator<char>(stream), {}};
			}

			const auto bytes = read_source_file(path);
			return {bytes.begin(), bytes.end()};
		}

		void add_stock_assets(build_context& context, const std::string& path)
		{
			std::ifstream stream(path);
			if (!stream)
			{
				throw std::runtime_error(std::format("asset list \"{}\" not found", path));
			}

			for (std::string line; std::getline(stream, line);)
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				if (const auto comma = line.find(','); comma != std::string::npos && line.find(',', comma + 1) != comma + 1)
				{
					context.stock_assets.emplace(type_to_int(line.substr(0, comma)), line.substr(comma + 1));
				}
			}
		}

		void add_source_zone(build_context& context, const std::string& name)
		{
			const auto path = game_files::find_zone(name);
			if (!path)
			{
				throw std::runtime_error(std::format("zone \"{}\" not found", name));
			}

			ZONETOOL_INFO("Loading zone \"%s\"...", name.data());
			auto& zone = context.source_zones.emplace_back(load_zone(*path));
			for (auto i = 0; i < zone->list.stringList.count; i++)
			{
				context.strings.emplace_back(zone->list.stringList.strings[i]);
			}

			for (auto i = 0; i < zone->list.dependCount; i++)
			{
				context.depends.emplace_back(zone->list.depends[i]);
			}

			for (auto i = 0; i < zone->list.assetCount; i++)
			{
				context.assets.emplace_back(zone->list.assets[i]);
			}

			for (const auto& asset : zone->assets)
			{
				if (const auto asset_name = get_asset_name(asset.type, asset.header); !asset_name.empty())
				{
					context.named_assets.emplace(std::make_pair(asset.type, asset_name), asset.header);
				}
			}
		}

		void add_script_strings(build_context& context, const std::string& name)
		{
			const auto bytes = read_source_file(std::format("scriptstrings/{}.json", name));
			const auto strings = json::parse(bytes.begin(), bytes.end());
			for (const auto& string : strings)
			{
				if (string.is_null())
				{
					context.strings.emplace_back(nullptr);
					continue;
				}

				const auto hex = string.get<std::string>();
				std::string text(hex.size() / 2, '\0');
				for (std::size_t i = 0; i < text.size(); i++)
				{
					std::uint8_t value{};
					if (std::from_chars(hex.data() + i * 2, hex.data() + i * 2 + 2, value, 16).ec != std::errc{})
					{
						throw std::runtime_error(std::format("script string \"{}\" is not hex", hex));
					}

					text[i] = static_cast<char>(value);
				}

				context.strings.emplace_back(context.allocator.duplicate_string(text));
			}

			if (context.strings_zone.empty())
			{
				context.strings_zone = name;
			}
		}

		void add_parsed_asset(build_context& context, const std::string& type_name, const std::string& name)
		{
			const auto type = type_to_int(type_name);
			if (type < 0)
			{
				throw std::runtime_error(std::format("unknown asset type \"{}\"", type_name));
			}

			const auto data = read_asset_file(context, static_cast<XAssetType>(type), name);
			auto& file = context.asset_files.emplace_back(load_asset_file(name, data));
			if (context.strings_used)
			{
				context.strings_used->merge(sound_files::find_strings(file, data));
			}

			const auto zone_id = context.source_zone_ids.emplace(file.source_zone, context.source_zone_ids.size()).first->second;
			for (const auto& chunk : file.chunks)
			{
				const auto address = reinterpret_cast<std::uint64_t>(file.zone->reader->block_address(chunk.block, chunk.offset));
				const auto identity = make_identity(zone_id, chunk.source_block, chunk.source_offset);
				context.identities.emplace(address, address_range{address + chunk.size, identity});
				context.addresses.emplace(identity, address_range{identity + chunk.size, address});
			}

			const auto& asset = file.zone->list.assets[0];
			if (asset.type != type)
			{
				throw std::runtime_error(std::format("{} \"{}\": the asset file holds a {}", type_name, name, type_to_string(asset.type)));
			}

			context.assets.emplace_back(asset);
			if (const auto asset_name = get_asset_name(asset.type, asset.header); !asset_name.empty())
			{
				context.named_assets.insert_or_assign(std::make_pair(type, asset_name), asset.header);
			}

			for (const auto& nested : file.zone->assets)
			{
				if (nested.header != asset.header)
				{
					context.references.insert(nested.header);
				}
			}
		}

		void add_stream_file(build_context& context, const std::string& name, const std::string& xpak)
		{
			auto* pair = context.allocator.allocate<KeyValuePair>();
			pair->unknown0 = xpak_read_key;
			pair->value = context.allocator.duplicate_string(xpak);

			auto* pairs = context.allocator.allocate<KeyValuePairs>();
			pairs->name = context.allocator.duplicate_string(name);
			pairs->numVariables = 1;
			pairs->keyValuePairs = pair;
			context.stream_files.emplace_back(XAsset{ASSET_TYPE_KEYVALUEPAIRS, pairs});
		}

		void parse_csv(build_context& context, const std::string& name)
		{
			csv::parser parser("zone_source\\" + name + ".csv", ',');
			if (!parser.valid())
			{
				throw std::runtime_error(std::format("Could not find csv file \"{}\" to build zone", name));
			}

			const auto rows = parser.get_rows();
			for (auto i = 0; rows && i < parser.get_num_rows(); i++)
			{
				const auto row = rows[i];
				if (!row || row->num_fields < 2 || !row->fields[0] || !row->fields[1])
				{
					continue;
				}

				const std::string command = row->fields[0];
				auto argument = std::string(row->fields[1]);
				if (argument.empty() && row->num_fields > 2 && row->fields[2])
				{
					argument = std::format(",{}", row->fields[2]);
				}

				if (command.empty() || command.starts_with('#') || command.starts_with("//"))
				{
					continue;
				}

				if (command == "zone")
				{
					add_source_zone(context, argument);
				}
				else if (command == "scriptstrings")
				{
					add_script_strings(context, argument);
				}
				else if (command == "template")
				{
					context.template_zone = argument;
				}
				else if (command == "follow")
				{
					context.follow_folders.emplace_back(argument);
				}
				else if (command == "stock")
				{
					add_stock_assets(context, argument);
				}
				else if (command == "rename")
				{
					if (row->num_fields < 4 || argument != "weapon" || !row->fields[2] || !row->fields[3])
					{
						throw std::runtime_error("a rename row is \"rename,weapon,<name>,<new name>\"");
					}

					context.weapon_names.emplace(row->fields[2], row->fields[3]);
				}
				else if (command == "display")
				{
					context.display_names.emplace(argument, row->num_fields > 2 && row->fields[2] ? row->fields[2] : "");
				}
				else if (command == "bank")
				{
					context.bank_name = argument;
				}
				else if (command == "bank_source")
				{
					context.bank_source = argument;
				}
				else if (command == "bank_user")
				{
					context.bank_users.emplace_back(argument);
				}
				else if (command == "xpak")
				{
					add_stream_file(context, name, argument);
				}
				else if (command == "level_name")
				{
					context.level_name = argument;
				}
				else if (command == "world_mesh")
				{
					context.mesh_folder = argument;
				}
				else if (command == "cut_world")
				{
					context.cut_views.emplace_back(world_cut::parse_view(argument));
				}
				else if (command == "keep_used")
				{
					context.first_optional = context.assets.size();
				}
				else if (command == "depend")
				{
					context.depends.emplace_back(context.allocator.duplicate_string(argument));
				}
				else if (context.rows.emplace(command, argument).second)
				{
					add_parsed_asset(context, command, argument);
				}
				else
				{
					ZONETOOL_WARNING("%s \"%s\" is in the csv file more than once, the first row is used", command.data(), argument.data());
				}
			}
		}

		void add_followed_asset(build_context& context, const std::int32_t type, std::string name)
		{
			if (name.empty() || name.starts_with(',') || context.stock_assets.contains({type, name})
				|| !find_follow_file(context, static_cast<XAssetType>(type), name)
				|| !context.rows.emplace(type_to_string(static_cast<XAssetType>(type)), name).second)
			{
				return;
			}

			add_parsed_asset(context, type_to_string(static_cast<XAssetType>(type)), name);
		}

		void follow_references(build_context& context)
		{
			if (context.follow_folders.empty())
			{
				return;
			}

			const auto count = context.asset_files.size();
			for (auto i = 0ull; i < context.asset_files.size(); i++)
			{
				const auto nested = context.asset_files[i].zone->assets;
				const auto root = context.asset_files[i].zone->list.assets[0];
				for (const auto& asset : nested)
				{
					if (asset.header != root.header)
					{
						add_followed_asset(context, asset.type, get_asset_name(asset.type, asset.header));
					}
				}

				if (root.type == ASSET_TYPE_WEAPON)
				{
					const auto* weapon = static_cast<const WeaponVariantDef*>(root.header);
					for (auto j = 0; weapon->anims && j < 197; j++)
					{
						add_followed_asset(context, ASSET_TYPE_XANIMPARTS, weapon->anims[j] ? weapon->anims[j] : "");
					}
				}
			}

			ZONETOOL_INFO("%zu assets followed", context.asset_files.size() - count);
		}

		std::string get_base_name(const std::string& name)
		{
			return name.ends_with("_mp") || name.ends_with("_zm") ? name.substr(0, name.size() - 3) : name;
		}

		std::string get_new_weapon_name(const build_context& context, const char* name)
		{
			if (!name || !*name)
			{
				return {};
			}

			for (const auto* suffix : {"", "_zm", "_mp"}) // alternate weapons are named with and without the mode
			{
				if (const auto found = context.weapon_names.find(std::string(name) + suffix); found != context.weapon_names.end())
				{
					return *suffix ? get_base_name(found->second) : found->second;
				}
			}

			return {};
		}

		std::set<std::string> find_bank_user_strings(const build_context& context)
		{
			std::set<std::string> strings;
			for (const auto& user : context.bank_users)
			{
				build_context users;
				users.follow_folders = context.follow_folders;
				users.stock_assets = context.stock_assets;
				users.strings_used.emplace();
				add_parsed_asset(users, "weapon", user);
				follow_references(users);
				strings.merge(*users.strings_used);
			}

			return strings;
		}

		void limit_bank(build_context& context, SndBank& bank)
		{
			if (!context.bank_users.empty())
			{
				sound_files::keep_aliases(bank, find_bank_user_strings(context), context.allocator);
			}

			if (!context.bank_source.empty())
			{
				sound_files::write_bank_files(bank, context.bank_source, filesystem::get_output_path() + "snd/all/");
			}
		}

		void rename_assets(build_context& context)
		{
			const auto rename = [&context](const char*& field)
			{
				if (const auto name = get_new_weapon_name(context, field); !name.empty())
				{
					field = context.allocator.duplicate_string(name);
				}
			};

			for (const auto& file : context.asset_files)
			{
				const auto& asset = file.zone->list.assets[0];
				if (asset.type == ASSET_TYPE_WEAPON)
				{
					auto* weapon = static_cast<WeaponVariantDef*>(asset.header);
					if (const auto display = context.display_names.find(weapon->name); display != context.display_names.end())
					{
						weapon->displayName = context.allocator.duplicate_string(display->second);
					}

					rename(weapon->altWeapon);
					if (weapon->weapDef)
					{
						rename(weapon->weapDef->DualWieldWeapon);
					}

					if (const auto found = context.weapon_names.find(weapon->name); found != context.weapon_names.end())
					{
						weapon->name = context.allocator.duplicate_string(found->second);
						weapon->baseName = context.allocator.duplicate_string(get_base_name(found->second));
						weapon->sessionMode = found->second.ends_with("_mp") ? 1 : found->second.ends_with("_zm") ? 0 : weapon->sessionMode;
						context.named_assets.insert_or_assign(std::make_pair(asset.type, found->second), asset.header);
					}
				}
				else if (asset.type == ASSET_TYPE_SOUND && !context.bank_name.empty())
				{
					auto* bank = static_cast<SndBank*>(asset.header);
					bank->name = context.allocator.duplicate_string(context.bank_name + ".all");
					bank->unknown8 = context.allocator.duplicate_string(context.bank_name);
					limit_bank(context, *bank);
				}
			}
		}

		void order_assets(build_context& context) // an asset without a row before its user is written inside each user, the game hangs on the second one
		{
			if (!context.source_zones.empty())
			{
				return;
			}

			std::unordered_map<const void*, std::size_t> indices;
			for (auto i = 0ull; i < context.asset_files.size(); i++)
			{
				indices.emplace(context.asset_files[i].zone->list.assets[0].header, i);
			}

			std::vector<XAsset> ordered;
			std::vector<bool> visited(context.asset_files.size());
			const std::function<void(std::size_t)> add = [&](const std::size_t index)
			{
				if (visited[index])
				{
					return;
				}

				visited[index] = true;
				const auto& zone = context.asset_files[index].zone;
				for (const auto& nested : zone->assets)
				{
					const auto used = context.named_assets.find(std::make_pair(nested.type, get_asset_name(static_cast<XAssetType>(nested.type), nested.header)));
					const auto file = used != context.named_assets.end() ? indices.find(used->second) : indices.end();
					if (file != indices.end())
					{
						add(file->second);
					}
				}

				ordered.emplace_back(zone->list.assets[0]);
			};

			auto moved = 0u;
			for (auto i = 0ull; i < context.asset_files.size(); i++)
			{
				const auto count = ordered.size();
				add(i);
				moved += ordered.size() > count + 1 ? static_cast<std::uint32_t>(ordered.size() - count - 1) : 0u;
			}

			ZONETOOL_INFO("%u assets moved before their users", moved);
			context.assets = std::move(ordered);
		}

		void add_asset_file_strings(build_context& context)
		{
			std::unordered_set<std::uint32_t> ids;
			for (const auto string : context.strings)
			{
				ids.insert(SL_GetString(string));
			}

			for (const auto& file : context.asset_files)
			{
				for (const auto id : file.zone->script_strings)
				{
					if (ids.insert(id).second)
					{
						context.strings.emplace_back(SL_ConvertToString(id));
					}
				}
			}
		}

		void link_external_pointers(build_context& context)
		{
			for (auto& file : context.asset_files)
			{
				const auto zone_id = context.source_zone_ids.at(file.source_zone);
				for (const auto& pointer : file.pointers)
				{
					const auto field = reinterpret_cast<void**>(file.zone->reader->block_address(pointer.block, pointer.offset));
					if (const auto target = find_target(context.addresses, make_identity(zone_id, pointer.target_block, pointer.target_offset)))
					{
						*field = reinterpret_cast<void*>(*target);
					}
					else
					{
						ZONETOOL_WARNING("%s: a pointer into the data of a different asset has no target in this zone", file.zone->name.data());
					}
				}
			}
		}

		const void* resolve_reference(build_context& context, const std::int32_t type, const void* header)
		{
			if (!context.references.contains(header))
			{
				return header;
			}

			const auto key = std::make_pair(type, get_asset_name(static_cast<XAssetType>(type), header));
			if (const auto asset = context.named_assets.find(key); asset != context.named_assets.end())
			{
				return asset->second;
			}

			if (!context.stock_assets.contains(key))
			{
				return header;
			}

			auto& stub = context.stock_stubs[key];
			if (!stub)
			{
				stub = context.allocator.allocate_array<std::uint8_t>(get_asset_loader(static_cast<XAssetType>(type)).size);
				set_asset_name(static_cast<XAssetType>(type), stub, context.allocator.duplicate_string("," + key.second));
			}

			return stub;
		}

		void mark_stock_references(build_context& context)
		{
			auto count = 0u;
			for (const auto& file : context.asset_files)
			{
				for (const auto& nested : file.zone->assets)
				{
					const auto type = static_cast<XAssetType>(nested.type);
					const auto name = get_asset_name(type, nested.header);
					if (!context.references.contains(nested.header) || name.empty() || name.starts_with(',')
						|| context.named_assets.contains(std::make_pair(nested.type, name)) || !is_name_stub(type, nested.header))
					{
						continue;
					}

					set_asset_name(type, nested.header, context.allocator.duplicate_string("," + name));
					count++;
				}
			}

			ZONETOOL_INFO("%u references to assets of other zones", count);
		}

		void collect_inserted(build_context& context)
		{
			for (const auto& zone : context.source_zones)
			{
				context.inserted.insert(zone->reader->inserted().begin(), zone->reader->inserted().end());
			}

			for (const auto& file : context.asset_files)
			{
				context.inserted.insert(file.zone->reader->inserted().begin(), file.zone->reader->inserted().end());
			}
		}

		bool is_inserted(const build_context& context, const void* data)
		{
			return context.inserted.contains(data);
		}

		void collect_listed(build_context& context)
		{
			for (const auto& asset : context.assets)
			{
				context.listed.insert(asset.header);
			}
		}

		void check_written_once(build_context& context, const std::int32_t type, const void* header)
		{
			if (context.listed.contains(header) && !context.written.insert(header).second)
			{
				const auto asset_type = static_cast<XAssetType>(type);
				throw std::runtime_error(std::format("{} \"{}\" is written twice", type_to_string(asset_type), get_asset_name(asset_type, header)));
			}
		}

		void write_zone(zone_script_writer& writer, build_context& context)
		{
			std::vector<std::uint32_t> ids;
			ids.reserve(context.strings.size());
			for (const auto string : context.strings)
			{
				ids.emplace_back(SL_GetString(string));
			}

			writer.set_script_strings(ids);

			XAssetList list{};
			list.stringList.count = static_cast<std::int32_t>(context.strings.size());
			list.stringList.strings = context.strings.empty() ? nullptr : context.strings.data();
			list.dependCount = static_cast<std::int32_t>(context.depends.size());
			list.depends = context.depends.empty() ? nullptr : context.depends.data();
			list.assetCount = static_cast<std::int32_t>(context.assets.size());
			list.assets = context.assets.empty() ? nullptr : context.assets.data();
			write_asset_list(writer, list);
		}

		void change_world(build_context& context)
		{
			const auto* name = context.allocator.duplicate_string(context.level_name);
			const auto* base_name = context.allocator.duplicate_string(std::filesystem::path(context.level_name).stem().string());
			for (const auto& asset : context.assets)
			{
				if (!context.mesh_folder.empty() && asset.type == ASSET_TYPE_GFXWORLD)
				{
					world_cut::write_mesh(static_cast<const GfxWorld*>(asset.header), context.mesh_folder);
				}

				if (!context.cut_views.empty() && asset.type == ASSET_TYPE_GFXWORLD)
				{
					world_cut::cut(static_cast<GfxWorld*>(asset.header), context.cut_views, context.allocator);
				}

				if (!context.level_name.empty())
				{
					world_cut::rename_level(asset, name, base_name);
				}
			}
		}

		void drop_unused_assets(build_context& context)
		{
			if (!context.first_optional)
			{
				return;
			}

			std::vector<XAsset> all;
			std::swap(all, context.assets);
			const auto is_optional = [&](const std::size_t i)
			{
				return i >= *context.first_optional && all[i].type != ASSET_TYPE_GFXWORLD && all[i].type != ASSET_TYPE_COMWORLD;
			};

			for (std::size_t i = 0; i < all.size(); i++)
			{
				if (!is_optional(i))
				{
					context.assets.emplace_back(all[i]);
				}
			}

			std::unordered_set<const void*> used;
			zone_script_writer writer(get_zone_layout(), definition().format.block_count, max_zone_size);
			writer.set_inline_asset_writer([&writer](const std::int32_t type, const void* header)
			{
				write_inline_asset(writer, type, header);
			});
			writer.set_asset_resolver([&context, &used](const std::int32_t type, const void* header)
			{
				const auto* asset = resolve_reference(context, type, header);
				used.insert(asset);
				return asset;
			});
			write_zone(writer, context);

			context.assets.clear();
			for (std::size_t i = 0; i < all.size(); i++)
			{
				if (!is_optional(i) || used.contains(all[i].header))
				{
					context.assets.emplace_back(all[i]);
				}
			}

			ZONETOOL_INFO("%zu of %zu optional assets are used", context.assets.size() - *context.first_optional, all.size() - *context.first_optional);
		}

		std::string get_stream_path(const std::uint64_t key)
		{
			return std::format("streams/{:016x}.bin", key);
		}

		std::vector<std::uint64_t> get_stream_keys(const XAsset& asset)
		{
			std::vector<std::uint64_t> keys;
			if (asset.type == ASSET_TYPE_IMAGE)
			{
				const auto* image = static_cast<const GfxImage*>(asset.header);
				for (auto i = 0; image->streaming && i < image->streamedPartCount; i++)
				{
					keys.emplace_back(image->streamedParts[i].xpakEntry.key);
				}
			}
			else if (asset.type == ASSET_TYPE_XMODELMESH)
			{
				const auto* mesh = static_cast<const XModelMesh*>(asset.header);
				if (mesh->shared && mesh->shared->flags & 1)
				{
					keys.emplace_back(mesh->xpakEntry.key);
				}
			}
			else if (asset.type == ASSET_TYPE_GFXWORLD)
			{
				const auto add_key = [&keys](const StreamWrappedBuffer* buffer)
				{
					if (buffer && buffer->mode == SWM_STREAMED)
					{
						keys.emplace_back(buffer->xpakEntry.key);
					}
				};

				const auto* world = static_cast<const GfxWorld*>(asset.header);
				for (auto i = 0u; i < world->sunVolumeCount; i++)
				{
					const auto& volume = world->sunVolumes[i];
					for (auto state = 0; state < 4; state++)
					{
						add_key(volume.reflectionProbes[state].pixelData);
						add_key(volume.probeVolumes[state].pixelData);
						add_key(volume.skyboxes[state].image ? &volume.skyboxes[state].image->pixelData : nullptr);
						add_key(volume.multiResSST[state].shadowTree ? &volume.multiResSST[state].shadowTree->elements : nullptr);
					}
				}
			}

			return keys;
		}

		std::vector<std::uint64_t> get_stream_keys(const build_context& context)
		{
			std::set<std::uint64_t> keys;
			for (const auto& asset : context.assets)
			{
				for (const auto key : get_stream_keys(asset))
				{
					if (filesystem::file(get_stream_path(key)).exists())
					{
						keys.insert(key);
					}
				}
			}

			return {keys.begin(), keys.end()};
		}

		xfile::fastfile read_template(const build_context& context, const std::string& name)
		{
			if (!context.source_zones.empty())
			{
				return context.source_zones.front()->file;
			}

			auto path = game_files::find_zone(context.template_zone.empty() ? name : context.template_zone);
			if (!path && !context.strings_zone.empty())
			{
				path = game_files::find_zone(context.strings_zone);
			}

			if (!path)
			{
				throw std::runtime_error(std::format("zone \"{}\" not found, its container header is the template", name));
			}

			return xfile::read(*path, definition().format);
		}
	}

	void build_zone(const std::filesystem::path& zone_folder, const std::string& name)
	{
		filesystem::set_zone_folder(zone_folder);
		filesystem::set_fastfile(name);
		ZONETOOL_INFO("Building fastfile \"%s\"", name.data());

		build_context context;
		parse_csv(context, name);
		follow_references(context);
		rename_assets(context);
		order_assets(context);
		context.assets.insert(context.assets.begin(), context.stream_files.begin(), context.stream_files.end());
		mark_stock_references(context);
		add_asset_file_strings(context);
		link_external_pointers(context);
		change_world(context);
		collect_inserted(context);
		drop_unused_assets(context);
		collect_listed(context);

		const auto& format = definition().format;
		auto file = read_template(context, name);
		file.payload.clear();

		zone_script_writer writer(get_zone_layout(), format.block_count, max_zone_size);
		writer.set_inline_asset_writer([&writer, &context](const std::int32_t type, const void* header)
		{
			check_written_once(context, type, header);
			write_inline_asset(writer, type, header);
		});
		writer.set_shared_asset_check([&context](const void* header)
		{
			return context.listed.contains(header);
		});
		writer.set_inserted_check([&context](const void* data)
		{
			return is_inserted(context, data);
		});
		writer.set_asset_resolver([&context](const std::int32_t type, const void* header)
		{
			return resolve_reference(context, type, header);
		});
		writer.set_data_identity([&context](const void* data)
		{
			return find_target(context.identities, reinterpret_cast<std::uint64_t>(data));
		});

		write_zone(writer, context);
		file.block_sizes = writer.block_sizes();

		const auto path = filesystem::get_output_path() + name + ".ff";
		xfile::write_t7(path, format, file, writer.data());
		ZONETOOL_INFO("Fastfile \"%s\" written to %s", name.data(), path.data());

		if (const auto workshop = std::filesystem::path("zone_source") / (name + ".workshop.json"); std::filesystem::exists(workshop))
		{
			std::filesystem::copy_file(workshop, filesystem::get_output_path() + "workshop.json", std::filesystem::copy_options::overwrite_existing);
		}

		for (const auto* picture : {"previewimage.png", "loadingimage.png"})
		{
			if (const auto file_path = std::filesystem::path("zone_source") / (name + "." + picture); std::filesystem::exists(file_path))
			{
				std::filesystem::copy_file(file_path, filesystem::get_output_path() + picture, std::filesystem::copy_options::overwrite_existing);
			}
		}

		if (const auto sounds = std::filesystem::path("zone_source") / "snd"; std::filesystem::exists(sounds))
		{
			std::filesystem::copy(sounds, filesystem::get_output_path() + "snd", std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
		}

		if (const auto keys = get_stream_keys(context); !keys.empty())
		{
			const auto xpak_path = filesystem::get_output_path() + name + ".xpak";
			xpak::write(xpak_path, keys, [](const std::uint64_t key)
			{
				const auto bytes = read_source_file(get_stream_path(key));
				return std::string(bytes.begin(), bytes.end());
			});

			ZONETOOL_INFO("%zu streams written to %s", keys.size(), xpak_path.data());
		}
	}
}
