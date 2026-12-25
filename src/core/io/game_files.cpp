#include <std_include.hpp>
#include "game_files.hpp"

#include <shared_mutex>
#include <utils/io.hpp>

namespace zonetool::game_files
{
	namespace
	{
		std::unique_ptr<source> current_source;

		bool has_extension(const std::filesystem::path& path, const std::string_view extension)
		{
			return path.extension() == extension;
		}

		struct handle_cache
		{
			std::shared_mutex mutex;
			std::unordered_map<std::wstring, HANDLE> handles;

			~handle_cache()
			{
				this->clear();
			}

			void clear()
			{
				std::unique_lock lock(this->mutex);
				for (const auto& [_, handle] : this->handles)
				{
					CloseHandle(handle);
				}
				this->handles.clear();
			}

			HANDLE get(const std::filesystem::path& path)
			{
				const auto key = path.wstring();
				{
					std::shared_lock lock(this->mutex);
					if (const auto it = this->handles.find(key); it != this->handles.end())
					{
						return it->second;
					}
				}

				const auto handle = CreateFileW(key.c_str(), GENERIC_READ,
					FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
					FILE_ATTRIBUTE_NORMAL, nullptr);
				if (handle == INVALID_HANDLE_VALUE)
				{
					return INVALID_HANDLE_VALUE;
				}

				std::unique_lock lock(this->mutex);
				const auto [it, inserted] = this->handles.emplace(key, handle);
				if (!inserted)
				{
					CloseHandle(handle);
				}
				return it->second;
			}
		};

		handle_cache read_handles;

		bool read_disk(const std::filesystem::path& path, const std::uint64_t offset, const std::size_t size, void* buffer)
		{
			const auto handle = read_handles.get(path);
			if (handle == INVALID_HANDLE_VALUE)
			{
				return false;
			}

			auto* dst = static_cast<std::uint8_t*>(buffer);
			auto remaining = size;
			auto pos = offset;
			while (remaining > 0)
			{
				const auto chunk = static_cast<DWORD>(std::min<std::size_t>(remaining, 0x7FFFF000u));
				OVERLAPPED overlapped{};
				overlapped.Offset = static_cast<DWORD>(pos & 0xFFFFFFFFu);
				overlapped.OffsetHigh = static_cast<DWORD>(pos >> 32);

				DWORD bytes_read = 0;
				if (!ReadFile(handle, dst, chunk, &bytes_read, &overlapped) || bytes_read == 0)
				{
					return false;
				}

				dst += bytes_read;
				pos += bytes_read;
				remaining -= bytes_read;
			}

			return true;
		}

		class folder_source final : public source
		{
		public:
			explicit folder_source(std::filesystem::path folder)
				: folder_(std::move(folder))
			{
			}

			std::string description() const override
			{
				return this->folder_.string();
			}

			std::vector<std::string> list(const std::string_view extension) const override
			{
				std::vector<std::string> names;
				if (!std::filesystem::is_directory(this->folder_))
				{
					return names;
				}

				for (const auto& entry : std::filesystem::recursive_directory_iterator(this->folder_))
				{
					if (entry.is_regular_file() && has_extension(entry.path(), extension))
					{
						names.emplace_back(entry.path().lexically_relative(this->folder_).string());
					}
				}

				return names;
			}

			bool exists(const std::string& name) const override
			{
				return std::filesystem::is_regular_file(this->folder_ / name);
			}

			std::filesystem::path path(const std::string& name) const override
			{
				return this->folder_ / name;
			}

			bool read(const std::string& name, std::string& data) const override
			{
				return utils::io::read_file((this->folder_ / name).string(), &data);
			}

			bool read(const std::string& name, const std::uint64_t offset, const std::size_t size, void* buffer) const override
			{
				return read_disk(this->folder_ / name, offset, size, buffer);
			}

		private:
			std::filesystem::path folder_;
		};
	}

	namespace
	{
		std::filesystem::path usermaps_folder = "usermaps";

		std::optional<std::filesystem::path> find_usermap_zone(const std::filesystem::path& file_name)
		{
			const auto& usermaps = usermaps_folder;
			std::error_code error;
			if (!std::filesystem::is_directory(usermaps, error))
			{
				return {};
			}

			auto map = file_name.stem().string();
			constexpr std::string_view load_suffix = "_load";
			if (map.ends_with(load_suffix))
			{
				map.resize(map.size() - load_suffix.size());
			}

			if (const auto direct = usermaps / map / file_name; std::filesystem::is_regular_file(direct, error))
			{
				return std::filesystem::absolute(direct);
			}

			for (const auto& folder : std::filesystem::directory_iterator(usermaps, error))
			{
				if (const auto path = folder.path() / file_name; folder.is_directory(error) && std::filesystem::is_regular_file(path, error))
				{
					return std::filesystem::absolute(path);
				}
			}

			return {};
		}
	}

	std::unique_ptr<source> open_folder(const std::filesystem::path& folder)
	{
		return std::make_unique<folder_source>(folder);
	}

	void set_usermaps_folder(const std::filesystem::path& folder)
	{
		usermaps_folder = folder;
	}

	void set(std::unique_ptr<source> source)
	{
		read_handles.clear();
		current_source = std::move(source);
	}

	std::unique_ptr<source> exchange(std::unique_ptr<source> source)
	{
		read_handles.clear();
		return std::exchange(current_source, std::move(source));
	}

	const source& get()
	{
		if (!current_source)
		{
			current_source = open_folder("zone");
		}

		return *current_source;
	}

	std::vector<std::filesystem::path> list_zones()
	{
		std::vector<std::filesystem::path> zones;
		for (const auto& name : get().list(".ff"))
		{
			zones.emplace_back(get().path(name));
		}

		return zones;
	}

	std::optional<std::filesystem::path> find_zone(const std::string_view name)
	{
		const auto file_name = std::filesystem::path(name).replace_extension(".ff");
		if (get().exists(file_name.string()))
		{
			return get().path(file_name.string());
		}

		for (const auto& entry : get().list(".ff"))
		{
			if (std::filesystem::path(entry).filename() == file_name)
			{
				return get().path(entry);
			}
		}

		if (const auto usermap = find_usermap_zone(file_name))
		{
			return usermap;
		}

		if (std::filesystem::is_regular_file(file_name))
		{
			return std::filesystem::absolute(file_name);
		}

		return {};
	}

	bool read(const std::filesystem::path& path, std::string& data)
	{
		if (!path.is_absolute() && get().read(path.string(), data))
		{
			return true;
		}

		return utils::io::read_file(path.string(), &data);
	}

	bool read(const std::filesystem::path& path, const std::uint64_t offset, const std::size_t size, void* buffer)
	{
		if (!path.is_absolute() && get().read(path.string(), offset, size, buffer))
		{
			return true;
		}

		return read_disk(path, offset, size, buffer);
	}
}
