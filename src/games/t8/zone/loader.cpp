#include <std_include.hpp>
#include "t8.hpp"
#include "loader.hpp"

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
		};

		void read_strings(zone_reader& reader, XAssetList& list)
		{
			if (const auto strings = reader.read_array(list.strings, 7, list.stringCount))
			{
				for (auto i = 0; i < list.stringCount; i++)
				{
					reader.read_string(strings[i]);
				}
			}
		}
	}

	const zone_layout& get_zone_layout()
	{
		return layout;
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
}
