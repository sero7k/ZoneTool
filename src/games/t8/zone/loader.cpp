#include <std_include.hpp>
#include "t8.hpp"
#include "loader.hpp"
#include "layout_check.hpp"
#include "string_cipher.hpp"

#include <game.hpp>

namespace zonetool::t8
{
	const game& definition();

	namespace
	{
		const zone_layout layout
		{
			.offset_tag = 0,
			.following_markers = {0xFFFFFFFFFFFFFFFF},
			.insert_marker = 0xFFFFFFFFFFFFFFFE,
			.runtime_block = XFILE_BLOCK_RUNTIME_VIRTUAL,
			.virtual_block = XFILE_BLOCK_VIRTUAL,
			.pop_aligned_block = XFILE_BLOCK_TEMP_PRELOAD,
			.temp_block = XFILE_BLOCK_TEMP,
			.unread_blocks = {XFILE_BLOCK_RUNTIME_PHYSICAL},
			.reserved_blocks = {XFILE_BLOCK_STREAMER, XFILE_BLOCK_STREAMER_CPU},
			.inherited_blocks = {XFILE_BLOCK_MEMMAPPED},
			.asset_alignment = 7,
			.pop_alignment = 15,
			.offset_format = zone_offset_format::treyarch,
			.decrypt_string = decrypt_string,
		};

		constexpr std::array<std::size_t, ASSET_TYPE_COUNT> asset_sizes
		{
			0x78, 0x30, 0x40, 0x130, 0x150, 0x58, 0x138, 0x20, 0xA8, 0x88, 0x130, 0x2D8,
			0x60, 0x60, 0x1AB0, 0x28, 0x18, 0x0, 0x208, 0x68, 0x1550, 0x0, 0x1218, 0x688,
			0xBC0, 0xA8, 0x228, 0x450, 0x960, 0x20, 0x30, 0x20, 0x80, 0xA0, 0x20, 0xD8,
			0x20, 0x38, 0xF00, 0x280, 0x1A0, 0x20, 0x30, 0x40, 0x40, 0x38, 0x18, 0x58,
			0x20, 0x28, 0x28, 0x20, 0x1A30, 0xD8, 0x150, 0x290, 0x50, 0x250, 0x490, 0x540,
			0x3E0, 0x1020, 0x0, 0x40, 0x20, 0x48, 0x1F0, 0x68, 0x330, 0x3F8, 0x1028, 0x20,
			0x20, 0x40, 0x30, 0x20, 0x50, 0x78, 0x268, 0xC0, 0x250, 0x78, 0x20, 0x20,
			0xC0, 0x20, 0xA0, 0x240, 0x28, 0x30, 0x90, 0x28, 0x28, 0x68, 0x110, 0x20,
			0x78, 0x50, 0x78, 0x4D8, 0x30, 0x30, 0x38, 0x20, 0x20, 0x98, 0x30, 0x50,
			0x1B8, 0x20, 0x60, 0x158, 0x100, 0x28, 0x20, 0x18, 0x140, 0x50, 0x20, 0x50,
			0x28, 0x38, 0x1A8, 0x20, 0x5B0, 0x60, 0x20, 0xBB8, 0x60, 0x20, 0x18, 0xC8,
			0x48, 0x20, 0x70, 0x20, 0x40, 0x20, 0x28, 0x20, 0x60, 0x20, 0x18, 0x20,
			0x20, 0x60, 0x1F8, 0x100, 0x138, 0x30, 0x60, 0x0, 0xB8, 0x28, 0x20, 0x20,
			0x70, 0x18, 0x28, 0x48, 0x20, 0x20, 0x30, 0xE60, 0x38, 0x60, 0x20, 0x70,
		};

#define CHECK_SIZE(type, asset, struct_name) static_assert(sizeof(struct_name) == asset_sizes[type]);
		T8_READ_ONLY_ASSETS(CHECK_SIZE)
#undef CHECK_SIZE

		template <typename Asset, typename S>
		constexpr asset_loader make_loader()
		{
			asset_loader loader{};
			loader.read = [](zone_reader& reader, void* asset)
			{
				Asset::read(reader, static_cast<S*>(asset));
			};
			loader.name = [](const void* asset) -> std::string
			{
				if constexpr (requires(const S* s) { s->nameHash; })
				{
					return xhash_name(static_cast<const S*>(asset)->nameHash);
				}
				else if constexpr (requires(const S* s) { xhash_name(s->name); })
				{
					return xhash_name(static_cast<const S*>(asset)->name);
				}
				else
				{
					return {};
				}
			};

			loader.is_reference = [](const void* asset)
			{
				if constexpr (requires(const S* s) { s->nameHash.value; })
				{
					return (static_cast<const S*>(asset)->nameHash.value >> 63) != 0;
				}
				else if constexpr (requires(const S* s) { s->name.value; })
				{
					return (static_cast<const S*>(asset)->name.value >> 63) != 0;
				}
				else
				{
					return false;
				}
			};

			if constexpr (requires(S* asset) { Asset::dump(asset); })
			{
				loader.dump = [](void* asset)
				{
					Asset::dump(static_cast<S*>(asset));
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
				T8_READ_ONLY_ASSETS(ADD_LOADER)
#undef ADD_LOADER
				return list;
			}();

			return loaders;
		}

		std::string describe_asset(const loaded_asset& asset)
		{
			return std::format("{} \"{}\"", type_to_string(asset.type), get_asset_name(asset.type, asset.header));
		}

		bool stays_in_block(const std::int32_t type)
		{
			return type == ASSET_TYPE_NAVMESH || type == ASSET_TYPE_NAVVOLUME || type == ASSET_TYPE_FXLIBRARYVOLUME;
		}

		void read_inline_asset(loaded_zone& zone, const std::int32_t type, void** field, void** insert_slot)
		{
			if (type < 0 || type >= ASSET_TYPE_COUNT || !asset_sizes[type])
			{
				throw std::runtime_error(std::format("asset type {} has no size", type));
			}

			auto& reader = *zone.reader;
			const auto asset_type = static_cast<XAssetType>(type);
			const auto& loader = asset_loaders()[type];

			reader.push_asset();
			reader.push_stream(stays_in_block(type) ? XFILE_BLOCK_VIRTUAL : reader.current_stream());
			reader.align(type == ASSET_TYPE_FXLIBRARYVOLUME ? 15 : 7);
			const auto position = zone.file.payload.size() - reader.remaining();
			const auto data = reader.read_bytes(asset_sizes[type]);
			if (!loader.read && has_inline_pointers(reader, data, asset_sizes[type]))
			{
				throw std::runtime_error(std::format("{} at 0x{:X} (after {}): the layout is unknown, inline pointers at {}",
					type_to_string(asset_type), position, zone.assets.empty() ? "none" : describe_asset(zone.assets.back()),
					describe_pointers(reader, data, asset_sizes[type])));
			}

			const auto name = get_asset_name(asset_type, data);
			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			try
			{
				if (loader.read)
				{
					loader.read(reader, data);
				}
			}
			catch (const std::exception& e)
			{
				throw std::runtime_error(std::format("{} \"{}\" at 0x{:X} (after {}): {}", type_to_string(asset_type), name, position,
					zone.assets.empty() ? "none" : describe_asset(zone.assets.back()), e.what()));
			}
			reader.pop_stream();
			reader.pop_asset();

			const auto header = static_cast<void*>(reader.allocate<std::uint8_t>(asset_sizes[type]));
			std::memcpy(header, data, asset_sizes[type]);
			reader.pop_stream();
			zone.assets.emplace_back(asset_type, header);
			if (!loader.is_reference || !loader.is_reference(header) || !db_find_asset(type, name))
			{
				db_add_asset(type, name, header);
			}

			*field = header;
			if (insert_slot)
			{
				*insert_slot = header;
			}
		}

		void read_strings(zone_reader& reader, XAssetList& list)
		{
			if (const auto strings = reader.read_array(list.strings, 7, list.stringCount))
			{
				std::vector<std::uint32_t> ids(list.stringCount);
				for (auto i = 0; i < list.stringCount; i++)
				{
					reader.read_string(strings[i]);
					ids[i] = strings[i] ? SL_GetString(strings[i]) : 0;
				}

				reader.set_script_strings(std::move(ids));
			}
		}
	}

	const zone_layout& get_zone_layout()
	{
		return layout;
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

	std::unique_ptr<loaded_zone> open_zone(const std::filesystem::path& path)
	{
		auto zone = std::make_unique<loaded_zone>();
		zone->name = path.stem().string();
		zone->file = xfile::read(path, definition().format);
		zone->reader = std::make_unique<zone_reader>(zone->file.payload, zone->file.block_sizes, layout);

		auto& reader = *zone->reader;
		reader.read_raw(&zone->list, sizeof(zone->list));

		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		read_strings(reader, zone->list);
		reader.read_array(zone->list.assets, 7, zone->list.assetCount);
		reader.pop_stream();

		return zone;
	}

	void read_assets(loaded_zone& zone)
	{
		auto& reader = *zone.reader;
		reader.set_inline_asset_loader([&zone](const std::int32_t type, void** field, void** insert_slot)
		{
			read_inline_asset(zone, type, field, insert_slot);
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
				reader.read_asset(zone.list.assets[i].type, zone.list.assets[i].header.data);
			}
			catch (const std::exception& e)
			{
				throw std::runtime_error(std::format("asset {} of {}, {}", i, zone.list.assetCount, e.what()));
			}
		}
		reader.pop_stream();

		if (reader.remaining())
		{
			throw std::runtime_error(std::format("0x{:X} bytes remain after the last asset", reader.remaining()));
		}
	}
}
