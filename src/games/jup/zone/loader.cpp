#include <std_include.hpp>
#include "jup.hpp"
#include "loader.hpp"

#include <game.hpp>
#include <utils/flags.hpp>
#include <utils/io.hpp>

namespace zonetool::jup
{
	const game& definition();

	namespace
	{
		const zone_layout layout
		{
			.offset_tag = 0,
			.following_markers = {0xFFFFFFFFFFFFFFFF, 0xFFFFFFFFFFFFFFFE},
			.insert_marker = 0xFFFFFFFFFFFFFFFD,
			.runtime_block = XFILE_BLOCK_RUNTIME,
			.virtual_block = XFILE_BLOCK_VIRTUAL,
			.pop_aligned_block = XFILE_BLOCK_TEMP_PRELOAD,
			.temp_block = XFILE_BLOCK_TEMP,
			.asset_alignment = 7,
			.pop_alignment = 31,
			.asset_relative_tag = 1,
		};

		template <typename S>
		XHash* asset_hash_field(void* asset)
		{
			if constexpr (requires(S* s) { { s->name } -> std::same_as<XHash&>; })
			{
				return &static_cast<S*>(asset)->name;
			}
			else if constexpr (requires(S* s) { { s->className } -> std::same_as<XHash&>; })
			{
				return &static_cast<S*>(asset)->className;
			}
			else
			{
				return nullptr;
			}
		}

		template <typename S>
		const char** asset_name_field(void* asset)
		{
			if constexpr (requires(S* s) { { s->name } -> std::same_as<XHash&>; } || requires(S* s) { { s->className } -> std::same_as<XHash&>; })
			{
				return nullptr;
			}
			else if constexpr (requires(S* s) { s->bank.name; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->bank.name);
			}
			else if constexpr (requires(S* s) { s->szInternalName; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->szInternalName);
			}
			else if constexpr (requires(S* s) { s->szName; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->szName);
			}
			else if constexpr (requires(S* s) { s->m_szName; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->m_szName);
			}
			else if constexpr (requires(S* s) { s->className; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->className);
			}
			else if constexpr (requires(S* s) { s->name; })
			{
				return const_cast<const char**>(&static_cast<S*>(asset)->name);
			}
			else
			{
				return nullptr;
			}
		}

		template <typename Asset, typename S>
		constexpr asset_loader make_loader()
		{
			asset_loader loader{.size = sizeof(S), .name = asset_name_field<S>, .hash = asset_hash_field<S>};
			if constexpr (requires(zone_reader& reader, S* asset) { Asset::read(reader, asset); })
			{
				loader.read = [](zone_reader& reader, void* asset)
				{
					Asset::read(reader, static_cast<S*>(asset));
				};
			}

			return loader;
		}

		const std::array<asset_loader, ASSET_TYPE_COUNT>& asset_loaders()
		{
			static const auto loaders = []
			{
				std::array<asset_loader, ASSET_TYPE_COUNT> list{};
#define ADD_LOADER(type, asset, struct_name) list[type] = make_loader<asset, struct_name>();
				JUP_ASSETS(ADD_LOADER)
				JUP_READ_ONLY_ASSETS(ADD_LOADER)
#undef ADD_LOADER
				return list;
			}();

			return loaders;
		}

		bool is_unused_type(const XAssetType type)
		{
			constexpr std::array unused_types
			{
				ASSET_TYPE_TILESHADER,
				ASSET_TYPE_VERTEXSHADER,
				ASSET_TYPE_HULLSHADER,
				ASSET_TYPE_DOMAINSHADER,
				ASSET_TYPE_PIXELSHADER,
				ASSET_TYPE_SERIALIZEDSHADER,
				ASSET_TYPE_SOUNDBANK_MERGE,
				ASSET_TYPE_XMODELALIAS,
				ASSET_TYPE_PROCEDURALBLENDWEIGHTS,
				ASSET_TYPE_STANDALONEUMBRATOME,
				ASSET_TYPE_SKELETONCONSTRAINTS,
			};

			return std::ranges::contains(unused_types, type);
		}

		std::uint16_t next_zone_index()
		{
			static std::atomic_uint16_t index{};
			return ++index;
		}

		void read_script_strings(zone_reader& reader, ScriptStringList& list)
		{
			std::vector<std::uint32_t> ids(list.count);

			reader.push_asset();
			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			if (const auto strings = reader.read_array(list.strings, 7, list.count))
			{
				for (auto i = 0; i < list.count; i++)
				{
					reader.read_string(strings[i]);
					ids[i] = strings[i] ? SL_GetString(decrypt_script_string(strings[i]).data()) : 0;
				}
			}
			reader.pop_stream();
			reader.pop_asset();

			reader.set_script_strings(std::move(ids));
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

				const auto& loader = asset_loaders()[type];
				this->reader_.align(asset_alignment(static_cast<XAssetType>(type)));
				this->reader_.push_asset();
				const auto data = this->reader_.read_bytes(loader.size);
				try
				{
					loader.read(this->reader_, data);
				}
				catch (const std::exception& e)
				{
					std::string name;
					if (const auto hash = loader.hash(data))
					{
						name = xhash_name(*hash);
					}
					else if (const auto text = loader.name(data); text && *text && this->reader_.contains(*text))
					{
						name = *text;
					}

					throw std::runtime_error(std::format("{} \"{}\": {}", type_to_string(static_cast<XAssetType>(type)), name, e.what()));
				}
				this->reader_.pop_asset();

				auto header = static_cast<void*>(this->reader_.allocate<std::uint8_t>(loader.size));
				std::memcpy(header, data, loader.size);

				const auto asset_type = static_cast<XAssetType>(type);
				auto referenced = false;
				std::string name;
				if (const auto hash = loader.hash(header))
				{
					referenced = (hash->value >> 63) != 0;
					name = xhash_name(*hash);
				}
				else if (const auto text = loader.name(header); !text)
				{
					name = type_to_string(asset_type);
				}
				else if (*text)
				{
					referenced = (*text)[0] == ',';
					if (referenced)
					{
						++*text;
					}

					name = *text;
				}

				const auto existing = !name.empty() ? db_find_asset(type, name) : nullptr;
				if (referenced && existing)
				{
					header = existing;
				}
				else
				{
					db_add_asset(type, name, header);
				}

				this->zone_.assets.emplace_back(asset_type, header, referenced);

				*field = header;
				if (insert_slot)
				{
					*insert_slot = header;
				}
			}

		private:
			loaded_zone& zone_;
			zone_reader& reader_;
		};

		void read_asset_list(zone_reader& reader, const loaded_zone& zone, const load_stop& stop, const load_until_last& wanted)
		{
			XAssetList list{};
			reader.read_raw(&list, sizeof(list));

			read_script_strings(reader, list.stringList);

			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			if (const auto assets = reader.read_array(list.assets, 7, list.assetCount))
			{
				if (utils::flags::has_flag("type_histogram"))
				{
					std::map<std::int32_t, int> counts;
					for (auto i = 0u; i < static_cast<std::uint32_t>(list.assetCount); i++)
					{
						counts[assets[i].type]++;
					}
					for (const auto& [type, count] : counts)
					{
						std::printf("type %d %d\n", type, count);
					}
					for (auto i = 0u, run = 0u; i < static_cast<std::uint32_t>(list.assetCount); i++)
					{
						run++;
						if (i + 1 == static_cast<std::uint32_t>(list.assetCount) || assets[i + 1].type != assets[i].type)
						{
							std::printf("order %d x%u\n", assets[i].type, run);
							run = 0;
						}
					}
					reader.pop_stream();
					return;
				}

				auto end = list.assetCount;
				if (wanted)
				{
					while (end > list.assetReadPos && !wanted(assets[end - 1].type))
					{
						end--;
					}
				}

				const auto peek_at = utils::flags::get_flag("peek_at");
				for (auto i = list.assetReadPos; i < end; i++)
				{
					if (utils::flags::has_flag("trace_assets"))
					{
						std::printf("asset %u type %d remaining 0x%zX\n", i, assets[i].type, reader.remaining());
					}
					if (peek_at && std::stoul(*peek_at) == static_cast<unsigned long>(i))
					{
						const auto size = std::min<std::size_t>(0x40000, reader.remaining());
						const auto bytes = static_cast<char*>(reader.read_bytes(size));
						utils::io::write_file("peek.bin", std::string(bytes, size), false);
						reader.pop_stream();
						return;
					}
					if (!is_unused_type(assets[i].type))
					{
						reader.read_asset(assets[i].type, assets[i].header.data);
					}

					if (stop && !zone.assets.empty() && stop(zone.assets.back()))
					{
						reader.pop_stream();
						return;
					}
				}

				if (end < list.assetCount)
				{
					reader.pop_stream();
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

	std::size_t asset_alignment(const XAssetType type)
	{
		switch (type)
		{
		case ASSET_TYPE_IMAGE:
		case ASSET_TYPE_VFX:
		case ASSET_TYPE_VECTORFIELD:
			return 15;
		case ASSET_TYPE_PARTICLE_SIM_ANIMATION:
			return 31;
		default:
			return layout.asset_alignment;
		}
	}

	const asset_loader& get_asset_loader(const XAssetType type)
	{
		return asset_loaders()[type];
	}

	std::string get_asset_name(const XAssetType type, const void* header)
	{
		const auto& loader = asset_loaders()[type];
		if (!loader.name)
		{
			return {};
		}

		if (const auto hash = loader.hash(const_cast<void*>(header)))
		{
			return xhash_name(*hash);
		}

		const auto field = loader.name(const_cast<void*>(header));
		if (!field)
		{
			return type_to_string(type);
		}

		return *field ? *field : "";
	}

	void* make_asset_stub(zone_memory* mem, const XAssetType type, const char* name)
	{
		if (!mem)
		{
			throw std::runtime_error("asset stub needs zone memory");
		}

		const auto& loader = asset_loaders()[type];
		if (!loader.name)
		{
			throw std::runtime_error(std::format("asset type {} has no loader", static_cast<int>(type)));
		}

		auto* const stub = mem->manual_allocate<char>(loader.size);
		if (const auto hash = loader.hash(stub))
		{
			*hash = std::string_view(name).starts_with("hash_") ? xhash_from_name(name) : xhash_named(name);
		}
		else if (const auto field = loader.name(stub))
		{
			*field = name;
		}

		return stub;
	}

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop)
	{
		return load_zone(path, stop, {});
	}

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop, const load_until_last& wanted)
	{
		auto zone = std::make_unique<loaded_zone>();
		zone->name = path.stem().string();
		zone->file = xfile::read(path, definition().format);

		zone->reader = std::make_unique<zone_reader>(zone->file.payload, zone->file.block_sizes, layout);
		auto& reader = *zone->reader;
		reader.mode = ::game::jup;
		reader.set_zone_index(next_zone_index());

		asset_list_reader assets(*zone);
		reader.set_inline_asset_loader([&assets](const std::int32_t type, void** field, void** insert_slot)
		{
			assets.read_inline_asset(type, field, insert_slot);
		});
		read_asset_list(reader, *zone, stop, wanted);
		reader.set_inline_asset_loader({});

		return zone;
	}
}
