#pragma once
#include "../zone/loader.hpp"
#include "../xpak.hpp"

namespace zonetool::sat
{
	template <typename T>
	void write_asset(zone_base* zone, zone_buffer* buf, const XAssetType type, T*& field)
	{
		zone->preload_asset_pointer(type);
		write_asset_reference(zone, buf, type, reinterpret_cast<void**>(const_cast<std::remove_const_t<T>**>(&field)));
	}

	template <typename T>
	void write_string(zone_buffer* buf, T*& field)
	{
		if (field)
		{
			const auto* const str = field;
			buf->write_stream(str, std::strlen(str) + 1);
			buf->clear_pointer(&field);
		}
	}

	template <typename T>
	T* write_array(zone_buffer* buf, T*& field, const std::size_t count, const std::uint32_t alignment)
	{
		if (!field)
		{
			return nullptr;
		}

		buf->align(alignment);
		auto* const data = buf->write(field, count);
		buf->clear_pointer(&field);
		return data;
	}

	template <typename T>
	void write_asset_array(zone_base* zone, zone_buffer* buf, const XAssetType type, T**& field, const std::size_t count)
	{
		if (const auto assets = write_array(buf, field, count, 7))
		{
			for (std::size_t i = 0; i < count; i++)
			{
				write_asset(zone, buf, type, assets[i]);
			}
		}
	}

	template <typename T>
	void add_asset(zone_base* zone, const XAssetType type, const T* asset)
	{
		if (asset)
		{
			zone->add_asset_of_type(type, get_asset_name(type, asset));
		}
	}

	template <typename T>
	void add_asset_array(zone_base* zone, const XAssetType type, T* const* assets, const std::size_t count)
	{
		if (assets)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				add_asset(zone, type, assets[i]);
			}
		}
	}

	template <typename T>
	void dump_asset_array(assetmanager::dumper& dump, T** assets, const std::size_t count)
	{
		dump.dump_array(assets, static_cast<std::uint32_t>(count));
		if (assets)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				dump.dump_asset(assets[i]);
			}
		}
	}

	template <typename T>
	T* parse_single(assetmanager::reader& read, T*& field)
	{
		return field = read.read_single<T>();
	}

	template <typename T>
	void parse_asset(assetmanager::reader& read, T*& field)
	{
		field = read.read_asset<std::remove_const_t<T>>();
	}

	template <typename T>
	void parse_asset_array(assetmanager::reader& read, T**& field, const std::size_t count)
	{
		if ((field = read.read_array<T*>()))
		{
			for (std::size_t i = 0; i < count; i++)
			{
				field[i] = read.read_asset<T>();
			}
		}
	}

	class script_string_map
	{
	private:
		std::unordered_map<scr_string_t*, const char*> strings_;

	public:
		void parse(assetmanager::reader& read, scr_string_t& string)
		{
			this->strings_[&string] = read.read_string();
		}

		void parse(assetmanager::reader& read, scr_string_t*& strings, const std::size_t count)
		{
			if ((strings = read.read_array<scr_string_t>()))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					this->parse(read, strings[i]);
				}
			}
		}

		void prepare(zone_buffer*, scr_string_t& string)
		{
			if (const auto entry = this->strings_.find(&string); entry != this->strings_.end())
			{
				string = static_cast<scr_string_t>(add_script_string_key(entry->second));
			}
		}

		void prepare(zone_buffer* buf, scr_string_t* strings, const std::size_t count)
		{
			if (strings)
			{
				for (std::size_t i = 0; i < count; i++)
				{
					this->prepare(buf, strings[i]);
				}
			}
		}
	};

	inline void dump_script_string(assetmanager::dumper& dump, const scr_string_t string)
	{
		dump.dump_string(SL_ConvertToString(string));
	}

	inline void dump_script_strings(assetmanager::dumper& dump, scr_string_t* strings, const std::size_t count)
	{
		dump.dump_array(strings, static_cast<std::uint32_t>(count));
		if (strings)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				dump_script_string(dump, strings[i]);
			}
		}
	}

	struct read_walk
	{
		zone_reader& reader;

		template <typename T>
		keyed_data<T> array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return keyed_data<T>(this->reader, field, alignment, count);
		}

		template <typename T>
		keyed_data<T> shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, std::uint32_t = 0)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->array(field, count, alignment);
		}

		template <typename T, typename Size>
		keyed_data<T> sized(T*& field, const std::size_t header_size, Size size, const std::uint32_t alignment)
		{
			return keyed_data<T>(this->reader, field, alignment, header_size, size);
		}

		XAssetType asset_type(XAssetType& field)
		{
			const auto type = type_from_hash(static_cast<std::uint32_t>(field));
			if (type < 0)
			{
				throw std::runtime_error(std::format("unknown asset type hash 0x{:08X}", static_cast<std::uint32_t>(field)));
			}

			return field = static_cast<XAssetType>(type);
		}

		template <typename T>
		void string(T*& field)
		{
			read_keyed_string(this->reader, field);
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			read_asset_reference(this->reader, type, reinterpret_cast<void**>(const_cast<std::remove_const_t<T>**>(&field)));
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			if (const auto strings = this->array(field, count, 3))
			{
				this->inline_script_strings(strings, count);
			}
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				read_script_string_key(this->reader, strings[i]);
			}
		}

		void script_string(scr_string_t& field)
		{
			read_script_string_key(this->reader, field);
		}

		unsigned int temp_count(unsigned int)
		{
			this->push_stream(XFILE_BLOCK_TEMP);
			this->reader.align(3);
			const auto count = *this->reader.read<unsigned int>();
			this->pop_stream();
			return count;
		}

		template <typename T>
		void keep_temp(T*& field, const std::size_t count)
		{
			if (field)
			{
				field = this->reader.duplicate(field, count);
			}
		}

		void grow_preload_walk(const std::size_t size)
		{
			this->reader.track_preload_walk(this->reader.preload_walk_position() + size);
		}

		void push_stream(const XFileBlock stream)
		{
			this->reader.push_stream(stream_block(stream));
		}

		void pop_stream()
		{
			this->reader.pop_stream();
		}
	};

	template <typename T>
	class content_data
	{
	private:
		content_scope scope_;
		T* data_;

	public:
		content_data(T*& field, const std::size_t size, const std::uint32_t alignment, const bool shared, const std::uint32_t element_type = 0)
			: scope_(&field, field, size, content_type(typeid(T), alignment, element_type), shared)
			, data_(field)
		{
		}

		operator T*() const { return this->data_; }
		T* operator->() const { return this->data_; }
	};

	struct content_walk
	{
		template <typename T>
		content_data<T> array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return content_data<T>(field, count * sizeof(T), alignment, false);
		}

		template <typename T>
		content_data<T> shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, const std::uint32_t element_type = 0)
		{
			return content_data<T>(field, count * sizeof(T), alignment, true, element_type);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->shared_array(field, count, alignment);
		}

		template <typename T, typename Size>
		content_data<T> sized(T*& field, std::size_t, Size size, const std::uint32_t alignment)
		{
			return content_data<T>(field, field ? size(field) : 0, alignment, false);
		}

		XAssetType asset_type(const XAssetType& field)
		{
			return field;
		}

		template <typename T>
		void string(T*& field)
		{
			if (field)
			{
				set_field_content(&field, string_content(field));
			}
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			if (field)
			{
				set_field_content(&field, string_content(get_asset_name(type, field)));
			}
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			this->array(field, count, 3);
		}

		void inline_script_strings(scr_string_t*, std::size_t)
		{
		}

		void script_string(scr_string_t&)
		{
		}

		unsigned int temp_count(const unsigned int count)
		{
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(std::size_t)
		{
		}

		void push_stream(XFileBlock)
		{
		}

		void pop_stream()
		{
		}
	};

	struct write_walk
	{
		zone_base* zone;
		zone_buffer* buf;

		bool is_shared_stream() const
		{
			const auto stream = this->buf->current_stream();
			return (stream == XFILE_BLOCK_VIRTUAL || stream == XFILE_BLOCK_UNKNOWN_3) && !this->buf->has_heap();
		}

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size size, const std::uint32_t alignment)
		{
			if (!field)
			{
				return nullptr;
			}

			this->buf->align(alignment);
			auto* const data = this->buf->template at<T>();
			this->buf->write_stream(field, size(field));
			field = reinterpret_cast<T*>(written_pointer(0));
			return data;
		}

		template <typename T>
		std::uint64_t* buffer_field(T*& field)
		{
			const auto address = reinterpret_cast<std::uint8_t*>(&field);
			const auto end = this->buf->template at<std::uint8_t>();
			if (address < end - this->buf->size() || address >= end)
			{
				throw std::runtime_error("keyed field is not in the zone buffer");
			}

			return reinterpret_cast<std::uint64_t*>(address);
		}

		template <typename T>
		T* array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			if (!field)
			{
				return nullptr;
			}

			auto* const data = write_array(this->buf, field, count, alignment);
			field = reinterpret_cast<T*>(written_pointer(0));
			return data;
		}

		template <typename T>
		T* shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, const std::uint32_t element_type = 0)
		{
			if (!field || !this->is_shared_stream())
			{
				return this->array(field, count, alignment);
			}

			const auto content = array_content(field, count * sizeof(T), content_type(typeid(T), alignment, element_type));
			if (const auto key = find_written_key(content))
			{
				field = reinterpret_cast<T*>(key);
				return nullptr;
			}

			auto* const data = write_array(this->buf, field, count, alignment);
			field = reinterpret_cast<T*>(written_pointer(add_written_key(content, this->buffer_field(field))));
			return data;
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			if (!field)
			{
				return;
			}

			const auto size = count * sizeof(T);
			const auto content = array_content(field, size, content_type(typeid(T), alignment, 0));
			write_shared_heap(this->buf, content, field, size, alignment);
			field = reinterpret_cast<T*>(content & KEYED_POINTER_KEY | KEYED_POINTER_SHARED | KEYED_POINTER_INLINE);
		}

		XAssetType asset_type(XAssetType& field)
		{
			const auto type = field;
			field = static_cast<XAssetType>(type_hash(type));
			return type;
		}

		template <typename T>
		void string(T*& field)
		{
			if (!field)
			{
				return;
			}

			const auto shared = this->is_shared_stream();
			const auto content = string_content(field);
			if (const auto key = shared ? find_written_key(content) : 0)
			{
				field = reinterpret_cast<T*>(key);
				return;
			}

			write_string(this->buf, field);
			field = reinterpret_cast<T*>(written_pointer(shared ? add_written_key(content, this->buffer_field(field)) : 0));
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			write_asset(this->zone, this->buf, type, field);
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			if (const auto strings = this->array(field, count, 3))
			{
				this->inline_script_strings(strings, count);
			}
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				this->script_string(strings[i]);
			}
		}

		void script_string(scr_string_t& field)
		{
			const auto high = script_string_key_high(static_cast<std::uint32_t>(field));
			this->buf->write_raw(&high, sizeof(high));
		}

		unsigned int temp_count(unsigned int count)
		{
			this->push_stream(XFILE_BLOCK_TEMP);
			this->buf->align(3);
			this->buf->write(&count);
			this->pop_stream();
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(const std::size_t size)
		{
			this->buf->track_preload_walk(this->buf->preload_walk_position() + size);
		}

		void push_stream(const XFileBlock stream)
		{
			this->buf->push_stream(stream_block(stream));
		}

		void pop_stream()
		{
			this->buf->pop_stream();
		}
	};

	struct dump_walk
	{
		assetmanager::dumper& dump;
		std::shared_ptr<std::unordered_set<std::string>> asset_names = std::make_shared<std::unordered_set<std::string>>();

		template <typename T>
		T* array(T*& field, const std::size_t count, std::uint32_t)
		{
			this->dump.dump_array(field, static_cast<std::uint32_t>(count));
			return field;
		}

		template <typename T>
		T* shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, std::uint32_t = 0)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->array(field, count, alignment);
		}

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size size, std::uint32_t)
		{
			this->dump.dump_raw(field, field ? static_cast<std::uint32_t>(size(field)) : 0);
			return field;
		}

		XAssetType asset_type(const XAssetType& field)
		{
			return field;
		}

		template <typename T>
		void string(T*& field)
		{
			this->dump.dump_string(field);
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			this->dump.dump_string(field ? this->asset_names->emplace(get_asset_name(type, field)).first->data() : nullptr);
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			dump_script_strings(this->dump, field, count);
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				dump_script_string(this->dump, strings[i]);
			}
		}

		void script_string(scr_string_t& field)
		{
			dump_script_string(this->dump, field);
		}

		unsigned int temp_count(const unsigned int count)
		{
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(std::size_t)
		{
		}

		void push_stream(XFileBlock)
		{
		}

		void pop_stream()
		{
		}
	};

	struct parse_walk
	{
		assetmanager::reader& read;
		zone_memory* mem = nullptr;

		template <typename T>
		T* array(T*& field, std::size_t, std::uint32_t)
		{
			return field = this->read.read_array<std::remove_const_t<T>>();
		}

		template <typename T>
		T* shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, std::uint32_t = 0)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->array(field, count, alignment);
		}

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field = this->read.read_raw<T>();
		}

		XAssetType asset_type(const XAssetType& field)
		{
			return field;
		}

		template <typename T>
		void string(T*& field)
		{
			field = this->read.read_string();
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			const auto name = this->read.read_string();
			field = name ? static_cast<T*>(make_asset_stub(this->mem, type, name)) : nullptr;
		}

		unsigned int temp_count(const unsigned int count)
		{
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(std::size_t)
		{
		}

		void push_stream(XFileBlock)
		{
		}

		void pop_stream()
		{
		}
	};

	struct parse_script_walk : parse_walk
	{
		script_string_map& map;

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			this->map.parse(this->read, field, count);
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				this->map.parse(this->read, strings[i]);
			}
		}

		void script_string(scr_string_t& field)
		{
			this->map.parse(this->read, field);
		}
	};

	struct prepare_walk
	{
		zone_buffer* buf;
		script_string_map& map;

		template <typename T>
		T* array(T*& field, std::size_t, std::uint32_t)
		{
			return field;
		}

		template <typename T>
		T* shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, std::uint32_t = 0)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->array(field, count, alignment);
		}

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field;
		}

		XAssetType asset_type(const XAssetType& field)
		{
			return field;
		}

		template <typename T>
		void string(T*&)
		{
		}

		template <typename T>
		void asset(XAssetType, T*&)
		{
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			this->map.prepare(this->buf, field, count);
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			this->map.prepare(this->buf, strings, count);
		}

		void script_string(scr_string_t& field)
		{
			this->map.prepare(this->buf, field);
		}

		unsigned int temp_count(const unsigned int count)
		{
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(std::size_t)
		{
		}

		void push_stream(XFileBlock)
		{
		}

		void pop_stream()
		{
		}
	};

	struct depend_walk
	{
		zone_base* zone;

		template <typename T>
		T* array(T*& field, std::size_t, std::uint32_t)
		{
			return field;
		}

		template <typename T>
		T* shared_array(T*& field, const std::size_t count, const std::uint32_t alignment, std::uint32_t = 0)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		void heap_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->array(field, count, alignment);
		}

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field;
		}

		XAssetType asset_type(const XAssetType& field)
		{
			return field;
		}

		template <typename T>
		void string(T*&)
		{
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			add_asset(this->zone, type, field);
		}

		void script_string(scr_string_t&)
		{
		}

		void script_strings(scr_string_t*&, std::size_t)
		{
		}

		void inline_script_strings(scr_string_t*, std::size_t)
		{
		}

		unsigned int temp_count(const unsigned int count)
		{
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void grow_preload_walk(std::size_t)
		{
		}

		void push_stream(XFileBlock)
		{
		}

		void pop_stream()
		{
		}
	};

	template <typename Walk, typename T>
	std::uint8_t* walk_bytes(Walk& walk, T*& field, const std::size_t size, const std::uint32_t alignment)
	{
		auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
		return walk.array(bytes, size, alignment);
	}

	template <typename Walk, typename T>
	void walk_shared_bytes(Walk& walk, T*& field, const std::size_t size, const std::uint32_t alignment)
	{
		auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
		walk.shared_array(bytes, size, alignment);
	}

	template <typename Walk, typename T>
	void walk_assets(Walk& walk, const XAssetType type, T** assets, const std::size_t count)
	{
		for (std::size_t i = 0; i < count; i++)
		{
			walk.asset(type, assets[i]);
		}
	}

	template <typename Walk, typename T>
	void walk_asset_array(Walk& walk, const XAssetType type, T**& field, const std::size_t count)
	{
		if (const auto assets = walk.array(field, count, 7))
		{
			walk_assets<Walk, T>(walk, type, assets, count);
		}
	}

	template <typename Walk, typename T>
	void walk_shared_asset_array(Walk& walk, const XAssetType type, T**& field, const std::size_t count)
	{
		if (const auto assets = walk.shared_array(field, count, 7))
		{
			walk_assets<Walk, T>(walk, type, assets, count);
		}
	}

	template <typename Walk>
	void walk_shared_script_strings(Walk& walk, scr_string_t*& field, const std::size_t count)
	{
		if constexpr (std::is_same_v<Walk, write_walk> || std::is_same_v<Walk, content_walk>)
		{
			if (const auto strings = walk.shared_array(field, count, 3))
			{
				walk.inline_script_strings(strings, count);
			}
		}
		else
		{
			walk.script_strings(field, count);
		}
	}

	template <typename Walk>
	void add_stream_entry(const Walk&, const unsigned int size, const unsigned int flags)
	{
		if constexpr (std::is_same_v<Walk, depend_walk>)
		{
			if (!(flags & DATA_BLOB_RESIDENT))
			{
				xpak::add_build_entry(size | static_cast<std::uint64_t>(flags) << 32);
			}
		}
	}

	template <typename Walk>
	void walk_data_blob(Walk walk, DataBlob& blob, const std::size_t preload_tail = 0)
	{
		add_stream_entry(walk, blob.size, blob.flags);
		if (!(blob.layout & DATA_BLOB_LAYOUT_NO_PAGES))
		{
			walk.array(blob.pages, blob.layout >> 9, 3);
		}

		const auto resident = (blob.flags & DATA_BLOB_RESIDENT) != 0;
		const auto size = resident ? blob.size : 0;
		if (!resident || !(blob.layout & DATA_BLOB_LAYOUT_UNKNOWN1))
		{
			walk.array(blob.data, size, 127);
			return;
		}

		walk.push_stream(XFILE_BLOCK_TEMP);
		walk.array(blob.data, size, 31);
		walk.keep_temp(blob.data, size);
		walk.grow_preload_walk(size ? preload_tail : 0);
		walk.pop_stream();
	}

	template <typename Walk>
	void walk_terrain_blob(Walk walk, DataBlob& blob)
	{
		walk_data_blob(walk, blob, 16); // stock headers count it, sub_39D4DF0 does not
	}

	template <typename Walk>
	void walk_keyed_curve(Walk& walk, KeyedCurve& curve)
	{
		if (const auto keys = walk.shared_array(curve.keys, curve.keyCount, 7))
		{
			for (auto i = 0u; i < curve.keyCount; i++)
			{
				walk.shared_array(keys[i].unknown0, keys[i].unknown0Count, 3);
				walk.shared_array(keys[i].unknown10, keys[i].unknown10Size, 0);
			}
		}
	}

	inline std::uint64_t load_def_stream_key(const GfxShaderLoadDef& load_def)
	{
		return load_def.programSize | (static_cast<std::uint64_t>(load_def.flags) << 32);
	}

	template <typename Walk>
	void walk_resident_load_def(Walk& walk, GfxShaderLoadDef& load_def, const std::uint32_t alignment = 127)
	{
		const auto resident = (load_def.flags & SHADER_LOAD_DEF_RESIDENT) != 0;
		walk.shared_array(load_def.program, resident ? load_def.programSize : 0, alignment);

		if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
		{
			if (!resident)
			{
				xpak::add_build_entry(load_def_stream_key(load_def));
			}
		}
	}

	template <typename Walk>
	void walk_load_def_set(Walk& walk, LoadDefSet& load_defs)
	{
		if (const auto defs = walk.array(load_defs.loadDefs, load_defs.loadDefCount, 7))
		{
			for (auto i = 0u; i < load_defs.loadDefCount; i++)
			{
				walk_resident_load_def(walk, defs[i]);
			}
		}

		walk.array(load_defs.unknown8, load_defs.loadDefCount * 0x1C, 3);
		walk.array(load_defs.unknown18, load_defs.unknown18Count, 3);
	}

	template <typename Walk>
	void walk_spatial_tree(Walk walk, SpatialPartition_Tree*& field)
	{
		if (const auto tree = walk.array(field, 1, 7))
		{
			walk.shared_array(tree->tree, tree->treeSize, 63);
			walk.shared_array(tree->alwaysList, tree->alwaysListLength, 3);
		}
	}

	inline std::string asset_file_name(std::string name)
	{
		for (auto pos = name.find(':'); pos != std::string::npos; pos = name.find(':', pos))
		{
			name.replace(pos, 1, "%3A");
		}

		return name;
	}

	template <typename T>
	decltype(auto) asset_name_field(T& asset)
	{
		if constexpr (requires { { asset.name } -> std::same_as<XHash&>; })
		{
			return (asset.name);
		}
		else if constexpr (requires { asset.bank.name; })
		{
			return (asset.bank.name);
		}
		else if constexpr (requires { asset.szInternalName; })
		{
			return (asset.szInternalName);
		}
		else if constexpr (requires { asset.szName; })
		{
			return (asset.szName);
		}
		else if constexpr (requires { asset.m_szName; })
		{
			return (asset.m_szName);
		}
		else if constexpr (requires { asset.className; })
		{
			return (asset.className);
		}
		else
		{
			return (asset.name);
		}
	}

	template <typename Asset, typename T, XAssetType Type>
	class walked_asset : public asset_interface
	{
	private:
		static constexpr bool hashed_name = std::is_same_v<std::remove_cvref_t<decltype(asset_name_field(std::declval<T&>()))>, XHash>;

		std::string name_;
		T* asset_ = nullptr;
		script_string_map script_strings_;

		static std::string file_path(const std::string& name)
		{
			return std::string(Asset::folder) + "\\" + asset_file_name(name) + Asset::extension;
		}

	public:
		T* parse(const std::string& name, zone_memory* mem)
		{
			if constexpr (requires { Asset::parse_compiled(name, mem); })
			{
				if (auto* asset = Asset::parse_compiled(name, mem))
				{
					return asset;
				}
			}

			assetmanager::reader read(mem);
			if (!read.open(file_path(name)))
			{
				return nullptr;
			}

			auto* asset = read.read_single<T>();
			if constexpr (hashed_name)
			{
				asset_name_field(*asset) = parsed_asset_hash(asset_name_field(*asset), name);
			}
			else
			{
				asset_name_field(*asset) = read.read_string();
			}

			Asset::walk(parse_script_walk{{read, mem}, this->script_strings_}, *asset);
			read.close();
			return asset;
		}

		void init(const std::string& name, zone_memory* mem) override
		{
			this->name_ = name;

			if (this->referenced())
			{
				this->asset_ = mem->allocate<T>();
				if constexpr (hashed_name)
				{
					asset_name_field(*this->asset_) = xhash_reference(name.substr(1));
				}
				else
				{
					asset_name_field(*this->asset_) = mem->duplicate_string(name.substr(1));
				}
				return;
			}

			this->asset_ = this->parse(name, mem);
		}

		void prepare(zone_buffer* buf, zone_memory*) override
		{
			if (!this->referenced())
			{
				Asset::walk(prepare_walk{buf, this->script_strings_}, *this->asset_);
			}
		}

		void load_depending(zone_base* zone) override
		{
			if (!this->referenced())
			{
				Asset::walk(depend_walk{zone}, *this->asset_);
			}
		}

		void* pointer() override { return this->asset_; }
		bool referenced() override { return this->name_.starts_with(","); }
		std::string name() override { return this->name_; }
		std::int32_t type() override { return Type; }

		static void read(zone_reader& reader, T* asset)
		{
			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			if constexpr (!hashed_name)
			{
				read_keyed_string(reader, asset_name_field(*asset));
			}

			Asset::walk(read_walk{reader}, *asset);
			reader.pop_stream();
		}

		void write(zone_base* zone, zone_buffer* buf) override
		{
			auto* dest = buf->write(this->asset_);

			buf->push_stream(XFILE_BLOCK_VIRTUAL);
			if constexpr (!hashed_name)
			{
				write_walk{zone, buf}.string(asset_name_field(*dest));
			}

			Asset::walk(content_walk{}, *dest);
			Asset::walk(write_walk{zone, buf}, *dest);
			buf->pop_stream();
		}

		static void dump(T* asset)
		{
			assetmanager::dumper dump;
			if constexpr (hashed_name)
			{
				if (!dump.open(file_path(asset_name_string(asset_name_field(*asset)))))
				{
					return;
				}
			}
			else
			{
				if (!dump.open(file_path(asset_name_field(*asset))))
				{
					return;
				}
			}

			dump.dump_single(asset);
			if constexpr (!hashed_name)
			{
				dump.dump_string(asset_name_field(*asset));
			}

			Asset::walk(dump_walk{dump}, *asset);
			dump.close();
		}
	};

	template <typename Asset, typename T, XAssetType Type>
	class walked_global_asset : public asset_interface
	{
	private:
		std::string name_;
		T* asset_ = nullptr;
		script_string_map script_strings_;

		static std::string file_path()
		{
			return std::string(Asset::folder) + "\\" + Asset::file_name + Asset::extension;
		}

	public:
		T* parse(const std::string&, zone_memory* mem)
		{
			assetmanager::reader read(mem);
			if (!read.open(file_path()))
			{
				return nullptr;
			}

			auto* asset = read.read_single<T>();
			Asset::walk(parse_script_walk{{read, mem}, this->script_strings_}, *asset);
			read.close();
			return asset;
		}

		void init(const std::string& name, zone_memory* mem) override
		{
			this->name_ = name;
			this->asset_ = this->referenced() ? mem->allocate<T>() : this->parse(name, mem);
		}

		void prepare(zone_buffer* buf, zone_memory*) override
		{
			if (!this->referenced())
			{
				Asset::walk(prepare_walk{buf, this->script_strings_}, *this->asset_);
			}
		}

		void load_depending(zone_base* zone) override
		{
			if (!this->referenced())
			{
				Asset::walk(depend_walk{zone}, *this->asset_);
			}
		}

		void* pointer() override { return this->asset_; }
		bool referenced() override { return this->name_.starts_with(","); }
		std::string name() override { return this->name_; }
		std::int32_t type() override { return Type; }

		static void read(zone_reader& reader, T* asset)
		{
			reader.push_stream(XFILE_BLOCK_VIRTUAL);
			Asset::walk(read_walk{reader}, *asset);
			reader.pop_stream();
		}

		void write(zone_base* zone, zone_buffer* buf) override
		{
			auto* dest = buf->write(this->asset_);
			buf->push_stream(XFILE_BLOCK_VIRTUAL);
			Asset::walk(content_walk{}, *dest);
			Asset::walk(write_walk{zone, buf}, *dest);
			buf->pop_stream();
		}

		static void dump(T* asset)
		{
			assetmanager::dumper dump;
			if (!dump.open(file_path()))
			{
				return;
			}

			dump.dump_single(asset);
			Asset::walk(dump_walk{dump}, *asset);
			dump.close();
		}
	};

	template <typename Walk, typename T>
	void walk_element_key(Walk& walk, T& element, const T* source)
	{
		if constexpr (std::is_same_v<Walk, read_walk>)
		{
			walk.push_stream(XFILE_BLOCK_TEMP);
			walk.reader.align(7);
			const auto key = *walk.reader.template read<std::uint64_t>();
			walk.grow_preload_walk(16); // stock headers count it
			walk.pop_stream();

			if (!(key & KEYED_POINTER_NO_KEY) && !find_loaded_key(key & KEYED_POINTER_KEY))
			{
				add_keyed_pointer(key & KEYED_POINTER_KEY, &element);
			}
		}
		else if constexpr (std::is_same_v<Walk, write_walk>)
		{
			walk.push_stream(XFILE_BLOCK_TEMP);
			walk.buf->align(7);
			std::uint64_t key{};
			auto* const field = walk.buf->write(&key);
			*field = written_pointer(add_written_element(source, field));
			walk.grow_preload_walk(16); // stock headers count it
			walk.pop_stream();
		}
	}

	template <typename Walk, typename T>
	void walk_element_reference(Walk& walk, T*& field, T* elements, const std::size_t count)
	{
		if constexpr (std::is_same_v<Walk, read_walk>)
		{
			if (field)
			{
				field = static_cast<T*>(const_cast<void*>(find_loaded_key(reinterpret_cast<std::uint64_t>(field) & KEYED_POINTER_KEY)));
			}
		}
		else if constexpr (std::is_same_v<Walk, write_walk>)
		{
			if (field)
			{
				field = reinterpret_cast<T*>(find_written_element(field));
			}
		}
		else if constexpr (std::is_same_v<Walk, dump_walk>)
		{
			const auto is_local = field >= elements && field < elements + count;
			if (field && !is_local)
			{
				ZONETOOL_WARNING("dropped a reference to an element of another asset");
			}

			walk.dump.dump_int(is_local ? static_cast<std::int32_t>(field - elements) : -1);
		}
		else if constexpr (std::is_base_of_v<parse_walk, Walk>)
		{
			const auto index = walk.read.read_int();
			field = index >= 0 ? &elements[index] : nullptr;
		}
	}

	template <typename Walk, typename T>
	T* walk_source(const Walk&, T* before, T* after)
	{
		if constexpr (std::is_same_v<Walk, write_walk>)
		{
			return before;
		}
		else
		{
			return after;
		}
	}
}
