#include <std_include.hpp>
#include "t7.hpp"
#include "xpak.hpp"

#include <io/game_files.hpp>

#include <lz4.h>

namespace zonetool::t7::xpak
{
	namespace
	{
		struct entry
		{
			std::filesystem::path file;
			std::uint64_t offset;
			std::uint64_t size;
		};

		std::mutex mutex;
		std::unordered_map<std::uint64_t, std::vector<entry>> entries;
		bool loaded = false;

		void index_file(const std::filesystem::path& path)
		{
			XPakHeader header{};
			if (!game_files::read(path, 0, sizeof(header), &header) || header.magic != 0x4950414B)
			{
				ZONETOOL_WARNING("Skipping \"%s\": not an xpak", path.string().data());
				return;
			}

			std::vector<XPakHashEntry> hashes(header.hashCount);
			if (!game_files::read(path, header.hashOffset, hashes.size() * sizeof(XPakHashEntry), hashes.data()))
			{
				return;
			}

			for (const auto& hash : hashes)
			{
				entries[hash.key].emplace_back(path, header.dataOffset + hash.offset, hash.size & 0xFFFFFFFFFFFFFF);
			}
		}

		void load_index()
		{
			if (loaded)
			{
				return;
			}

			loaded = true;
			for (const auto& name : game_files::get().list(".xpak"))
			{
				index_file(game_files::get().path(name));
			}
		}

		std::vector<std::uint8_t> decode(const std::string& data, const std::size_t size)
		{
			std::vector<std::uint8_t> out(size);
			std::size_t pos = 0;
			std::size_t written = 0;

			while (pos + sizeof(XPakBlockHeader) <= data.size() && written < size)
			{
				XPakBlockHeader header{};
				std::memcpy(&header, data.data() + pos, sizeof(header));
				pos += sizeof(header);

				if (header.count > std::size(header.commands))
				{
					break;
				}

				for (auto i = 0u; i < header.count && written < size; i++)
				{
					const std::size_t block_size = header.commands[i] & 0xFFFFFF;
					const auto type = static_cast<XPakBlockType>(header.commands[i] >> 24);
					if (pos + block_size > data.size())
					{
						return {};
					}

					const auto* block = data.data() + pos;
					const auto remaining = size - written;
					if (type == XPAK_BLOCK_LZ4)
					{
						const auto result = LZ4_decompress_safe(block, reinterpret_cast<char*>(out.data() + written),
							static_cast<int>(block_size), static_cast<int>(remaining));
						if (result <= 0)
						{
							return {};
						}

						written += result;
					}
					else if (type == XPAK_BLOCK_RAW)
					{
						const auto count = std::min(block_size, remaining);
						std::memcpy(out.data() + written, block, count);
						written += count;
					}

					pos += block_size;
				}

				pos = (pos + 0x7F) & ~std::size_t(0x7F);
			}

			out.resize(written);
			return out;
		}
	}

	std::vector<std::uint8_t> read(const std::uint64_t key, const std::size_t size)
	{
		std::vector<entry> candidates;
		{
			std::lock_guard _(mutex);
			load_index();
			if (const auto found = entries.find(key); found != entries.end())
			{
				candidates = found->second;
			}
		}

		for (const auto& candidate : candidates)
		{
			std::string data(candidate.size, '\0');
			if (!game_files::read(candidate.file, candidate.offset, data.size(), data.data()))
			{
				continue;
			}

			if (auto pixels = decode(data, size); pixels.size() == size)
			{
				return pixels;
			}
		}

		return {};
	}

	void clear()
	{
		std::lock_guard _(mutex);
		entries.clear();
		loaded = false;
	}

	namespace
	{
		std::uint64_t get_read_end(const std::uint64_t position) // streamer read window (stock base.xpak skip blocks)
		{
			return (position + 0x40000) & ~0x7FFFull;
		}

		std::string encode(const std::string& data, const std::uint64_t file_offset)
		{
			std::string result;
			std::string compressed(LZ4_compressBound(0x7FF0), '\0');
			auto window_end = get_read_end(file_offset);
			for (std::size_t position = 0; position < data.size();)
			{
				const auto group_start = file_offset + result.size();
				XPakBlockHeader header{};
				header.offset = static_cast<std::uint32_t>(position);
				std::string blocks;
				while (position < data.size() && header.count < std::size(header.commands))
				{
					const auto size = std::min<std::size_t>(data.size() - position, 0x7FF0);
					const auto packed = LZ4_compress_default(data.data() + position, compressed.data(), static_cast<int>(size),
						static_cast<int>(compressed.size()));
					const auto use_lz4 = packed > 0 && static_cast<std::size_t>(packed) < size;
					const auto block_size = use_lz4 ? static_cast<std::size_t>(packed) : size;
					if (group_start + sizeof(header) + blocks.size() + block_size > window_end)
					{
						break;
					}

					header.commands[header.count++] = (use_lz4 ? XPAK_BLOCK_LZ4 : XPAK_BLOCK_RAW) << 24 | static_cast<std::uint32_t>(block_size);
					blocks.append(use_lz4 ? compressed.data() : data.data() + position, block_size);
					position += size;
				}

				if (!header.count)
				{
					XPakBlockHeader skip{};
					skip.count = 1;
					skip.commands[0] = XPAK_BLOCK_SKIP << 24 | static_cast<std::uint32_t>(window_end - group_start - sizeof(skip));
					result.append(reinterpret_cast<const char*>(&skip), sizeof(skip));
					result.resize(window_end - file_offset);
					window_end = get_read_end(window_end);
					continue;
				}

				result.append(reinterpret_cast<const char*>(&header), sizeof(header));
				result.append(blocks);
				result.resize((result.size() + 0x7F) & ~0x7Full);
				if (file_offset + result.size() == window_end)
				{
					window_end = get_read_end(window_end);
				}
			}

			return result;
		}

		void pad_section(std::ofstream& file)
		{
			const auto position = static_cast<std::uint64_t>(file.tellp());
			const auto padded = (position + 0x3FFFF) & ~0x3FFFFull;
			const std::string padding(padded - position, '\0');
			file.write(padding.data(), static_cast<std::streamsize>(padding.size()));
		}
	}

	std::uint64_t make_key(const std::string_view data)
	{
		auto key = 0xCBF29CE484222325ull;
		for (const auto c : data)
		{
			key = (key ^ static_cast<std::uint8_t>(c)) * 0x100000001B3ull;
		}

		return key & 0x7FFFFFFFFFFFFFFFull;
	}

	void write(const std::filesystem::path& path, const std::vector<std::uint64_t>& keys, const std::function<std::string(std::uint64_t)>& read_entry)
	{
		std::ofstream file(path, std::ios::binary | std::ios::trunc);
		if (!file)
		{
			throw std::runtime_error(std::format("could not write \"{}\"", path.string()));
		}

		XPakHeader header{};
		header.magic = 0x4950414B;
		header.version = 0xA;
		header.unknown8 = 1;

		file.write(reinterpret_cast<const char*>(&header), sizeof(header));
		pad_section(file);

		std::vector<XPakHashEntry> hashes;
		header.dataOffset = static_cast<std::uint64_t>(file.tellp());
		for (const auto key : keys)
		{
			const auto encoded = encode(read_entry(key), static_cast<std::uint64_t>(file.tellp()));
			hashes.push_back({key, static_cast<std::uint64_t>(file.tellp()) - header.dataOffset, encoded.size()});
			file.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
		}

		header.fileCount = hashes.size();
		header.dataSize = static_cast<std::uint64_t>(file.tellp()) - header.dataOffset;
		pad_section(file);

		header.hashCount = hashes.size();
		header.hashOffset = static_cast<std::uint64_t>(file.tellp());
		header.hashSize = hashes.size() * sizeof(XPakHashEntry);
		file.write(reinterpret_cast<const char*>(hashes.data()), static_cast<std::streamsize>(header.hashSize));
		pad_section(file);

		header.unknown50 = static_cast<std::uint64_t>(file.tellp());
		header.indexOffset = header.unknown50;
		header.size = header.unknown50;

		file.seekp(0);
		file.write(reinterpret_cast<const char*>(&header), sizeof(header));
	}
}
