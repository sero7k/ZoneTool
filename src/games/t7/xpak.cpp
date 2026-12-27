#include <std_include.hpp>
#include "t7.hpp"
#include "xpak.hpp"

#include <io/game_files.hpp>
#include <utils/io.hpp>

#include <lz4.h>

#include <list>
#include <thread>

namespace zonetool::t7::xpak
{
	namespace
	{
		std::mutex mutex;
		std::deque<file> files;
		std::unordered_map<std::uint64_t, std::vector<entry>> entries;
		std::unordered_map<const file*, HANDLE> open_files;
		std::vector<std::filesystem::path> extra_folders;
		std::unordered_set<std::wstring> indexed_files;
		bool loaded = false;

		std::mutex shared_mutex;
		std::list<shared_entry> shared; // most recent first
		std::unordered_map<std::uint64_t, std::list<shared_entry>::iterator> shared_by_key;
		std::size_t shared_size = 0;

		std::jthread preloader;

		HANDLE open_file(const file& source, const DWORD flags)
		{
			return CreateFileW(source.path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, flags, nullptr);
		}

		HANDLE get_handle(const file& source)
		{
			std::lock_guard _(mutex);
			const auto [handle, inserted] = open_files.try_emplace(&source, INVALID_HANDLE_VALUE);
			if (inserted)
			{
				handle->second = open_file(source, FILE_FLAG_RANDOM_ACCESS);
			}
			return handle->second;
		}

		bool read_at(const HANDLE handle, const std::uint64_t offset, const std::size_t size, void* buffer)
		{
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

		bool read_index(file& source)
		{
			const auto handle = open_file(source, FILE_FLAG_RANDOM_ACCESS);
			if (handle == INVALID_HANDLE_VALUE)
			{
				return false;
			}
			const auto _ = gsl::finally([&] { CloseHandle(handle); });

			XPakHeader header{};
			if (!read_at(handle, 0, sizeof(header), &header) || header.magic != 0x4950414B)
			{
				ZONETOOL_WARNING("Skipping \"%s\": not an xpak", source.path.string().data());
				return false;
			}

			source.data_offset = header.dataOffset;
			source.hashes.resize(header.hashCount);
			return read_at(handle, header.hashOffset, source.hashes.size() * sizeof(XPakHashEntry), source.hashes.data());
		}

		std::string get_index_path()
		{
			return filesystem::get_cache_path("t7_xpaks.bin");
		}

		template <typename T>
		void write_value(std::string& data, const T& value)
		{
			data.append(reinterpret_cast<const char*>(&value), sizeof(T));
		}

		template <typename T>
		bool read_value(std::string_view& data, T& value)
		{
			if (data.size() < sizeof(T))
			{
				return false;
			}
			std::memcpy(&value, data.data(), sizeof(T));
			data.remove_prefix(sizeof(T));
			return true;
		}

		std::unordered_map<std::wstring, file> read_index_cache()
		{
			std::unordered_map<std::wstring, file> cached;
			std::string data;
			if (!utils::io::read_file(get_index_path(), &data))
			{
				return cached;
			}

			std::string_view rest = data;
			std::uint32_t path_size;
			while (read_value(rest, path_size) && rest.size() / sizeof(wchar_t) >= path_size)
			{
				std::wstring path(path_size, L'\0');
				std::memcpy(path.data(), rest.data(), path_size * sizeof(wchar_t));
				rest.remove_prefix(path_size * sizeof(wchar_t));
				file source{};
				std::uint64_t count;
				if (!read_value(rest, source.size) || !read_value(rest, source.write_time) || !read_value(rest, source.data_offset)
					|| !read_value(rest, count) || rest.size() / sizeof(XPakHashEntry) < count)
				{
					break;
				}
				source.hashes.resize(count);
				std::memcpy(source.hashes.data(), rest.data(), count * sizeof(XPakHashEntry));
				rest.remove_prefix(count * sizeof(XPakHashEntry));
				cached.emplace(path, std::move(source));
			}
			return cached;
		}

		void write_index_cache()
		{
			std::string data;
			for (const auto& source : files)
			{
				const auto path = source.path.wstring();
				write_value(data, static_cast<std::uint32_t>(path.size()));
				data.append(reinterpret_cast<const char*>(path.data()), path.size() * sizeof(wchar_t));
				write_value(data, source.size);
				write_value(data, source.write_time);
				write_value(data, source.data_offset);
				write_value(data, static_cast<std::uint64_t>(source.hashes.size()));
				data.append(reinterpret_cast<const char*>(source.hashes.data()), source.hashes.size() * sizeof(XPakHashEntry));
			}
			utils::io::write_file(get_index_path(), data);
		}

		void index_folders(const std::vector<std::filesystem::path>& folders)
		{
			auto cached = read_index_cache();
			auto changed = false;
			std::error_code error;
			for (const auto& folder : folders)
			{
				for (const auto& found : std::filesystem::recursive_directory_iterator(folder, error))
				{
					if (!found.is_regular_file(error) || found.path().extension() != ".xpak")
					{
						continue;
					}
					auto key = std::filesystem::absolute(found.path(), error).wstring();
					std::ranges::transform(key, key.begin(), ::towlower);
					if (!indexed_files.insert(key).second)
					{
						continue;
					}

					file source{ found.path(), found.file_size(error), found.last_write_time(error).time_since_epoch().count() };
					const auto known = cached.find(source.path.wstring());
					if (known != cached.end() && known->second.size == source.size && known->second.write_time == source.write_time)
					{
						source.data_offset = known->second.data_offset;
						source.hashes = std::move(known->second.hashes);
					}
					else if (read_index(source))
					{
						changed = true;
					}
					else
					{
						continue;
					}

					const auto& added = files.emplace_back(std::move(source));
					for (const auto& hash : added.hashes)
					{
						entries[hash.key].emplace_back(&added, added.data_offset + hash.offset, hash.size & 0xFFFFFFFFFFFFFF);
					}
				}
			}

			if (changed)
			{
				write_index_cache();
			}
		}

		void load_index()
		{
			if (loaded)
			{
				return;
			}

			loaded = true;
			index_folders(folders());
		}

		std::vector<entry> find_entries(const std::uint64_t key)
		{
			std::lock_guard _(mutex);
			load_index();
			const auto found = entries.find(key);
			return found != entries.end() ? found->second : std::vector<entry>{};
		}

		std::vector<std::uint8_t> decode(const char* data, const std::size_t data_size, const std::size_t size)
		{
			std::vector<std::uint8_t> out(size);
			std::size_t pos = 0;
			std::size_t written = 0;

			while (pos + sizeof(XPakBlockHeader) <= data_size && written < size)
			{
				XPakBlockHeader header{};
				std::memcpy(&header, data + pos, sizeof(header));
				pos += sizeof(header);

				if (header.count > std::size(header.commands))
				{
					break;
				}

				for (auto i = 0u; i < header.count && written < size; i++)
				{
					const std::size_t block_size = header.commands[i] & 0xFFFFFF;
					const auto type = static_cast<XPakBlockType>(header.commands[i] >> 24);
					if (pos + block_size > data_size)
					{
						return {};
					}

					const auto* block = data + pos;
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

		void read_ahead(const std::vector<entry>& order, const std::stop_token& stop)
		{
			constexpr std::uint64_t max_gap = 0x100000;
			std::vector<std::uint8_t> buffer(0x400000);
			for (auto i = 0u; i < order.size();)
			{
				const auto* source = order[i].source;
				const auto handle = open_file(*source, 0);
				for (; i < order.size() && order[i].source == source && !stop.stop_requested();)
				{
					const auto begin = order[i].offset;
					auto end = begin;
					for (; i < order.size() && order[i].source == source && order[i].offset <= end + max_gap; i++)
					{
						end = std::max(end, order[i].offset + order[i].size);
					}
					for (auto at = begin; at < end && handle != INVALID_HANDLE_VALUE && !stop.stop_requested(); at += buffer.size())
					{
						read_at(handle, at, std::min<std::uint64_t>(buffer.size(), end - at), buffer.data());
					}
				}
				if (handle != INVALID_HANDLE_VALUE)
				{
					CloseHandle(handle);
				}
				if (stop.stop_requested())
				{
					return;
				}
			}
		}
	}

	std::vector<std::uint8_t> read(const std::uint64_t key, const std::size_t size, const bool allow_short)
	{
		std::vector<std::uint8_t> longest;
		for (const auto& candidate : find_entries(key))
		{
			const auto handle = get_handle(*candidate.source);
			const auto data = std::make_unique_for_overwrite<char[]>(candidate.size);
			if (handle == INVALID_HANDLE_VALUE || !read_at(handle, candidate.offset, candidate.size, data.get()))
			{
				continue;
			}

			auto pixels = decode(data.get(), candidate.size, size);
			if (pixels.size() == size)
			{
				return pixels;
			}

			if (allow_short && pixels.size() > longest.size())
			{
				longest = std::move(pixels);
			}
		}

		return longest;
	}

	shared_data read_shared(const std::uint64_t key, const std::size_t size)
	{
		constexpr std::size_t max_shared_size = 0x40000000;
		{
			std::lock_guard _(shared_mutex);
			const auto found = shared_by_key.find(key);
			if (found != shared_by_key.end() && found->second->data->size() == size)
			{
				shared.splice(shared.begin(), shared, found->second);
				return found->second->data;
			}
		}

		const auto data = std::make_shared<const std::vector<std::uint8_t>>(read(key, size));
		std::lock_guard _(shared_mutex);
		if (!shared_by_key.contains(key))
		{
			shared.emplace_front(key, data);
			shared_by_key.emplace(key, shared.begin());
			shared_size += data->size();
			while (shared_size > max_shared_size && shared.size() > 1)
			{
				shared_size -= shared.back().data->size();
				shared_by_key.erase(shared.back().key);
				shared.pop_back();
			}
		}
		return data;
	}

	void preload(const std::vector<std::uint64_t>& keys)
	{
		std::vector<entry> order;
		{
			std::lock_guard _(mutex);
			load_index();
			for (const auto key : keys)
			{
				if (const auto found = entries.find(key); found != entries.end())
				{
					order.push_back(found->second.front());
				}
			}
		}
		std::ranges::sort(order, {}, [](const entry& e) { return std::pair(e.source, e.offset); });

		preloader = std::jthread([order = std::move(order)](const std::stop_token& stop)
		{
			const auto start = std::chrono::steady_clock::now();
			read_ahead(order, stop);
			const auto size = std::accumulate(order.begin(), order.end(), std::uint64_t{}, [](const std::uint64_t sum, const entry& e) { return sum + e.size; });
			ZONETOOL_INFO("read %zu xpak entries (%llu MB) ahead in %lld s", order.size(), size >> 20,
				std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start).count());
		});
	}

	std::vector<std::filesystem::path> folders()
	{
		std::vector all{ game_files::get().path("") };
		all.insert(all.end(), extra_folders.begin(), extra_folders.end());
		return all;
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
			index_folders({ folder });
		}
	}

	void clear()
	{
		if (preloader.joinable())
		{
			preloader.request_stop();
			preloader.join();
		}
		{
			std::lock_guard _(shared_mutex);
			shared.clear();
			shared_by_key.clear();
			shared_size = 0;
		}

		std::lock_guard _(mutex);
		for (const auto& [path, handle] : open_files)
		{
			if (handle != INVALID_HANDLE_VALUE)
			{
				CloseHandle(handle);
			}
		}
		open_files.clear();
		entries.clear();
		files.clear();
		indexed_files.clear();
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
