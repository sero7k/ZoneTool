#include <std_include.hpp>
#include "t7.hpp"
#include "loader.hpp"

#include <game.hpp>

namespace zonetool::t7
{
	const game& definition();

	namespace
	{
		bool resolve_references = false;
		std::map<std::pair<std::int32_t, std::string>, std::vector<void*>> open_references;

		const zone_layout layout
		{
			.offset_tag = 0,
			.following_markers = {0xFFFFFFFFFFFFFFFF},
			.insert_marker = 0xFFFFFFFFFFFFFFFE,
			.runtime_block = XFILE_BLOCK_RUNTIME_VIRTUAL,
			.virtual_block = XFILE_BLOCK_VIRTUAL,
			.temp_block = XFILE_BLOCK_TEMP,
			.unread_blocks = {XFILE_BLOCK_RUNTIME_PHYSICAL, XFILE_BLOCK_DELAY_VIRTUAL, XFILE_BLOCK_DELAY_PHYSICAL},
			.reserved_blocks = {XFILE_BLOCK_STREAMER_RESERVE, XFILE_BLOCK_STREAMER},
			.inherited_blocks = {XFILE_BLOCK_MEMMAPPED},
			.asset_alignment = 7,
			.offset_format = zone_offset_format::treyarch,
		};

		bool has_virtual_header(const XAssetType type)
		{
			return type == ASSET_TYPE_NAVMESH || type == ASSET_TYPE_NAVVOLUME; // no TEMP push (0x141404310, 0x1414044E0)
		}

		template <typename S>
		std::string asset_name_field(const void* asset)
		{
			const auto name = static_cast<const S*>(asset)->name;
			return name ? name : "";
		}

		template <typename Asset, typename S>
		constexpr asset_loader make_loader()
		{
			asset_loader loader{.size = sizeof(S), .alignment = 7, .name = asset_name_field<S>};
			if constexpr (requires { Asset::alignment; })
			{
				loader.alignment = Asset::alignment;
			}

			loader.read = [](zone_reader& reader, void* asset)
			{
				Asset::read(reader, static_cast<S*>(asset));
			};

			loader.write = [](zone_script_writer& writer, void* asset)
			{
				Asset::read(writer, static_cast<S*>(asset));
			};

			loader.copy_name = [](void* destination, const void* source)
			{
				static_cast<S*>(destination)->name = static_cast<const S*>(source)->name;
			};

			loader.set_name = [](void* asset, const char* name)
			{
				static_cast<S*>(asset)->name = name;
			};

			return loader;
		}

		const std::array<asset_loader, ASSET_TYPE_COUNT>& asset_loaders()
		{
			static const auto loaders = []
			{
				std::array<asset_loader, ASSET_TYPE_COUNT> list{};
#define ADD_LOADER(type, asset, struct_name) list[type] = make_loader<asset, struct_name>();
				T7_READ_ONLY_ASSETS(ADD_LOADER)
#undef ADD_LOADER
				return list;
			}();

			return loaders;
		}

		std::uint16_t next_zone_index()
		{
			static std::atomic_uint16_t index{};
			return ++index;
		}

		constexpr std::string_view asset_file_magic = "T7ZA";
		constexpr std::uint32_t asset_file_version = 1;

		template <typename T>
		void append_value(std::string& data, const T& value)
		{
			data.append(reinterpret_cast<const char*>(&value), sizeof(T));
		}

		template <typename T>
		T read_value(const std::string& data, std::size_t& position)
		{
			if (position + sizeof(T) > data.size())
			{
				throw std::runtime_error("the asset file is truncated");
			}

			T value{};
			std::memcpy(&value, data.data() + position, sizeof(T));
			position += sizeof(T);
			return value;
		}

		void fill_open_references(const std::int32_t type, const std::string& name, const void* header)
		{
			const auto entry = open_references.find({type, name});
			if (entry == open_references.end())
			{
				return;
			}

			for (auto* reference : entry->second)
			{
				std::memcpy(reference, header, asset_loaders()[type].size);
			}
			open_references.erase(entry);
		}

		class asset_list_reader
		{
		public:
			asset_list_reader(loaded_zone& zone)
				: zone_(zone)
				, reader_(*zone.reader)
			{
			}

			void read_inline_asset(const std::int32_t type, void** field, void** insert_slot)
			{
				if (type < 0 || type >= ASSET_TYPE_COUNT || !asset_loaders()[type].read)
				{
					throw std::runtime_error(std::format("asset type {} ({}) has no reader", type,
						type >= 0 && type < ASSET_TYPE_COUNT ? type_to_string(static_cast<XAssetType>(type)) : "?"));
				}

				const auto asset_type = static_cast<XAssetType>(type);
				const auto& loader = asset_loaders()[type];
				this->reader_.push_asset();
				if (has_virtual_header(asset_type))
				{
					this->reader_.push_stream(XFILE_BLOCK_VIRTUAL);
				}

				this->reader_.align(loader.alignment);
				const auto data = this->reader_.read_bytes(loader.size);
				if (has_virtual_header(asset_type))
				{
					this->reader_.pop_stream();
				}

				this->reader_.push_stream(XFILE_BLOCK_VIRTUAL);
				try
				{
					loader.read(this->reader_, data);
				}
				catch (const std::exception& e)
				{
					const auto name = *static_cast<const char* const*>(data);
					throw std::runtime_error(std::format("{} \"{}\" (after {}): {}", type_to_string(asset_type),
						this->reader_.contains(name) ? loader.name(data) : std::string(), this->previous_asset(), e.what()));
				}
				this->reader_.pop_stream();
				this->reader_.pop_asset();

				const auto header = static_cast<void*>(this->reader_.allocate<std::uint8_t>(loader.size));
				std::memcpy(header, data, loader.size);

				if (const auto asset_name = loader.name(header); !asset_name.empty() && !asset_name.starts_with(','))
				{
					db_add_asset(type, asset_name, header);
					fill_open_references(type, asset_name, header);
				}

				this->zone_.assets.emplace_back(asset_type, header);

				auto* target = header;
				if (const auto asset_name = loader.name(header); resolve_references && asset_name.starts_with(','))
				{
					if (const auto loaded = db_find_asset(type, asset_name.substr(1)))
					{
						target = loaded;
					}
					else
					{
						open_references[{type, asset_name.substr(1)}].emplace_back(header);
					}
				}

				*field = target;
				if (insert_slot)
				{
					*insert_slot = target;
				}
			}

		private:
			loaded_zone& zone_;
			zone_reader& reader_;

			std::string previous_asset() const
			{
				if (this->zone_.assets.empty())
				{
					return "none";
				}

				const auto& asset = this->zone_.assets.back();
				return std::format("{} \"{}\"", type_to_string(asset.type), get_asset_name(asset.type, asset.header));
			}
		};

		void read_string_list(zone_reader& reader, const char**& field, const std::size_t alignment, const std::int32_t count)
		{
			if (const auto strings = reader.read_array(field, alignment, count))
			{
				for (auto i = 0; i < count; i++)
				{
					reader.read_string(strings[i]);
				}
			}
		}

		void write_string_list(zone_script_writer& writer, const char**& field, const std::size_t alignment, const std::int32_t count)
		{
			if (const auto strings = writer.read_array(field, alignment, count))
			{
				for (auto i = 0; i < count; i++)
				{
					writer.read_string(strings[i]);
				}
			}
		}

		std::vector<std::uint32_t> get_script_string_ids(const ScriptStringList& list)
		{
			std::vector<std::uint32_t> ids(list.count);
			for (auto i = 0; list.strings && i < list.count; i++)
			{
				ids[i] = SL_GetString(list.strings[i]);
			}

			return ids;
		}

		std::unique_ptr<loaded_zone> open_payload(std::string name, xfile::fastfile file, const std::optional<std::vector<std::uint32_t>>& script_strings)
		{
			auto zone = std::make_unique<loaded_zone>();
			zone->name = std::move(name);
			zone->file = std::move(file);
			zone->reader = std::make_unique<zone_reader>(zone->file.payload, zone->file.block_sizes, layout);

			auto& reader = *zone->reader;
			reader.set_zone_index(next_zone_index());
			reader.read_raw(&zone->list, sizeof(zone->list));

			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			read_string_list(reader, zone->list.stringList.strings, 7, zone->list.stringList.count);
			read_string_list(reader, zone->list.depends, 3, zone->list.dependCount);
			reader.read_array(zone->list.assets, 7, zone->list.assetCount);
			reader.pop_stream();

			zone->script_strings = script_strings ? *script_strings : get_script_string_ids(zone->list.stringList);
			reader.set_script_strings(zone->script_strings);
			return zone;
		}

		void read_assets(loaded_zone& zone, const bool stop_at_error)
		{
			auto& reader = *zone.reader;

			asset_list_reader assets(zone);
			reader.set_inline_asset_loader([&assets](const std::int32_t type, void** field, void** insert_slot)
			{
				assets.read_inline_asset(type, field, insert_slot);
			});
			const auto _ = gsl::finally([&reader]
			{
				reader.set_inline_asset_loader({});
			});

			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			for (auto i = 0; i < zone.list.assetCount; i++)
			{
				try
				{
					reader.read_asset(zone.list.assets[i].type, zone.list.assets[i].header);
				}
				catch (const std::exception& e)
				{
					if (!stop_at_error)
					{
						throw;
					}

					ZONETOOL_WARNING("Zone \"%s\": read %d of %d assets, stopped at: %s", zone.name.data(), i, zone.list.assetCount, e.what());
					return;
				}
			}
			reader.pop_stream();

			if (reader.remaining())
			{
				throw std::runtime_error(std::format("0x{:X} bytes remain after the last asset", reader.remaining()));
			}
		}
	}

	void set_resolve_references(const bool enabled)
	{
		resolve_references = enabled;
		open_references.clear();
	}

	const zone_layout& get_zone_layout()
	{
		return layout;
	}

	const xfile::format& get_xfile_format()
	{
		return definition().format;
	}

	const asset_loader& get_asset_loader(const XAssetType type)
	{
		return asset_loaders()[type];
	}

	std::string get_asset_name(const XAssetType type, const void* header)
	{
		const auto& loader = asset_loaders()[type];
		return loader.name ? loader.name(header) : std::string();
	}

	bool is_name_stub(const XAssetType type, const void* header)
	{
		const auto& loader = asset_loaders()[type];
		if (!loader.copy_name)
		{
			return false;
		}

		std::vector<std::uint8_t> stub(loader.size);
		loader.copy_name(stub.data(), header);
		return !std::memcmp(stub.data(), header, loader.size);
	}

	void set_asset_name(const XAssetType type, void* header, const char* name)
	{
		asset_loaders()[type].set_name(header, name);
	}

	std::unique_ptr<loaded_zone> open_zone(const std::filesystem::path& path)
	{
		return open_payload(path.stem().string(), xfile::read(path, definition().format), {});
	}

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const bool stop_at_error)
	{
		auto outer_references = std::exchange(open_references, {});
		const auto _ = gsl::finally([&outer_references]
		{
			open_references = std::move(outer_references);
		});

		auto zone = open_zone(path);
		read_assets(*zone, stop_at_error);
		return zone;
	}

	std::unique_ptr<loaded_zone> load_zone(std::string name, xfile::fastfile file, const bool stop_at_error)
	{
		auto zone = open_payload(std::move(name), std::move(file), {});
		read_assets(*zone, stop_at_error);
		return zone;
	}

	void write_inline_asset(zone_script_writer& writer, const std::int32_t type, const void* header)
	{
		const auto& loader = asset_loaders()[type];
		if (!loader.write)
		{
			throw std::runtime_error(std::format("asset type {} ({}) has no writer", type, type_to_string(static_cast<XAssetType>(type))));
		}

		writer.push_asset();
		const auto virtual_header = has_virtual_header(static_cast<XAssetType>(type));
		if (virtual_header)
		{
			writer.push_stream(XFILE_BLOCK_VIRTUAL);
		}

		writer.align(loader.alignment);
		const auto copy = writer.write_bytes(header, loader.size);
		if (virtual_header)
		{
			writer.pop_stream();
		}

		writer.push_stream(XFILE_BLOCK_VIRTUAL);
		loader.write(writer, copy);
		writer.pop_stream();
		writer.pop_asset();
	}

	void write_asset_list(zone_script_writer& writer, const XAssetList& list)
	{
		const auto copy = static_cast<XAssetList*>(writer.write_bytes(&list, sizeof(list)));
		writer.push_stream(XFILE_BLOCK_VIRTUAL);
		write_string_list(writer, copy->stringList.strings, 7, copy->stringList.count);
		write_string_list(writer, copy->depends, 3, copy->dependCount);
		if (const auto assets = writer.read_array(copy->assets, 7, copy->assetCount))
		{
			for (auto i = 0; i < copy->assetCount; i++)
			{
				writer.read_asset(assets[i].type, assets[i].header);
			}
		}
		writer.pop_stream();
		writer.finish();
	}

	std::string get_asset_file_path(const XAssetType type, const std::string& name)
	{
		auto file_name = name;
		std::ranges::replace_if(file_name, [](const char c) { return std::string_view("<>:\"|?*").contains(c); }, '_');
		return std::format("binary/{}/{}.asset", type_to_string(type), file_name);
	}

	namespace
	{
		std::vector<asset_file_chunk> get_source_chunks(const zone_writer& writer, const zone_reader& source)
		{
			std::vector<asset_file_chunk> chunks;
			for (const auto& chunk : writer.written_chunks())
			{
				const auto location = source.find_offset(chunk.source);
				if (location && location->block_index != XFILE_BLOCK_TEMP && chunk.block != XFILE_BLOCK_TEMP)
				{
					chunks.emplace_back(chunk.block, chunk.offset, static_cast<std::uint8_t>(location->block_index), location->offset, chunk.size);
				}
			}

			return chunks;
		}

		void append_string(std::string& file, const char* string)
		{
			if (!string)
			{
				append_value(file, std::numeric_limits<std::uint32_t>::max());
				return;
			}

			const std::string_view text(string);
			append_value(file, static_cast<std::uint32_t>(text.size()));
			file.append(text);
		}

		std::uint32_t read_script_string_id(const std::string& data, std::size_t& position)
		{
			const auto size = read_value<std::uint32_t>(data, position);
			if (size == std::numeric_limits<std::uint32_t>::max())
			{
				return SL_GetString(nullptr);
			}

			if (position + size > data.size())
			{
				throw std::runtime_error("the asset file is truncated");
			}

			const auto text = data.substr(position, size);
			position += size;
			return SL_GetString(text.data());
		}

		void append_chunks(std::string& file, const std::vector<asset_file_chunk>& chunks)
		{
			append_value(file, static_cast<std::uint32_t>(chunks.size()));
			for (const auto& chunk : chunks)
			{
				append_value(file, chunk.block);
				append_value(file, chunk.offset);
				append_value(file, chunk.source_block);
				append_value(file, chunk.source_offset);
				append_value(file, chunk.size);
			}
		}

		void append_pointers(std::string& file, const std::vector<asset_file_pointer>& pointers)
		{
			append_value(file, static_cast<std::uint32_t>(pointers.size()));
			for (const auto& pointer : pointers)
			{
				append_value(file, pointer.block);
				append_value(file, pointer.offset);
				append_value(file, pointer.target_block);
				append_value(file, pointer.target_offset);
			}
		}

		std::vector<asset_file_chunk> read_chunks(const std::string& data, std::size_t& position)
		{
			std::vector<asset_file_chunk> chunks(read_value<std::uint32_t>(data, position));
			for (auto& chunk : chunks)
			{
				chunk.block = read_value<std::uint8_t>(data, position);
				chunk.offset = read_value<std::uint64_t>(data, position);
				chunk.source_block = read_value<std::uint8_t>(data, position);
				chunk.source_offset = read_value<std::uint64_t>(data, position);
				chunk.size = read_value<std::uint64_t>(data, position);
			}

			return chunks;
		}

		std::vector<asset_file_pointer> read_pointers(const std::string& data, std::size_t& position)
		{
			std::vector<asset_file_pointer> pointers(read_value<std::uint32_t>(data, position));
			for (auto& pointer : pointers)
			{
				pointer.block = read_value<std::uint8_t>(data, position);
				pointer.offset = read_value<std::uint64_t>(data, position);
				pointer.target_block = read_value<std::uint8_t>(data, position);
				pointer.target_offset = read_value<std::uint64_t>(data, position);
			}

			return pointers;
		}
	}

	namespace
	{
		std::string write_asset_file(const XAsset& asset, const std::string& source_zone, const std::size_t capacity, const zone_reader* source,
			const std::function<bool(const void*)>& is_reference)
		{
			utils::memory::allocator allocator;
			std::unordered_map<const void*, const void*> stubs;

			zone_script_writer writer(layout, definition().format.block_count, capacity);
			writer.set_collect_script_strings(true);
			writer.set_inline_asset_writer([&writer](const std::int32_t type, const void* header)
			{
				write_inline_asset(writer, type, header);
			});
			writer.set_inserted_check([source](const void* data)
			{
				return source && source->is_inserted(data);
			});
			writer.set_asset_resolver([&](const std::int32_t type, const void* header) -> const void*
			{
				const auto& loader = asset_loaders()[type];
				if (header == asset.header || !is_reference(header) || !loader.copy_name || loader.name(header).empty())
				{
					return header;
				}

				auto& stub = stubs[header];
				if (!stub)
				{
					const auto copy = allocator.allocate_array<std::uint8_t>(loader.size);
					loader.copy_name(copy, header);
					stub = copy;
				}

				return stub;
			});

			std::vector<asset_file_pointer> pointers;
			writer.set_external_pointer([&](const void* target, const std::uint8_t block, const std::size_t offset)
			{
				const auto location = source ? source->find_offset(target) : std::nullopt;
				if (!location || location->block_index == XFILE_BLOCK_TEMP || block == XFILE_BLOCK_TEMP)
				{
					return false;
				}

				pointers.emplace_back(block, offset, static_cast<std::uint8_t>(location->block_index), location->offset);
				return true;
			});

			XAsset entry;
			std::memset(&entry, 0, sizeof(entry)); // padding goes into the file
			entry.type = asset.type;
			entry.header = asset.header;
			XAssetList list{};
			list.assetCount = 1;
			list.assets = &entry;
			write_asset_list(writer, list);

			std::string file(asset_file_magic);
			append_value(file, asset_file_version);
			append_value(file, static_cast<std::uint32_t>(source_zone.size()));
			file.append(source_zone);

			const auto& script_strings = writer.script_strings();
			append_value(file, static_cast<std::uint32_t>(script_strings.size()));
			for (const auto id : script_strings)
			{
				append_string(file, SL_ConvertToString(id));
			}

			const auto block_sizes = writer.block_sizes();
			append_value(file, static_cast<std::uint32_t>(block_sizes.size()));
			for (const auto size : block_sizes)
			{
				append_value(file, size);
			}

			append_chunks(file, source ? get_source_chunks(writer, *source) : std::vector<asset_file_chunk>{});
			append_pointers(file, pointers);
			file.append(writer.data());
			return file;
		}
	}

	std::string write_asset_file(const loaded_zone& zone, const XAsset& asset, const std::unordered_set<const void*>& list_headers)
	{
		return write_asset_file(asset, zone.name, zone.file.payload.size() + 0x4000000, zone.reader.get(), [&](const void* header)
		{
			return list_headers.contains(header);
		});
	}

	std::string write_converted_asset_file(const XAsset& asset)
	{
		const std::size_t capacity = asset.type == ASSET_TYPE_GFXWORLD ? 0x100000000 : 0x40000000;
		return write_asset_file(asset, {}, capacity, nullptr, [](const void*)
		{
			return true;
		});
	}

	asset_file load_asset_file(const std::string& name, const std::string& data)
	{
		if (!data.starts_with(asset_file_magic))
		{
			throw std::runtime_error(std::format("\"{}\" is not a T7 asset file", name));
		}

		auto position = asset_file_magic.size();
		if (const auto version = read_value<std::uint32_t>(data, position); version != asset_file_version)
		{
			throw std::runtime_error(std::format("\"{}\" has version {}, expected {}", name, version, asset_file_version));
		}

		asset_file result{};
		const auto source_zone_size = read_value<std::uint32_t>(data, position);
		if (position + source_zone_size > data.size())
		{
			throw std::runtime_error("the asset file is truncated");
		}

		result.source_zone = data.substr(position, source_zone_size);
		position += source_zone_size;

		std::vector<std::uint32_t> script_strings(read_value<std::uint32_t>(data, position));
		for (auto& id : script_strings)
		{
			id = read_script_string_id(data, position);
		}

		xfile::fastfile file{};
		file.block_sizes.resize(read_value<std::uint32_t>(data, position));
		if (file.block_sizes.size() != definition().format.block_count)
		{
			throw std::runtime_error(std::format("\"{}\" has {} blocks", name, file.block_sizes.size()));
		}

		for (auto& size : file.block_sizes)
		{
			size = read_value<std::uint64_t>(data, position);
		}

		result.chunks = read_chunks(data, position);
		result.pointers = read_pointers(data, position);

		file.payload = data.substr(position);

		auto zone = open_payload(name, std::move(file), script_strings);
		read_assets(*zone, false);
		if (zone->list.assetCount != 1)
		{
			throw std::runtime_error(std::format("\"{}\" holds {} assets", name, zone->list.assetCount));
		}

		result.zone = std::move(zone);
		return result;
	}
}
