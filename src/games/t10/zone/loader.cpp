#include <std_include.hpp>
#include "t10.hpp"
#include "loader.hpp"

#include <bit>
#include <charconv>
#include <game.hpp>
#include <utils/flags.hpp>
#include <utils/io.hpp>

namespace zonetool::t10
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
				T10_ASSETS(ADD_LOADER)
				T10_READ_ONLY_ASSETS(ADD_LOADER)
#undef ADD_LOADER
				return list;
			}();

			return loaders;
		}

		bool is_unused_type(const XAssetType type)
		{
			constexpr std::array unused_types
			{
				ASSET_TYPE_XMODELALIAS,
				ASSET_TYPE_STANDALONEUMBRATOME,
				ASSET_TYPE_SKELETONCONSTRAINTS,
				ASSET_TYPE_CHROMA,
			};

			return std::ranges::contains(unused_types, type);
		}

		thread_local std::unordered_map<std::uint64_t, const void*>* keyed_pointers;
		std::unordered_map<std::string, std::set<std::pair<XAssetType, std::string>>> missing_references;
		std::string current_zone;
		thread_local std::unordered_map<std::uint64_t, std::uint32_t> script_string_keys;
		std::unordered_map<std::uint32_t, std::uint32_t> built_script_string_keys;

		struct written_key
		{
			std::uint64_t key;
			std::size_t size;
		};

		std::unordered_map<const void*, written_key> written_keys;

		struct written_content
		{
			const void* data;
			std::size_t size;
			std::uint64_t key;
		};

		std::unordered_map<std::size_t, std::vector<written_content>> written_contents;

		std::size_t content_hash(const void* data, const std::size_t size)
		{
			return std::hash<std::string_view>{}(std::string_view(static_cast<const char*>(data), size));
		}
		std::unordered_map<std::string, std::uint64_t> written_string_keys;

		struct registered_key
		{
			std::uint64_t* field;
			bool looked_up;
		};

		std::vector<registered_key> registered_keys;

		std::uint64_t use_written_key(const std::uint64_t key)
		{
			if (key)
			{
				registered_keys[key - 1].looked_up = true;
			}

			return key;
		}

		std::uint64_t register_written_key(std::uint64_t* field)
		{
			registered_keys.emplace_back(field, false);
			return registered_keys.size();
		}

		bool is_shared_block(const std::uint8_t block)
		{
			return block == XFILE_BLOCK_VIRTUAL;
		}

		const std::uint8_t xxh3_secret[192] // cod.exe .rdata 0x9797680
		{
			0xB8, 0xFE, 0x6C, 0x39, 0x23, 0xA4, 0x4B, 0xBE, 0x7C, 0x01, 0x81, 0x2C, 0xF7, 0x21, 0xAD, 0x1C,
			0xDE, 0xD4, 0x6D, 0xE9, 0x83, 0x90, 0x97, 0xDB, 0x72, 0x40, 0xA4, 0xA4, 0xB7, 0xB3, 0x67, 0x1F,
			0xCB, 0x79, 0xE6, 0x4E, 0xCC, 0xC0, 0xE5, 0x78, 0x82, 0x5A, 0xD0, 0x7D, 0xCC, 0xFF, 0x72, 0x21,
			0xB8, 0x08, 0x46, 0x74, 0xF7, 0x43, 0x24, 0x8E, 0xE0, 0x35, 0x90, 0xE6, 0x81, 0x3A, 0x26, 0x4C,
			0x3C, 0x28, 0x52, 0xBB, 0x91, 0xC3, 0x00, 0xCB, 0x88, 0xD0, 0x65, 0x8B, 0x1B, 0x53, 0x2E, 0xA3,
			0x71, 0x64, 0x48, 0x97, 0xA2, 0x0D, 0xF9, 0x4E, 0x38, 0x19, 0xEF, 0x46, 0xA9, 0xDE, 0xAC, 0xD8,
			0xA8, 0xFA, 0x76, 0x3F, 0xE3, 0x9C, 0x34, 0x3F, 0xF9, 0xDC, 0xBB, 0xC7, 0xC7, 0x0B, 0x4F, 0x1D,
			0x8A, 0x51, 0xE0, 0x4B, 0xCD, 0xB4, 0x59, 0x31, 0xC8, 0x9F, 0x7E, 0xC9, 0xD9, 0x78, 0x73, 0x64,
			0xEA, 0xC5, 0xAC, 0x83, 0x34, 0xD3, 0xEB, 0xC3, 0xC5, 0x81, 0xA0, 0xFF, 0xFA, 0x13, 0x63, 0xEB,
			0x17, 0x0D, 0xDD, 0x51, 0xB7, 0xF0, 0xDA, 0x49, 0xD3, 0x16, 0x55, 0x26, 0x29, 0xD4, 0x68, 0x9E,
			0x2B, 0x16, 0xBE, 0x58, 0x7D, 0x47, 0xA1, 0xFC, 0x8F, 0xF8, 0xB8, 0xD1, 0x7A, 0xD0, 0x31, 0xCE,
			0x45, 0xCB, 0x3A, 0x8F, 0x95, 0x16, 0x04, 0x28, 0xAF, 0xD7, 0xFB, 0xCA, 0xBB, 0x4B, 0x40, 0x7E,
		};

		std::uint64_t read64(const std::uint8_t* data)
		{
			std::uint64_t value;
			std::memcpy(&value, data, sizeof(value));
			return value;
		}

		std::uint32_t read32(const std::uint8_t* data)
		{
			std::uint32_t value;
			std::memcpy(&value, data, sizeof(value));
			return value;
		}

		std::uint64_t mul128_fold64(const std::uint64_t lhs, const std::uint64_t rhs)
		{
			std::uint64_t high;
			const auto low = _umul128(lhs, rhs, &high);
			return low ^ high;
		}

		std::uint64_t xxh3_avalanche(std::uint64_t hash)
		{
			hash ^= hash >> 37;
			hash *= 0x165667919E3779F9;
			return hash ^ (hash >> 32);
		}

		std::uint64_t xxh64_avalanche(std::uint64_t hash)
		{
			hash ^= hash >> 33;
			hash *= 0xC2B2AE3D27D4EB4F;
			hash ^= hash >> 29;
			hash *= 0x165667B19E3779F9;
			return hash ^ (hash >> 32);
		}

		std::uint64_t xxh3_mix16(const std::uint8_t* input, const std::uint8_t* secret, const std::uint64_t seed)
		{
			return mul128_fold64(read64(input) ^ (read64(secret) + seed), read64(input + 8) ^ (read64(secret + 8) - seed));
		}

		std::uint64_t xxh3_short(const std::uint8_t* input, const std::size_t size, std::uint64_t seed)
		{
			const auto* secret = xxh3_secret;
			if (size > 8)
			{
				const auto low = read64(input) ^ ((read64(secret + 24) ^ read64(secret + 32)) + seed);
				const auto high = read64(input + size - 8) ^ ((read64(secret + 40) ^ read64(secret + 48)) - seed);
				return xxh3_avalanche(size + _byteswap_uint64(low) + high + mul128_fold64(low, high)); // sub_8B86D90
			}

			if (size >= 4)
			{
				seed ^= static_cast<std::uint64_t>(_byteswap_ulong(static_cast<std::uint32_t>(seed))) << 32;
				const auto value = (read32(input + size - 4) + (static_cast<std::uint64_t>(read32(input)) << 32)) ^ ((read64(secret + 8) ^ read64(secret + 16)) - seed);
				auto hash = value ^ std::rotl(value, 49) ^ std::rotl(value, 24);
				hash *= 0x9FB21C651E98DF25;
				hash ^= (hash >> 35) + size;
				hash *= 0x9FB21C651E98DF25;
				return hash ^ (hash >> 28);
			}

			if (size)
			{
				const auto combined = static_cast<std::uint32_t>(input[0]) << 16 | static_cast<std::uint32_t>(input[size >> 1]) << 24 |
					input[size - 1] | static_cast<std::uint32_t>(size) << 8;
				return xxh64_avalanche(combined ^ ((read32(secret) ^ read32(secret + 4)) + seed));
			}

			return xxh64_avalanche(seed ^ read64(secret + 56) ^ read64(secret + 64));
		}

		std::uint64_t xxh3_long(const std::uint8_t* input, const std::size_t size, const std::uint64_t seed)
		{
			std::uint8_t secret[sizeof(xxh3_secret)];
			for (std::size_t i = 0; i < sizeof(secret); i += 16)
			{
				const auto low = read64(xxh3_secret + i) + seed;
				const auto high = read64(xxh3_secret + i + 8) - seed;
				std::memcpy(secret + i, &low, sizeof(low));
				std::memcpy(secret + i + 8, &high, sizeof(high));
			}

			std::uint64_t acc[8]
			{
				0xC2B2AE3D, 0x9E3779B185EBCA87, 0xC2B2AE3D27D4EB4F, 0x165667B19E3779F9,
				0x85EBCA77C2B2AE63, 0x85EBCA77, 0x27D4EB2F165667C5, 0x9E3779B1,
			};

			const auto accumulate = [&acc](const std::uint8_t* stripe, const std::uint8_t* key)
			{
				for (std::size_t i = 0; i < 8; i++)
				{
					const auto value = read64(stripe + i * 8);
					const auto keyed = value ^ read64(key + i * 8);
					acc[i ^ 1] += value;
					acc[i] += (keyed & 0xFFFFFFFF) * (keyed >> 32);
				}
			};

			const std::size_t stripes_per_block = (sizeof(secret) - 64) / 8;
			const std::size_t block_size = 64 * stripes_per_block;
			const auto blocks = (size - 1) / block_size;
			for (std::size_t block = 0; block < blocks; block++)
			{
				for (std::size_t stripe = 0; stripe < stripes_per_block; stripe++)
				{
					accumulate(input + block * block_size + stripe * 64, secret + stripe * 8);
				}

				for (std::size_t i = 0; i < 8; i++)
				{
					auto value = acc[i];
					value ^= value >> 47;
					value ^= read64(secret + sizeof(secret) - 64 + i * 8);
					acc[i] = value * 0x9E3779B1;
				}
			}

			const auto stripes = ((size - 1) - block_size * blocks) / 64;
			for (std::size_t stripe = 0; stripe < stripes; stripe++)
			{
				accumulate(input + blocks * block_size + stripe * 64, secret + stripe * 8);
			}

			accumulate(input + size - 64, secret + sizeof(secret) - 64 - 7);

			auto hash = size * 0x9E3779B185EBCA87;
			for (std::size_t i = 0; i < 4; i++)
			{
				hash += mul128_fold64(acc[i * 2] ^ read64(secret + 11 + i * 16), acc[i * 2 + 1] ^ read64(secret + 11 + i * 16 + 8));
			}

			return xxh3_avalanche(hash);
		}

		std::uint64_t xxh3_64(const std::string_view value, const std::uint64_t seed)
		{
			const auto* input = reinterpret_cast<const std::uint8_t*>(value.data());
			const auto size = value.size();
			if (size <= 16)
			{
				return xxh3_short(input, size, seed);
			}

			if (size <= 128)
			{
				auto hash = size * 0x9E3779B185EBCA87;
				if (size > 32)
				{
					if (size > 64)
					{
						if (size > 96)
						{
							hash += xxh3_mix16(input + 48, xxh3_secret + 96, seed);
							hash += xxh3_mix16(input + size - 64, xxh3_secret + 112, seed);
						}

						hash += xxh3_mix16(input + 32, xxh3_secret + 64, seed);
						hash += xxh3_mix16(input + size - 48, xxh3_secret + 80, seed);
					}

					hash += xxh3_mix16(input + 16, xxh3_secret + 32, seed);
					hash += xxh3_mix16(input + size - 32, xxh3_secret + 48, seed);
				}

				hash += xxh3_mix16(input, xxh3_secret, seed);
				hash += xxh3_mix16(input + size - 16, xxh3_secret + 16, seed);
				return xxh3_avalanche(hash);
			}

			if (size <= 240)
			{
				auto hash = size * 0x9E3779B185EBCA87;
				for (std::size_t i = 0; i < 8; i++)
				{
					hash += xxh3_mix16(input + i * 16, xxh3_secret + i * 16, seed);
				}

				hash = xxh3_avalanche(hash);
				for (std::size_t i = 8; i < size / 16; i++)
				{
					hash += xxh3_mix16(input + i * 16, xxh3_secret + (i - 8) * 16 + 3, seed);
				}

				hash += xxh3_mix16(input + size - 16, xxh3_secret + 136 - 17, seed);
				return xxh3_avalanche(hash);
			}

			return xxh3_long(input, size, seed);
		}

		std::vector<std::string> built_script_strings;
		std::unordered_set<std::string> built_plain_script_strings;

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
					read_keyed_string(reader, strings[i]); // sub_289BF20
					if (!strings[i])
					{
						continue;
					}

					const auto string = decrypt_script_string(strings[i]);
					if (string.empty())
					{
						continue; // keeps its hash name
					}

					ids[i] = SL_GetString(string.data());
					script_string_keys.emplace(script_string_key(string), ids[i]);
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

		void read_asset_list(zone_reader& reader, loaded_zone& zone, const load_stop& stop)
		{
			XAssetList list{};
			reader.read_raw(&list, sizeof(list));

			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			read_script_strings(reader, list.stringList);
			reader.read_array(list.unknown18, 3, list.unknown18Count);
			reader.pop_stream();

			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			if (const auto assets = reader.read_array(list.assets, 7, list.assetCount))
			{
				for (auto i = 0u; i < list.assetCount; i++)
				{
					const auto type = type_from_hash(static_cast<std::uint32_t>(assets[i].type)); // sub_29D00D0
					if (type < 0)
					{
						throw std::runtime_error(std::format("asset {} has an unknown type hash 0x{:08X}", i, static_cast<std::uint32_t>(assets[i].type)));
					}

					assets[i].type = static_cast<XAssetType>(type);
				}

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

				const auto peek_at = utils::flags::get_flag("peek_at");
				for (auto i = list.assetReadPos; i < list.assetCount; i++)
				{
					if (utils::flags::has_flag("trace_assets"))
					{
						std::printf("asset %u type %d remaining 0x%zX", i, assets[i].type, reader.remaining());
						if (utils::flags::has_flag("trace_block_positions")) // TEMPDEBUG
						{
							for (const auto block : {1, 2, 3, 6, 11, 15})
							{
								std::printf(" b%d 0x%zX", block, reader.block_position(static_cast<std::uint8_t>(block)));
							}
						}
						std::printf("\n");
					}
					if (peek_at && std::stoul(*peek_at) == static_cast<unsigned long>(i))
					{
						if (utils::flags::has_flag("peek_all")) // TEMPDEBUG
						{
							utils::io::write_file("peek.bin", "", false);
							while (reader.remaining())
							{
								reader.push_stream(XFILE_BLOCK_TEMP);
								const auto chunk = std::min<std::size_t>(0x100000, reader.remaining());
								const auto data = static_cast<char*>(reader.read_bytes(chunk));
								utils::io::write_file("peek.bin", std::string(data, chunk), true);
								reader.pop_stream();
							}
							reader.pop_stream();
							return;
						}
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
			}
			reader.pop_stream();

			if (utils::flags::has_flag("keyed_stats")) // TEMPDEBUG
			{
				print_keyed_stats();
			}

			if (utils::flags::has_flag("trace_blocks")) // TEMPDEBUG
			{
				reader.push_stream(XFILE_BLOCK_VIRTUAL); // TEMPDEBUG
				reader.read_bytes(0x7FFFFFFF); // TEMPDEBUG
			}

			if (reader.remaining())
			{
				throw std::runtime_error(std::format("0x{:X} bytes remain after the last asset", reader.remaining()));
			}
		}
	}

	XFileBlock stream_block(const XFileBlock block) // sub_29EE760
	{
		switch (block)
		{
		case XFILE_BLOCK_UNKNOWN_4:
		case XFILE_BLOCK_UNKNOWN_5:
			return XFILE_BLOCK_UNKNOWN_3;
		case XFILE_BLOCK_UNKNOWN_7:
		case XFILE_BLOCK_UNKNOWN_9:
		case XFILE_BLOCK_UNKNOWN_13:
		case XFILE_BLOCK_UNKNOWN_14:
			return XFILE_BLOCK_VIRTUAL;
		default:
			return block;
		}
	}

	void* find_keyed_pointer(const std::uint64_t key)
	{
		const auto entry = keyed_pointers->find(key);
		if (entry == keyed_pointers->end())
		{
			throw std::runtime_error(std::format("keyed pointer 0x{:016X} is not loaded", key));
		}

		return const_cast<void*>(entry->second);
	}

	std::array<std::array<std::pair<std::size_t, std::size_t>, 8>, 16> keyed_stats{}; // TEMPDEBUG

	void count_keyed(const std::uint8_t block, const int kind, const std::size_t size) // TEMPDEBUG
	{
		keyed_stats[block & 15][kind].first++;
		keyed_stats[block & 15][kind].second += size;
	}

	void print_keyed_stats() // TEMPDEBUG
	{
		for (auto block = 0; block < 16; block++)
		{
			for (auto kind = 0; kind < 8; kind++)
			{
				if (keyed_stats[block][kind].first)
				{
					std::printf("keyed block %d top %d count %zu bytes 0x%zX\n", block, kind, keyed_stats[block][kind].first, keyed_stats[block][kind].second);
				}
			}
		}
	}

	void add_keyed_pointer(const std::uint64_t key, const void* data)
	{
		keyed_pointers->insert_or_assign(key, data);
	}

	void read_script_string_key(zone_reader& reader, scr_string_t& field)
	{
		std::uint32_t high{};
		reader.read_raw(&high, sizeof(high)); // sub_2A34D50
		const auto key = static_cast<std::uint64_t>(high) << 32 | static_cast<std::uint32_t>(field);
		if (!key)
		{
			field = 0;
			return;
		}

		auto entry = script_string_keys.find(key);
		if (entry == script_string_keys.end())
		{
			entry = script_string_keys.emplace(key, SL_GetString(std::format("hash_{:016x}", key).data())).first;
		}

		field = static_cast<scr_string_t>(entry->second);
	}

	std::uint64_t script_string_key(const std::string_view name)
	{
		return xxh3_64(name, 0x100000001B3); // sub_2A34A0E
	}

	void add_encrypted_script_strings(const std::vector<std::string>& strings)
	{
		built_script_strings.insert(built_script_strings.end(), strings.begin(), strings.end());
	}

	const std::vector<std::string>& get_built_script_strings()
	{
		return built_script_strings;
	}

	std::uint32_t add_script_string_key(const char* name)
	{
		if (!name || !*name)
		{
			return 0;
		}

		const std::string_view value(name);
		std::uint64_t key{};
		if (!value.starts_with("hash_") || value.size() != 21 ||
			std::from_chars(value.data() + 5, value.data() + value.size(), key, 16).ptr != value.data() + value.size())
		{
			key = script_string_key(value);
			if (built_plain_script_strings.emplace(value).second)
			{
				built_script_strings.emplace_back(value);
			}
		}

		const auto low = static_cast<std::uint32_t>(key);
		const auto high = static_cast<std::uint32_t>(key >> 32);
		const auto [entry, inserted] = built_script_string_keys.emplace(low, high);
		if (!inserted && entry->second != high)
		{
			throw std::runtime_error(std::format("script string keys 0x{:08X}{:08X} and 0x{:08X}{:08X} share the low dword", entry->second, low, high, low));
		}

		return low;
	}

	std::uint32_t script_string_key_high(const std::uint32_t low)
	{
		if (!low)
		{
			return 0;
		}

		return built_script_string_keys.at(low);
	}

	std::uint64_t find_written_key(const void* data, const std::size_t size)
	{
		if (!size)
		{
			return 0;
		}

		if (const auto entry = written_keys.find(data); entry != written_keys.end() && size <= entry->second.size)
		{
			return use_written_key(entry->second.key);
		}

		if (const auto entries = written_contents.find(content_hash(data, size)); entries != written_contents.end())
		{
			for (const auto& entry : entries->second)
			{
				if (entry.size == size && !std::memcmp(entry.data, data, size))
				{
					return use_written_key(entry.key);
				}
			}
		}

		return 0;
	}

	std::uint64_t add_written_key(const void* data, const std::size_t size, const std::uint8_t block, std::uint64_t* field)
	{
		if (!size || !is_shared_block(block))
		{
			return 0;
		}

		const auto key = register_written_key(field);
		written_keys.insert_or_assign(data, written_key{key, size});
		written_contents[content_hash(data, size)].emplace_back(data, size, key);
		return key;
	}

	std::uint64_t find_written_string_key(const std::string& value)
	{
		const auto entry = written_string_keys.find(value);
		return entry != written_string_keys.end() ? use_written_key(entry->second) : 0;
	}

	std::uint64_t add_written_string_key(const std::string& value, const std::uint8_t block, std::uint64_t* field)
	{
		if (!is_shared_block(block))
		{
			return 0;
		}

		const auto key = register_written_key(field);
		written_string_keys.insert_or_assign(value, key);
		return key;
	}

	std::uint32_t finish_written_keys()
	{
		std::uint32_t count{};
		for (auto& key : registered_keys)
		{
			if (key.looked_up)
			{
				count++;
			}
			else
			{
				*key.field |= 3ull << 62; // load only (sub_2A33A50 skipped)
			}
		}

		return count;
	}

	void clear_written_keys()
	{
		built_script_string_keys.clear();
		built_script_strings.clear();
		built_plain_script_strings.clear();
		written_keys.clear();
		written_contents.clear();
		written_string_keys.clear();
		registered_keys.clear();
	}

	void write_asset_reference(zone_base* zone, zone_buffer* buf, const XAssetType type, void** field)
	{
		const auto name = get_asset_name(type, *field);
		if (!name.starts_with("hash_") && !name.starts_with('#'))
		{
			*field = reinterpret_cast<void*>(0x3FFFFFFFFFFFFFFFull);
			buf->push_stream(XFILE_BLOCK_TEMP);
			buf->write_stream(name.data(), name.size() + 1);
			buf->pop_stream();
			return;
		}

		auto* asset = zone->find_asset(type, name);
		if (!asset)
		{
			asset = zone->find_asset(type, "," + name);
		}

		const auto* data = asset && asset->pointer() ? asset->pointer() : *field;
		if (const auto hash = get_asset_loader(type).hash(const_cast<void*>(data)))
		{
			*field = reinterpret_cast<void*>(hash->value & 0x7FFFFFFFFFFFFFFFull);
			return;
		}

		*field = reinterpret_cast<void*>(xhash_from_name(name).value);
	}

	void read_asset_reference(zone_reader& reader, const XAssetType type, void** field)
	{
		const auto value = reinterpret_cast<std::uint64_t>(*field) & 0x7FFFFFFFFFFFFFFFull;
		if (!*field)
		{
			return;
		}

		if (value == 0x7FFFFFFFFFFFFFFFull)
		{
			*field = reinterpret_cast<void*>(~0ull);
			reader.read_asset(type, *field);
			return;
		}

		std::string name;
		if (value == 0x3FFFFFFFFFFFFFFFull)
		{
			const char* text = reinterpret_cast<const char*>(~0ull);
			reader.push_stream(XFILE_BLOCK_TEMP);
			reader.read_string(text);
			reader.pop_stream();
			name = text;
		}
		else
		{
			name = xhash_name(XHash{value});
		}

		if (const auto existing = db_find_asset(type, name))
		{
			*field = existing;
			return;
		}

		missing_references[current_zone].emplace(type, name);

		const auto& loader = asset_loaders()[type];
		if (!loader.read)
		{
			auto* const hash = reader.allocate<XHash>(1);
			*hash = value == 0x3FFFFFFFFFFFFFFFull ? xhash_named(name) : XHash{value};
			*field = hash;
			return;
		}

		auto* const stub = reader.allocate<std::uint8_t>(loader.size);
		if (const auto hash = loader.hash(stub))
		{
			*hash = value == 0x3FFFFFFFFFFFFFFFull ? xhash_named(name) : XHash{value};
		}
		else if (const auto text = loader.name(stub))
		{
			*text = reader.duplicate(name.data(), name.size() + 1);
		}

		*field = stub;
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

	const std::set<std::pair<XAssetType, std::string>>& get_missing_references(const std::string& zone_name)
	{
		return missing_references[zone_name];
	}

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop, std::string* failure)
	{
		auto zone = std::make_unique<loaded_zone>();
		zone->name = path.stem().string();
		zone->file = xfile::read(path, definition().format);

		zone->reader = std::make_unique<zone_reader>(zone->file.payload, zone->file.block_sizes, layout);
		auto& reader = *zone->reader;
		reader.mode = ::game::t10;
		reader.set_zone_index(next_zone_index());

		std::unordered_map<std::uint64_t, const void*> zone_keyed_pointers;
		keyed_pointers = &zone_keyed_pointers;
		script_string_keys.clear();
		current_zone = zone->name;
		missing_references[current_zone].clear();
		const auto _ = gsl::finally([] { keyed_pointers = nullptr; });

		asset_list_reader assets(*zone);
		reader.set_inline_asset_loader([&assets](const std::int32_t type, void** field, void** insert_slot)
		{
			assets.read_inline_asset(type, field, insert_slot);
		});
		try
		{
			read_asset_list(reader, *zone, stop);
		}
		catch (const std::exception& e)
		{
			if (!failure)
			{
				throw;
			}

			*failure = e.what();
		}
		reader.set_inline_asset_loader({});

		return zone;
	}
}
