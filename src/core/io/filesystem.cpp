#include <std_include.hpp>
#include "filesystem.hpp"

#include <cwctype>
#include <shared_mutex>
#include <utils/io.hpp>

namespace zonetool
{
	namespace filesystem
	{
		namespace
		{
			std::string fastfile;
			std::vector<std::pair<std::string, std::string>> renamed_sources;
			std::string dump_folder;
			std::string zone_folder = "zone\\";
			std::string fastfile_folder;
			std::string output_folder;
			std::string cache_game = "none";
			std::string cache_root;
			std::string language_name = "english";
			std::string language_code = "en";

			std::shared_mutex dir_cache_mutex;
			std::unordered_map<std::wstring, std::unordered_set<std::wstring>> dir_cache;

			std::wstring to_lower_wide(std::wstring str)
			{
				for (auto& ch : str)
				{
					ch = static_cast<wchar_t>(std::towlower(ch));
				}
				return str;
			}

			void clear_dir_cache()
			{
				std::unique_lock lock(dir_cache_mutex);
				dir_cache.clear();
			}

			void invalidate_dir_cache_for(const std::filesystem::path& path)
			{
				std::unique_lock lock(dir_cache_mutex);
				if (dir_cache.empty())
				{
					return;
				}

				const auto parent = to_lower_wide(long_path(path.parent_path()).wstring());
				dir_cache.erase(parent);
			}

			bool dir_contains_file(const std::filesystem::path& dir, const std::wstring& filename_lower)
			{
				const auto long_dir = long_path(dir).wstring();
				const auto key = to_lower_wide(long_dir);

				{
					std::shared_lock lock(dir_cache_mutex);
					if (const auto it = dir_cache.find(key); it != dir_cache.end())
					{
						return it->second.contains(filename_lower);
					}
				}

				std::unordered_set<std::wstring> entries;
				WIN32_FIND_DATAW find_data{};
				auto pattern = long_dir;
				if (!pattern.empty() && pattern.back() != L'\\')
				{
					pattern += L'\\';
				}
				pattern += L'*';

				const auto handle = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &find_data,
					FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
				if (handle != INVALID_HANDLE_VALUE)
				{
					do
					{
						if (find_data.cFileName[0] == L'.'
							&& (find_data.cFileName[1] == L'\0'
								|| (find_data.cFileName[1] == L'.' && find_data.cFileName[2] == L'\0')))
						{
							continue;
						}

						entries.emplace(to_lower_wide(find_data.cFileName));
					} while (FindNextFileW(handle, &find_data));
					FindClose(handle);
				}

				const auto found = entries.contains(filename_lower);
				std::unique_lock lock(dir_cache_mutex);
				dir_cache.emplace(key, std::move(entries));
				return found;
			}

			bool cached_exists(const std::string& search_path, const std::string& name)
			{
				if (name.find("..") != std::string::npos)
				{
					return std::filesystem::exists(long_path(search_path + name));
				}

				const auto slash = name.find_last_of("\\/");
				const auto dir = slash == std::string::npos
					? std::filesystem::path(search_path)
					: std::filesystem::path(search_path + name.substr(0, slash));
				const auto file = slash == std::string::npos ? name : name.substr(slash + 1);
				if (file.empty())
				{
					return std::filesystem::exists(long_path(search_path + name));
				}

				std::wstring file_w(file.begin(), file.end());
				return dir_contains_file(dir, to_lower_wide(std::move(file_w)));
			}

			errno_t open_long_path(FILE*& fp, const std::filesystem::path& path, const std::string& mode)
			{
				return _wfopen_s(&fp, long_path(path).c_str(), std::wstring(mode.begin(), mode.end()).data());
			}

			std::string get_renamed_source_path(const std::string& path)
			{
				for (const auto& [name, source_name] : renamed_sources)
				{
					if (const auto offset = path.find(name); offset != std::string::npos)
					{
						return path.substr(0, offset) + source_name + path.substr(offset + name.size());
					}
				}

				return {};
			}
		}

		std::filesystem::path long_path(const std::filesystem::path& path)
		{
			return LR"(\\?\)" + std::filesystem::absolute(path).lexically_normal().wstring();
		}

		file::file(const std::string& filepath_)
		{
			this->initialize(filepath_);
		}

		void file::initialize(const std::filesystem::path& filepath_)
		{
			if (filepath_.empty())
			{
				return;
			}

			this->filepath = filepath_;
			this->parent_path = this->filepath.parent_path().string();
			this->filename = this->filepath.filename().string();
		}

		file::file()
		{
			this->fp = nullptr;
		}

		file::file(const file& other) : file(other.filepath.generic_string())
		{
		}

		file::file(file&& other) noexcept
		{
			this->initialize(other.filepath);
			this->fp = other.fp;
			other.fp = nullptr;
		}

		file& file::operator=(const file& other)
		{
			if (&other != this)
			{
				this->close();
				this->initialize(other.filepath);
			}

			return *this;
		}

		file& file::operator=(file&& other) noexcept
		{
			if (&other != this)
			{
				this->close();
				this->initialize(other.filepath);
				this->fp = other.fp;
				other.fp = nullptr;
			}

			return *this;
		}

		file::~file()
		{
			this->close();
		}

		FILE* file::get_fp()
		{
			return this->fp;
		}

		bool file::exists(bool use_path)
		{
			this->open("rb", use_path);
			if (this->fp)
			{
				this->close();
				return true;
			}
			return false;
		}

		bool file::exists()
		{
			return this->exists(true);
		}

		errno_t file::open(std::string mode, bool use_path, bool is_zone)
		{
			if (use_path)
			{
				if (mode[0] == 'r')
				{
					auto path = get_file_path(this->filepath.string());
					if (!path.empty())
					{
						return open_long_path(this->fp, path + this->filepath.string(), mode);
					}

					const auto source_path = get_renamed_source_path(this->filepath.string());
					path = source_path.empty() ? "" : get_file_path(source_path);
					if (!path.empty())
					{
						return open_long_path(this->fp, path + source_path, mode);
					}
				}
				if (mode[0] == 'w' || mode[0] == 'a')
				{
					auto path = get_dump_path();
					auto dir = path + this->parent_path;
					create_directory(dir);
					const auto full = path + this->filepath.string();
					invalidate_dir_cache_for(full);
					return open_long_path(this->fp, full, mode);
				}
			}
			if (is_zone)
			{
				if (mode[0] == 'r')
				{
					auto path = get_zone_path(this->filepath.string());
					if (!path.empty())
					{
						return open_long_path(this->fp, path + this->filepath.string(), mode);
					}
				}
				if (mode[0] == 'w' || mode[0] == 'a')
				{
					auto path = get_zone_path();
					return open_long_path(this->fp, path + this->filepath.string(), mode);
				}
			}
			return open_long_path(this->fp, this->filepath.string(), mode);
		}

		size_t file::write_string(const std::string& str)
		{
			if (this->fp)
			{
				return fwrite(str.data(), str.size() + 1, 1, this->fp);
			}
			return 0;
		}

		size_t file::write_string(const char* str)
		{
			return this->write_string(std::string(str));
		}

		size_t file::write(const void* buffer, size_t size, size_t count)
		{
			if (this->fp)
			{
				return fwrite(buffer, size, count, this->fp);
			}
			return 0;
		}

		size_t file::write(const std::string& str)
		{
			return this->write(str.data(), str.size(), 1);
		}

		int file::seek(size_t offset, int origin)
		{
			return _fseeki64(this->fp, offset, origin);
		}

		size_t file::tell()
		{
			return _ftelli64(this->fp);
		}

		size_t file::read_string(std::string* str)
		{
			if (this->fp)
			{
				str->clear();
				int c = 0;
				while ((c = fgetc(this->fp)) != EOF && c != '\0')
				{
					str->push_back(static_cast<char>(c));
				}
			}
			return 0;
		}

		size_t file::read(void* buffer, size_t size, size_t count)
		{
			if (this->fp)
			{
				return fread(buffer, size, count, this->fp);
			}
			return 0;
		}

		int file::close()
		{
			if (this->fp)
			{
				const auto result = fclose(this->fp);
				this->fp = nullptr;
				return result;
			}
			return -1;
		}

		bool file::create_path()
		{
			return create_directory(this->parent_path);
		}

		std::size_t file::size()
		{
			if (this->fp)
			{
				auto i = _ftelli64(this->fp);
				_fseeki64(this->fp, 0, SEEK_END);

				auto ret = _ftelli64(this->fp);
				_fseeki64(this->fp, i, SEEK_SET);

				return ret;
			}

			return 0;
		}

		std::vector<std::uint8_t> file::read_bytes(std::size_t size)
		{
			if (this->fp && size)
			{
				// alloc vector
				std::vector<std::uint8_t> buffer;
				buffer.resize(size);

				// read data
				fread(&buffer[0], size, 1, this->fp);

				// return data
				return buffer;
			}

			return {};
		}

		std::vector<std::string> load_extra_search_paths(const std::string& dir)
		{
			std::vector<std::string> paths;
			if (!utils::io::directory_exists(dir))
			{
				return {};
			}

			const auto folders = utils::io::list_files(dir);

			for (const auto& folder : folders)
			{
				if (utils::io::directory_exists(folder))
				{
					paths.emplace_back(folder + "\\");
				}
			}

			return paths;
		}

		std::vector<std::string>& get_search_paths()
		{
			static std::vector<std::string> paths;
			return paths;
		}

		void add_path(const std::string& path, bool insert_at_beginning)
		{
			if (path.empty())
			{
				return;
			}

			clear_dir_cache();
			auto& search_paths = get_search_paths();
			if (insert_at_beginning)
			{
				search_paths.insert(search_paths.begin(), path + "\\");
			}
			else
			{
				search_paths.push_back(path + "\\");
			}
		}

		void add_paths_from_directory(const std::string& dir, bool insert_at_beginning)
		{
			clear_dir_cache();
			const auto extra_paths = load_extra_search_paths(dir);
			auto& search_paths = get_search_paths();
			search_paths.insert(insert_at_beginning ? search_paths.begin() : search_paths.end(), 
				extra_paths.begin(), extra_paths.end());
		}

		void set_fastfile(const std::string& ff)
		{
			clear_dir_cache();
			auto& search_paths = get_search_paths();

			search_paths.clear();
			search_paths.emplace_back("zonetool\\" + ff + "\\");
			search_paths.emplace_back("zonetool\\");
			add_paths_from_directory("zonetool_paths");

			fastfile = ff;
			dump_folder.clear();
			renamed_sources.clear();
		}

		void add_renamed_source(const std::string& name, const std::string& source_name)
		{
			renamed_sources.emplace_back(name, source_name);
			std::ranges::sort(renamed_sources, std::ranges::greater{}, [](const auto& source) { return source.first.size(); });
		}

		const std::string& get_fastfile()
		{
			return fastfile;
		}

		void set_zone_folder(const std::filesystem::path& folder)
		{
			zone_folder = folder.string() + "\\";
		}

		const std::string& get_zone_folder()
		{
			return zone_folder;
		}

		void set_cache_game(const std::string& game)
		{
			cache_game = game;
		}

		void set_cache_root(const std::filesystem::path& folder)
		{
			if (folder.empty())
			{
				cache_root.clear();
				return;
			}

			cache_root = folder.lexically_normal().make_preferred().string();
			if (!cache_root.empty() && cache_root.back() != '\\')
			{
				cache_root += '\\';
			}
		}

		std::string get_cache_path(const std::string& name)
		{
			if (!cache_root.empty())
			{
				return cache_root + cache_game + "\\" + name;
			}

			char env_cache[MAX_PATH]{};
			const auto env_size = GetEnvironmentVariableA("ZONETOOL_CACHE_PATH", env_cache, MAX_PATH);
			if (env_size > 0 && env_size < MAX_PATH)
			{
				std::string root(env_cache, env_size);
				if (!root.empty() && root.back() != '\\' && root.back() != '/')
				{
					root += '\\';
				}
				return root + cache_game + "\\" + name;
			}

			char local_app_data[MAX_PATH]{};
			const auto size = GetEnvironmentVariableA("LOCALAPPDATA", local_app_data, MAX_PATH);
			const auto root = size > 0 && size < MAX_PATH ? std::string(local_app_data) + "\\zonetool\\" : std::string("zonetool_cache\\");
			return root + cache_game + "\\" + name;
		}

		void set_output_folder(const std::string& folder)
		{
			output_folder = folder.empty() ? std::string{} : folder + "\\";
		}

		void set_fastfile_folder(const std::filesystem::path& folder)
		{
			fastfile_folder = folder.empty() ? "" : folder.string() + "\\";
		}

		std::string get_zone_path(const std::string& name)
		{
			if (!name.empty() && !fastfile_folder.empty() && std::filesystem::exists(fastfile_folder + name))
			{
				return fastfile_folder;
			}

			if (std::filesystem::exists(zone_folder + name))
			{
				return zone_folder;
			}

			return "";
		}

		void set_language(const std::string& name, const std::string& code)
		{
			language_name = name;
			language_code = code;
		}

		const std::string& get_language_name()
		{
			return language_name;
		}

		const std::string& get_language_code()
		{
			return language_code;
		}

		std::string get_file_path(const std::string& name)
		{
			const auto& search_paths = get_search_paths();
			for (const auto& search_path : search_paths)
			{
				const auto base = (!search_path.empty() && search_path.back() == '\\') ? search_path : search_path + "\\"s;
				if (cached_exists(base, name))
				{
					return base;
				}
			}

			return "";
		}

		void set_dump_folder(const std::string& name)
		{
			dump_folder = name;
		}

		std::string get_dump_path()
		{
			auto fastfile_dir = fastfile;
			if (!dump_folder.empty())
			{
				fastfile_dir = dump_folder;
			}
			else if (fastfile.starts_with("mp_wm_") || fastfile.starts_with("mp_vm_"))
			{
				fastfile_dir = "weapon_models";
			}
			else if (fastfile.ends_with("_tr"))
			{
				fastfile_dir = "transient_assets";
			}

			auto path = "dump\\" + fastfile_dir + "\\";
			if (!std::filesystem::exists(path))
			{
				create_directory(path);
			}

			return path;
		}

		std::string get_output_path()
		{
			const auto& folder = output_folder.empty() ? zone_folder : output_folder;
			create_directory(folder);
			return folder;
		}

		bool create_directory(const std::string& name)
		{
			if (!name.empty())
			{
				const auto created = std::filesystem::create_directories(long_path(name));
				if (created)
				{
					clear_dir_cache();
				}
				return created;
			}
			return false;
		}
	}
}