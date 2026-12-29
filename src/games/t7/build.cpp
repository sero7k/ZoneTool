#include <std_include.hpp>
#include "t7.hpp"
#include "zone/loader.hpp"
#include "xpak.hpp"
#include "world_cut.hpp"

#include <game.hpp>
#include <formats/csv.hpp>

#include <charconv>

namespace zonetool::t7
{
	const game& definition();

	namespace
	{
		struct build_context
		{
			std::vector<std::unique_ptr<loaded_zone>> source_zones;
			std::vector<asset_file> asset_files;
			std::vector<const char*> strings;
			std::string strings_zone;
			std::string template_zone;
			std::vector<const char*> depends;
			std::vector<XAsset> assets;
			std::string level_name;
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

			const auto bytes = read_source_file(get_asset_file_path(static_cast<XAssetType>(type), name));
			auto& file = context.asset_files.emplace_back(load_asset_file(name, std::string(bytes.begin(), bytes.end())));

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
				else if (command == "level_name")
				{
					context.level_name = argument;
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
				else
				{
					add_parsed_asset(context, command, argument);
				}
			}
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

		const void* resolve_reference(const build_context& context, const std::int32_t type, const void* header)
		{
			if (!context.references.contains(header))
			{
				return header;
			}

			const auto asset = context.named_assets.find(std::make_pair(type, get_asset_name(static_cast<XAssetType>(type), header)));
			return asset != context.named_assets.end() ? asset->second : header;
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
