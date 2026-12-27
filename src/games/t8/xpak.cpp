#include <std_include.hpp>
#include "xpak.hpp"
#include "structs.hpp"

#include <io/game_files.hpp>
#include <log.hpp>
#include <xfile/oodle.hpp>

#include <lz4.h>

namespace zonetool::t8::xpak
{
	namespace
	{
		struct entry_location
		{
			std::uint64_t key;
			std::uint64_t offset;
			std::uint64_t size;
			std::uint32_t file;
		};

		struct pak_index
		{
			std::vector<std::string> files;
			std::vector<entry_location> entries;
		};

		void add_pak(pak_index& index, const std::string& pak)
		{
			const auto& files = game_files::get();

			XPakHeader header{};
			if (!files.read(pak, 0, sizeof(header), &header) || header.magic != 'IPAK' || header.version != 0xB)
			{
				ZONETOOL_WARNING("Skipping \"%s\": not a version 11 xpak", pak.data());
				return;
			}

			std::vector<XPakIndexEntry> entries(header.index.count);
			if (!files.read(pak, header.index.offset, entries.size() * sizeof(XPakIndexEntry), entries.data()))
			{
				ZONETOOL_ERROR("Cannot read the index of \"%s\"", pak.data());
				return;
			}

			const auto file = static_cast<std::uint32_t>(index.files.size());
			index.files.emplace_back(pak);
			for (const auto& entry : entries)
			{
				index.entries.emplace_back(entry_location{entry.key, header.data.offset + entry.offset, entry.size & 0xFFFFFFFFFFFFFF, file});
			}
		}

		pak_index load_index()
		{
			pak_index index;
			for (const auto& pak : game_files::get().list(".xpak"))
			{
				add_pak(index, pak);
			}

			std::ranges::stable_sort(index.entries, {}, &entry_location::key);
			ZONETOOL_INFO("Loaded %zu xpak entries from %zu files", index.entries.size(), index.files.size());
			return index;
		}

		const pak_index& get_index()
		{
			static const auto index = load_index();
			return index;
		}

		std::size_t decompress_block(const XPakBlock block, const std::string_view source, char* output, const std::size_t size)
		{
			switch (block.type)
			{
			case XPAK_BLOCK_RAW:
			{
				const auto count = std::min(source.size(), size);
				std::memcpy(output, source.data(), count);
				return count;
			}
			case XPAK_BLOCK_LZ4:
			{
				const auto count = LZ4_decompress_safe(source.data(), output, static_cast<int>(source.size()), static_cast<int>(size));
				if (count <= 0)
				{
					throw std::runtime_error("xpak block is not valid LZ4 data");
				}

				return count;
			}
			case XPAK_BLOCK_OODLE:
			{
				std::uint32_t count{};
				std::memcpy(&count, source.data(), sizeof(count));
				if (count > size)
				{
					throw std::runtime_error("xpak block is larger than the output");
				}

				xfile::oodle::decompress(source.substr(sizeof(count)), output, count);
				return count;
			}
			case XPAK_BLOCK_SKIP:
				return 0;
			default:
				throw std::runtime_error(std::format("unsupported xpak block type 0x{:X}", static_cast<std::uint32_t>(block.type)));
			}
		}

		std::string decompress(const std::string& data, const std::size_t size, const bool is_exact)
		{
			std::string output(size, '\0');
			std::size_t position{};
			std::size_t written{};
			while (position + sizeof(XPakBlockHeader) <= data.size() && written < size)
			{
				const auto header = reinterpret_cast<const XPakBlockHeader*>(data.data() + position);
				position += sizeof(XPakBlockHeader);
				if (header->count > std::size(header->blocks))
				{
					throw std::runtime_error(std::format("xpak block header has {} blocks", header->count));
				}

				for (auto i = 0u; i < header->count; i++)
				{
					const auto block = header->blocks[i];
					if (position + block.size > data.size())
					{
						throw std::runtime_error("xpak block is out of bounds");
					}

					written += decompress_block(block, std::string_view(data).substr(position, block.size), output.data() + written, size - written);
					position += block.size;
				}

				position = (position + 0x7F) & ~std::size_t{0x7F};
			}

			if (!is_exact)
			{
				output.resize(written);
				return output;
			}

			if (written != size)
			{
				throw std::runtime_error(std::format("xpak data has 0x{:X} of 0x{:X} bytes", written, size));
			}

			return output;
		}

		std::optional<std::string> read_entry(const std::uint64_t key)
		{
			const auto& index = get_index();
			const auto location = std::ranges::lower_bound(index.entries, key, {}, &entry_location::key);
			if (location == index.entries.end() || location->key != key)
			{
				return {};
			}

			std::string data(location->size, '\0');
			if (!game_files::get().read(index.files[location->file], location->offset, data.size(), data.data()))
			{
				return {};
			}

			return data;
		}
	}

	std::optional<std::string> read(const std::uint64_t key, const std::size_t size)
	{
		const auto data = read_entry(key);
		return data ? std::optional(decompress(*data, size, true)) : std::nullopt;
	}

	std::optional<std::string> read_whole(const std::uint64_t key)
	{
		constexpr std::size_t largest_size = 0x4000000;
		const auto data = read_entry(key);
		return data ? std::optional(decompress(*data, largest_size, false)) : std::nullopt;
	}
}
