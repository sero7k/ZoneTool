#include <std_include.hpp>
#include "t7.hpp"
#include "zone/loader.hpp"
#include "xpak.hpp"

#include <game.hpp>
#include <formats/csv.hpp>

#include <charconv>
#include <functional>

namespace zonetool::t7
{
	const game& definition();

	namespace
	{
		struct build_context
		{
			std::vector<std::unique_ptr<loaded_zone>> source_zones;
			std::vector<asset_file> asset_files;
			std::vector<asset_file> donor_files;
			std::vector<const char*> strings;
			std::string strings_zone;
			std::string template_zone;
			std::vector<const char*> depends;
			std::vector<XAsset> assets;
			std::set<std::pair<std::string, std::string>> rows;
			std::map<std::pair<std::int32_t, std::string>, const void*> named_assets;
			std::unordered_set<const void*> references;
			std::unordered_set<const void*> inserted;
			std::map<std::string, std::uint64_t> source_zone_ids;
			std::map<std::uint64_t, address_range> identities;
			std::map<std::uint64_t, address_range> addresses;
			std::vector<std::filesystem::path> follow_folders;
			std::set<std::pair<std::int32_t, std::string>> stock_assets;
			std::map<std::pair<std::int32_t, std::string>, void*> stock_stubs;
			std::map<std::pair<std::int32_t, std::string>, std::string> replacements;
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

		void add_replacements(build_context& context, const std::string& path)
		{
			std::ifstream stream(path);
			if (!stream)
			{
				throw std::runtime_error(std::format("replacement list \"{}\" not found", path));
			}

			for (std::string type, from, to; std::getline(stream, type, ',') && std::getline(stream, from, ',') && std::getline(stream, to);)
			{
				if (to.ends_with('\r'))
				{
					to.pop_back();
				}

				context.replacements.emplace(std::make_pair(type_to_int(type), from), to);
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

			auto& file = context.asset_files.emplace_back(load_asset_file(name, read_asset_file(context, static_cast<XAssetType>(type), name)));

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
				if (nested.header == asset.header)
				{
					continue;
				}

				context.references.insert(nested.header);
				const auto nested_type = static_cast<XAssetType>(nested.type);
				const auto replacement = context.replacements.find(std::make_pair(nested.type, get_asset_name(nested_type, nested.header)));
				if (replacement != context.replacements.end())
				{
					set_asset_name(nested_type, nested.header, context.allocator.duplicate_string(replacement->second));
				}
			}
		}

		const CustomizationOption& find_option(const CustomizationTable* table, const std::string& name)
		{
			for (auto i = 0u; i < table->characterCount; i++)
			{
				const auto& character = table->characters[i];
				for (auto j = 0u; j < character.unknownA8Count; j++)
				{
					if (character.unknownB0[j].name && character.unknownB0[j].name == name)
					{
						return character.unknownB0[j];
					}
				}
			}

			throw std::runtime_error(std::format("customization_table \"{}\" has no body \"{}\"", table->name, name));
		}

		void clear_option(CustomizationOption& option, std::unordered_set<const void*>& dropped)
		{
			for (auto& model : option.models)
			{
				dropped.insert(std::exchange(model, nullptr));
			}

			for (auto i = 0u; i < option.colorSetCount; i++)
			{
				const auto& set = option.colorSets[i];
				dropped.insert(set.colors, set.colors + set.colorCount);
			}

			option.colorSetCount = 0;
			option.colorSets = nullptr;
			dropped.insert(std::exchange(option.scriptBundle, nullptr));
			dropped.insert(std::exchange(option.playerFx, nullptr));
		}

		void add_character_table(build_context& context, const std::string& path)
		{
			const auto bytes = read_source_file(path);
			const auto settings = json::parse(bytes.begin(), bytes.end());

			std::map<std::string, const CustomizationTable*> sources;
			for (const auto& [key, source_path] : settings.at("sources").items())
			{
				const auto source = read_source_file(source_path.get<std::string>());
				auto& file = context.donor_files.emplace_back(load_asset_file(key, {source.begin(), source.end()}));
				const auto& asset = file.zone->list.assets[0];
				if (asset.type != ASSET_TYPE_CUSTOMIZATION_TABLE)
				{
					throw std::runtime_error(std::format("source \"{}\" is not a customization_table", key));
				}

				sources.emplace(key, static_cast<const CustomizationTable*>(asset.header));
			}

			add_parsed_asset(context, "customization_table", settings.at("table").get<std::string>());
			auto& nested = context.asset_files.back().zone->assets;
			auto* table = static_cast<CustomizationTable*>(const_cast<void*>(static_cast<const void*>(context.assets.back().header)));

			std::unordered_set<const void*> dropped;
			std::unordered_set<const void*> used;
			for (const auto& entry : settings.at("characters"))
			{
				const auto index = entry.at("index").get<std::uint32_t>();
				if (index >= table->characterCount)
				{
					throw std::runtime_error(std::format("customization_table \"{}\" has no character {}", table->name, index));
				}

				auto& character = table->characters[index];
				const auto& bodies = entry.at("bodies");
				if (bodies.empty() || bodies.size() > character.unknownA8Count)
				{
					throw std::runtime_error(std::format("character {} has {} body slots, {} bodies given", index, character.unknownA8Count, bodies.size()));
				}

				character.female = entry.at("female").get<bool>();
				for (auto i = 0u; i < character.unknownA8Count; i++)
				{
					const auto& body = bodies[i % bodies.size()];
					const auto& source = find_option(sources.at(body.at("source").get<std::string>()), body.at("name").get<std::string>());
					auto& option = character.unknownB0[i];
					clear_option(option, dropped);
					for (auto j = 0u; j < body.at("models").get<std::uint32_t>(); j++)
					{
						option.models[j] = source.models[j];
						used.insert(source.models[j]);
					}
				}

				for (auto i = 0u; i < character.unknownB8Count; i++)
				{
					clear_option(character.unknownC0[i], dropped);
				}
			}

			std::erase_if(nested, [&dropped](const auto& asset)
			{
				return dropped.contains(asset.header);
			});

			for (const auto& file : context.donor_files)
			{
				for (const auto& asset : file.zone->assets)
				{
					if (used.contains(asset.header))
					{
						context.references.insert(asset.header);
						nested.emplace_back(asset);
					}
				}
			}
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
				else if (command == "replace")
				{
					add_replacements(context, argument);
				}
				else if (command == "stock")
				{
					add_stock_assets(context, argument);
				}
				else if (command == "characters")
				{
					add_character_table(context, argument);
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
		order_assets(context);
		mark_stock_references(context);
		add_asset_file_strings(context);
		link_external_pointers(context);
		collect_inserted(context);

		const auto& format = definition().format;
		auto file = read_template(context, name);
		file.payload.clear();

		zone_script_writer writer(get_zone_layout(), format.block_count, max_zone_size);
		writer.set_inline_asset_writer([&writer](const std::int32_t type, const void* header)
		{
			write_inline_asset(writer, type, header);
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
