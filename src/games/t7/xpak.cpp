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
		std::unordered_map<std::wstring, HANDLE> open_files;
		std::vector<std::filesystem::path> extra_folders;
		std::unordered_set<std::wstring> indexed_files;
		bool loaded = false;

		HANDLE get_handle(const std::filesystem::path& path)
		{
			const auto key = path.wstring();
			std::lock_guard _(mutex);
			if (const auto found = open_files.find(key); found != open_files.end())
			{
				return found->second;
			}
			const auto handle = CreateFileW(key.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
				FILE_FLAG_RANDOM_ACCESS, nullptr);
			if (handle == INVALID_HANDLE_VALUE)
			{
				return INVALID_HANDLE_VALUE;
			}
			open_files.emplace(key, handle);
			return handle;
		}

		bool read_at(const std::filesystem::path& path, const std::uint64_t offset, const std::size_t size, void* buffer)
		{
			const auto handle = get_handle(path);
			if (handle == INVALID_HANDLE_VALUE)
			{
				return game_files::read(path, offset, size, buffer);
			}
			auto* dst = static_cast<std::uint8_t*>(buffer);
			std::size_t done = 0;
			while (done < size)
			{
				const auto at = offset + done;
				const auto chunk = static_cast<DWORD>(std::min<std::size_t>(size - done, 0x40000000u));
				OVERLAPPED ov{};
				ov.Offset = static_cast<DWORD>(at & 0xFFFFFFFFull);
				ov.OffsetHigh = static_cast<DWORD>(at >> 32);
				DWORD read_bytes = 0;
				if (!ReadFile(handle, dst + done, chunk, &read_bytes, &ov) || read_bytes == 0)
				{
					return false;
				}
				done += read_bytes;
			}
			return true;
		}

		void index_file(const std::filesystem::path& path)
		{
			std::error_code error;
			auto key = std::filesystem::weakly_canonical(path, error).wstring();
			std::ranges::transform(key, key.begin(), ::towlower);
			if (!indexed_files.insert(key).second)
			{
				return;
			}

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

		void index_folder(const std::filesystem::path& folder)
		{
			std::error_code error;
			for (const auto& file : std::filesystem::directory_iterator(folder, error))
			{
				if (file.is_regular_file(error) && file.path().extension() == ".xpak")
				{
					index_file(file.path());
				}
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

			for (const auto& folder : extra_folders)
			{
				index_folder(folder);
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

	std::vector<std::uint8_t> read(const std::uint64_t key, const std::size_t size, const bool allow_short)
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
			if (!read_at(candidate.file, candidate.offset, data.size(), data.data()))
			{
				continue;
			}

			if (auto pixels = decode(data, size); pixels.size() == size || (allow_short && !pixels.empty()))
			{
				return pixels;
			}
		}

		return {};
	}

	void add_folder(const std::filesystem::path& folder)
	{
		std::lock_guard _(mutex);
		if (folder.empty() || std::ranges::find(extra_folders, folder) != extra_folders.end())
		{
			return;
		}

		extra_folders.emplace_back(folder);
		if (loaded)
		{
			index_folder(folder);
		}
	}

	void clear()
	{
		std::lock_guard _(mutex);
		for (const auto& [path, handle] : open_files)
		{
			CloseHandle(handle);
		}
		open_files.clear();
		entries.clear();
		indexed_files.clear();
		loaded = false;
	}
}
