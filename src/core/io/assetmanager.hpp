#pragma once
#include "filesystem.hpp"
#include "../zone/zone_memory.hpp"

namespace zonetool
{
	namespace assetmanager
	{
		struct dump_entry
		{
			std::uintptr_t start;
			std::uintptr_t end;
		};

		struct dump_info
		{
			std::uint32_t index;
			std::uint32_t array_index;
		};

		enum dump_type : std::uint8_t
		{
			DUMP_TYPE_ERROR = 0,
			DUMP_TYPE_CHAR = 1,
			DUMP_TYPE_SHORT = 2,
			DUMP_TYPE_INT = 3,
			DUMP_TYPE_FLOAT = 4,
			DUMP_TYPE_INT64 = 5,
			DUMP_TYPE_STRING = 6,
			DUMP_TYPE_ASSET = 7,
			DUMP_TYPE_ARRAY = 8,
			DUMP_TYPE_OFFSET = 9,
			DUMP_TYPE_RAW = 10,
			DUMP_TYPE_COUNT = 11,
		};

		const std::uint8_t DUMP_EXISTING = 1;
		const std::uint8_t DUMP_NONEXISTING = 0;

		template <typename T>
		bool has_asset_name(const T& name)
		{
			if constexpr (std::is_pointer_v<T>)
			{
				return name != nullptr;
			}
			else
			{
				return asset_name_string(name).size() != 0;
			}
		}

		class dumper
		{
		private:
			filesystem::file file;
			std::vector<std::uint8_t> out_buffer;
			std::vector<dump_entry> dump_entries;
			std::unordered_map<std::uintptr_t, std::uint32_t> exact_start_index;
			std::vector<std::pair<std::uint32_t, dump_entry>> range_entries;

			template <typename T>
			bool get_entry_dumped(dump_entry entry, std::uint32_t* index, std::uint32_t* array_index)
			{
				std::uint32_t best = UINT32_MAX;
				std::uint32_t best_array_index = 0;

				if (const auto it = exact_start_index.find(entry.start); it != exact_start_index.end())
				{
					const auto idx = it->second;
					if (dump_entries[idx].end >= entry.end)
					{
						best = idx;
						best_array_index = 0;
					}
				}

				for (const auto& [idx, r] : range_entries)
				{
					if (idx >= best)
					{
						break;
					}

					if (r.start <= entry.start && r.end >= entry.end
						&& (entry.start - r.start) % sizeof(T) == 0)
					{
						best = idx;
						best_array_index = static_cast<std::uint32_t>((entry.start - r.start) / sizeof(T));
						break;
					}
				}

				if (best != UINT32_MAX)
				{
					*index = best;
					*array_index = best_array_index;
					return true;
				}

				*index = 0;
				*array_index = 0;
				return false;
			}

			void add_entry_dumped(dump_entry entry)
			{
				const auto idx = static_cast<std::uint32_t>(dump_entries.size());
				dump_entries.push_back(entry);
				exact_start_index.emplace(entry.start, idx);
				if (entry.end > entry.start)
				{
					range_entries.emplace_back(idx, entry);
				}
			}

			void append_bytes(const void* data, const std::size_t size)
			{
				if (size == 0)
				{
					return;
				}
				const auto* bytes = reinterpret_cast<const std::uint8_t*>(data);
				out_buffer.insert(out_buffer.end(), bytes, bytes + size);
			}

			void write_type(dump_type type)
			{
				out_buffer.push_back(static_cast<std::uint8_t>(type));
			}

			void write_existing(std::uint8_t existing)
			{
				out_buffer.push_back(existing);
			}

			void write_char_internal(std::int8_t c)
			{
				write_type(DUMP_TYPE_CHAR);
				append_bytes(&c, sizeof(c));
			}

			void write_short_internal(std::int16_t s)
			{
				write_type(DUMP_TYPE_SHORT);
				append_bytes(&s, sizeof(s));
			}

			void write_int_internal(std::int32_t s)
			{
				write_type(DUMP_TYPE_INT);
				append_bytes(&s, sizeof(s));
			}

			void write_float_internal(float f)
			{
				write_type(DUMP_TYPE_FLOAT);
				append_bytes(&f, sizeof(f));
			}

			void write_int64_internal(std::int64_t i64)
			{
				write_type(DUMP_TYPE_INT64);
				append_bytes(&i64, sizeof(i64));
			}

			void write_string_internal(const char* str)
			{
				append_bytes(str, std::strlen(str) + 1);
			}

			template <typename T>
			void write_internal(const T* data, std::size_t size = sizeof(T), std::size_t count = 1)
			{
				append_bytes(data, size * count);
			}

			template <typename T>
			void write_array_internal(const T* value, std::uint32_t array_size)
			{
				append_bytes(value, sizeof(T) * array_size);
			}

			void flush_buffer()
			{
				if (file.get_fp() && !out_buffer.empty())
				{
					file.write(out_buffer.data(), 1, out_buffer.size());
					out_buffer.clear();
				}
			}

		public:
			dumper(const std::string& name)
			{
				initialize(name);
			}

			dumper()
			{

			}

			~dumper()
			{
				close();
			}

			void initialize(const std::string& name, bool use_path = true)
			{
				close();
				file = filesystem::file(name);
				file.open("wb", use_path);

				out_buffer.clear();
				if (is_open())
				{
					out_buffer.reserve(64 * 1024);
				}
				dump_entries.clear();
				exact_start_index.clear();
				range_entries.clear();
			}

			bool is_open()
			{
				return file.get_fp() != nullptr;
			}

			auto open()
			{
				if (!is_open())
				{
					file.open("wb");
					if (is_open())
					{
						out_buffer.reserve(64 * 1024);
					}
				}
				return is_open();
			}

			auto open(const std::string& name, bool use_path = true)
			{
				if (!is_open())
				{
					initialize(name, use_path);
				}
				return is_open();
			}

			auto close()
			{
				flush_buffer();
				file.close();
				out_buffer.clear();
				dump_entries.clear();
				exact_start_index.clear();
				range_entries.clear();
			}

			void dump_char(std::int8_t c)
			{
				write_char_internal(c);
			}

			void dump_short(std::int16_t s)
			{
				write_short_internal(s);
			}

			void dump_int(std::int32_t i)
			{
				write_int_internal(i);
			}

			void dump_float(float f)
			{
				write_float_internal(f);
			}

			void dump_int64(std::int64_t i)
			{
				write_int64_internal(i);
			}

			void dump_string(char* str)
			{
				if (str)
				{
					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(str);
					entry.end = entry.start;
					dump_info info{ 0 };
					if (get_entry_dumped<char>(entry, &info.index, &info.array_index))
					{
						write_type(DUMP_TYPE_OFFSET);
						write_internal(&info.index);
						write_internal(&info.array_index);
						return;
					}

					add_entry_dumped(entry);

					write_type(DUMP_TYPE_STRING);
					write_existing(DUMP_EXISTING);

					write_string_internal(str);
				}
				else
				{
					write_type(DUMP_TYPE_STRING);
					write_existing(DUMP_NONEXISTING);
				}
			}

			void dump_string(const char* s)
			{
				dump_string(const_cast<char*>(s));
			}

			template <typename T>
			void dump_asset(T* asset)
			{
				if (asset && has_asset_name(asset->name))
				{
					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(asset);
					entry.end = entry.start;
					dump_info info{ 0 };
					if (get_entry_dumped<T>(entry, &info.index, &info.array_index))
					{
						write_type(DUMP_TYPE_OFFSET);
						write_internal(&info.index);
						write_internal(&info.array_index);
						assert(info.array_index == 0);
						return;
					}

					add_entry_dumped(entry);

					write_type(DUMP_TYPE_ASSET);
					write_existing(DUMP_EXISTING);

					if constexpr (std::is_convertible_v<decltype(asset->name), const char*>)
					{
						write_string_internal(asset->name);
					}
					else
					{
						write_string_internal(asset_name_string(asset->name).data());
					}
				}
				else
				{
					write_type(DUMP_TYPE_ASSET);
					write_existing(DUMP_NONEXISTING);
				}
			}

			template <typename T>
			bool dump_array(T* data, std::uint32_t array_size)
			{
				if (data && array_size)
				{
					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(data);
					entry.end = entry.start + (sizeof(T) * (array_size - 1));
					dump_info info{ 0 };
					if (get_entry_dumped<T>(entry, &info.index, &info.array_index))
					{
						write_type(DUMP_TYPE_OFFSET);
						write_internal(&info.index);
						write_internal(&info.array_index);
						return false;
					}

					add_entry_dumped(entry);

					write_type(DUMP_TYPE_ARRAY);
					write_existing(DUMP_EXISTING);

					write_internal(&array_size);
					write_array_internal(data, array_size);
					return true;
				}

				write_type(DUMP_TYPE_ARRAY);
				write_existing(DUMP_NONEXISTING);
				return false;
			}

			template <typename T>
			bool dump_array(const T* data, std::uint32_t array_size)
			{
				return dump_array<std::remove_const_t<T>>(const_cast<std::remove_const_t<T>*>(data), array_size);
			}

			template <typename T>
			void dump_single(T* asset)
			{
				dump_array<T>(asset, 1);
			}

			template <typename T>
			void dump_raw(T* data, std::uint32_t size)
			{
				if (data && size)
				{
					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(data);
					entry.end = entry.start;
					dump_info info{ 0 };
					if (get_entry_dumped<T>(entry, &info.index, &info.array_index))
					{
						write_type(DUMP_TYPE_OFFSET);
						write_internal(&info.index);
						write_internal(&info.array_index);
						return;
					}

					add_entry_dumped(entry);

					write_type(DUMP_TYPE_RAW);
					write_existing(DUMP_EXISTING);

					write_internal(&size);
					write_internal(data, size, 1);
				}
				else
				{
					write_type(DUMP_TYPE_RAW);
					write_existing(DUMP_NONEXISTING);
				}
			}
		};

		class reader
		{
		private:
			filesystem::file file;
			std::vector<std::uint8_t> buffer;
			std::size_t pos = 0;
			bool open_flag = false;
			std::vector<dump_entry> read_entries;
			zone_memory* memory;

			void load_into_memory()
			{
				buffer.clear();
				pos = 0;
				open_flag = false;
				if (!file.get_fp())
				{
					return;
				}

				const auto file_size = file.size();
				if (file_size > 0)
				{
					buffer.resize(file_size);
					file.read(buffer.data(), 1, file_size);
				}
				file.close();
				open_flag = true;
			}

			void read_bytes(void* dest, const std::size_t total)
			{
				if (total == 0)
				{
					return;
				}

				if (pos + total > buffer.size())
				{
					const auto avail = pos < buffer.size() ? buffer.size() - pos : 0;
					if (avail > 0)
					{
						std::memcpy(dest, buffer.data() + pos, avail);
					}
					std::memset(reinterpret_cast<std::uint8_t*>(dest) + avail, 0, total - avail);
					pos = buffer.size();
					return;
				}

				std::memcpy(dest, buffer.data() + pos, total);
				pos += total;
			}

			template <typename T>
			std::uintptr_t get_entry_read(dump_info info)
			{
				return read_entries[info.index].start + (sizeof(T) * info.array_index);
			}

			void add_entry_read(dump_entry entry)
			{
				read_entries.push_back(entry);
			}

			void read_type(dump_type* type)
			{
				read_bytes(type, sizeof(*type));
			}

			void read_existing(std::uint8_t* existing)
			{
				read_bytes(existing, sizeof(*existing));
			}

			void read_char_internal(std::int8_t* c)
			{
				dump_type type = DUMP_TYPE_ERROR;
				read_type(&type);
				if (type != DUMP_TYPE_CHAR)
				{
					printf("Reader error: Type not DUMP_TYPE_CHAR but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_CHAR");
				}
				read_bytes(c, sizeof(*c));
			}

			void read_short_internal(std::int16_t* s)
			{
				dump_type type = DUMP_TYPE_ERROR;
				read_type(&type);
				if (type != DUMP_TYPE_SHORT)
				{
					printf("Reader error: Type not DUMP_TYPE_SHORT but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_SHORT");
				}
				read_bytes(s, sizeof(*s));
			}

			void read_int_internal(std::int32_t* i)
			{
				dump_type type = DUMP_TYPE_ERROR;
				read_type(&type);
				if (type != DUMP_TYPE_INT)
				{
					printf("Reader error: Type not DUMP_TYPE_INT but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_INT");
				}
				read_bytes(i, sizeof(*i));
			}

			void read_float_internal(float* f)
			{
				dump_type type = DUMP_TYPE_ERROR;
				read_type(&type);
				if (type != DUMP_TYPE_FLOAT)
				{
					printf("Reader error: Type not DUMP_TYPE_FLOAT but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_FLOAT");
				}
				read_bytes(f, sizeof(*f));
			}

			void read_int64_internal(std::int64_t* i)
			{
				dump_type type = DUMP_TYPE_ERROR;
				read_type(&type);
				if (type != DUMP_TYPE_INT64)
				{
					printf("Reader error: Type not DUMP_TYPE_INT64 but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_INT64");
				}
				read_bytes(i, sizeof(*i));
			}

			void read_string_internal(std::string* str)
			{
				str->clear();
				if (pos >= buffer.size())
				{
					return;
				}

				const auto* start = buffer.data() + pos;
				const auto remaining = buffer.size() - pos;
				const auto* nul = static_cast<const std::uint8_t*>(std::memchr(start, 0, remaining));
				if (nul)
				{
					const auto len = static_cast<std::size_t>(nul - start);
					str->assign(reinterpret_cast<const char*>(start), len);
					pos += len + 1;
				}
				else
				{
					str->assign(reinterpret_cast<const char*>(start), remaining);
					pos = buffer.size();
				}
			}

			template <typename T>
			void read_internal(T* value, std::size_t size = sizeof(T), std::size_t count = 1)
			{
				read_bytes(value, size * count);
			}

			template <typename T>
			void read_array_internal(T* value, std::uint32_t array_size)
			{
				read_bytes(value, sizeof(T) * array_size);
			}

		public:
			reader(const std::string& name, zone_memory* mem, bool use_path = true)
			{
				memory = mem;
				initialize(name, use_path);
			}

			reader(zone_memory* mem)
			{
				memory = mem;
			}

			~reader()
			{
				close();
			}

			void initialize(const std::string& name, bool use_path = true)
			{
				file = filesystem::file(name);
				file.open("rb", use_path);
				load_into_memory();
				read_entries.clear();
			}

			bool is_open()
			{
				return open_flag;
			}

			auto open()
			{
				if (!is_open())
				{
					file.open("rb");
					load_into_memory();
				}
				return is_open();
			}

			auto open(const std::string& name, bool use_path = true)
			{
				if (!is_open())
				{
					initialize(name, use_path);
				}
				return is_open();
			}

			auto close()
			{
				file.close();
				buffer.clear();
				pos = 0;
				open_flag = false;
				read_entries.clear();
			}

			std::int8_t read_char()
			{
				std::int8_t c;
				read_char_internal(&c);
				return c;
			}

			void read_char(std::int8_t* value)
			{
				*value = read_char();
			}

			std::int16_t read_short()
			{
				std::int16_t s;
				read_short_internal(&s);
				return s;
			}

			void read_short(std::int16_t* value)
			{
				*value = read_short();
			}

			std::int32_t read_int()
			{
				std::int32_t i;
				read_int_internal(&i);
				return i;
			}

			void read_int(std::int32_t* value)
			{
				*value = read_int();
			}

			float dump_float()
			{
				float f;
				read_float_internal(&f);
				return f;
			}

			std::int64_t read_int64()
			{
				std::int64_t i;
				read_int64_internal(&i);
				return i;
			}

			void read_int64(std::int64_t* value)
			{
				*value = read_int64();
			}

			char* read_string()
			{
				dump_type type;
				read_type(&type);

				if (type == DUMP_TYPE_STRING)
				{
					std::uint8_t existing;
					read_existing(&existing);

					if (existing == DUMP_NONEXISTING)
					{
						return nullptr;
					}

					std::string str;
					read_string_internal(&str);

					char* ret_str = memory->allocate<char>(str.size() + 1);
					strcpy(ret_str, str.c_str());

					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(ret_str);
					entry.end = entry.start;
					add_entry_read(entry);

					return ret_str;
				}
				else if (type == DUMP_TYPE_OFFSET)
				{
					dump_info info{ 0 };
					read_internal(&info.index);
					read_internal(&info.array_index);

					std::uintptr_t ptr = get_entry_read<char>(info);
					return reinterpret_cast<char*>(ptr);
				}
				else
				{
					printf("Reader error: Type not DUMP_TYPE_STRING or DUMP_TYPE_OFFSET but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_STRING or DUMP_TYPE_OFFSET");
				}

				//return nullptr;
			}

			void read_string(const char** str)
			{
				*str = read_string();
			}

			template <typename T>
			T* read_asset()
			{
				dump_type type;
				read_type(&type);

				if (type == DUMP_TYPE_ASSET)
				{
					std::uint8_t existing;
					read_existing(&existing);

					if (existing == DUMP_NONEXISTING)
					{
						return nullptr;
					}

					std::string str;
					read_string_internal(&str);

					T* asset = memory->manual_allocate<T>(offsetof(T, name) + sizeof(asset->name));
					if constexpr (std::is_convertible_v<decltype(asset->name), const char*>)
					{
						char* name = memory->allocate<char>(str.size() + 1);
						strcpy(name, str.c_str());
						asset->name = const_cast<char*>(name);
					}
					else
					{
						parse_asset_name(asset->name, str);
					}

					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(asset);
					entry.end = entry.start;
					add_entry_read(entry);

					return asset;
				}
				else if (type == DUMP_TYPE_OFFSET)
				{
					dump_info info{ 0 };
					read_internal(&info.index);
					read_internal(&info.array_index);

					std::uintptr_t ptr = get_entry_read<T>(info);
					return reinterpret_cast<T*>(ptr);
				}
				else
				{
					printf("Reader error: Type not DUMP_TYPE_ASSET or DUMP_TYPE_OFFSET but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_ASSET or DUMP_TYPE_OFFSET");
				}

				//return nullptr;
			}

			template <typename T>
			void read_asset(T** asset)
			{
				*asset = read_asset<T>();
			}

			template <typename T>
			T* read_array(std::uint32_t* count = nullptr, bool* shared = nullptr)
			{
				if (count)
				{
					*count = 0;
				}

				if (shared)
				{
					*shared = false;
				}

				dump_type type;
				read_type(&type);

				if (type == DUMP_TYPE_ARRAY)
				{
					std::uint8_t existing;
					read_existing(&existing);

					if (existing == DUMP_NONEXISTING)
					{
						return nullptr;
					}

					std::uint32_t array_size;
					read_internal(&array_size);

					if (!array_size)
					{
						return nullptr;
					}

					T* array_ = memory->allocate<T>(array_size);
					read_array_internal(array_, array_size);
					if (count)
					{
						*count = array_size;
					}

					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(array_);
					entry.end = entry.start + (sizeof(T) * (array_size - 1));
					add_entry_read(entry);

					return array_;
				}
				else if (type == DUMP_TYPE_OFFSET)
				{
					dump_info info{ 0 };
					read_internal(&info.index);
					read_internal(&info.array_index);

					if (shared)
					{
						*shared = true;
					}

					std::uintptr_t ptr = get_entry_read<T>(info);
					return reinterpret_cast<T*>(ptr);
				}
				else
				{
					printf("Reader error: Type not DUMP_TYPE_ARRAY or DUMP_TYPE_OFFSET but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_ARRAY or DUMP_TYPE_OFFSET");
				}

				//return nullptr;
			}

			template <typename T>
			void read_array(T** value)
			{
				*value = read_array<T>();
			}

			template <typename T>
			T* read_single()
			{
				return read_array<T>();
			}

			template <typename T>
			void read_single(T** value)
			{
				*value = read_single<T>();
			}

			template <typename T>
			T* read_raw()
			{
				dump_type type;
				read_type(&type);

				if (type == DUMP_TYPE_RAW)
				{
					std::uint8_t existing;
					read_existing(&existing);

					if (existing == DUMP_NONEXISTING)
					{
						return nullptr;
					}

					std::uint32_t size;
					read_internal(&size);

					if (!size)
					{
						return nullptr;
					}

					T* data = memory->manual_allocate<T>(size);
					read_internal(data, size, 1);

					dump_entry entry{ 0 };
					entry.start = reinterpret_cast<std::uintptr_t>(data);
					entry.end = entry.start;
					add_entry_read(entry);

					return data;
				}
				else if (type == DUMP_TYPE_OFFSET)
				{
					dump_info info{ 0 };
					read_internal(&info.index);
					read_internal(&info.array_index);

					std::uintptr_t ptr = get_entry_read<T>(info);
					return reinterpret_cast<T*>(ptr);
				}
				else
				{
					printf("Reader error: Type not DUMP_TYPE_RAW or DUMP_TYPE_OFFSET but %i\n", type);
					throw std::runtime_error("Reader error: Type not DUMP_TYPE_RAW or DUMP_TYPE_OFFSET");
				}

				//return nullptr;
			}

			template <typename T>
			void read_raw(T** value)
			{
				*value = read_raw<T>();
			}
		};
	}
}