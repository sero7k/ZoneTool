#pragma once
#include "../zone/loader.hpp"

namespace zonetool::jup
{
	template <typename T>
	void write_asset(zone_base* zone, const XAssetType type, T*& field)
	{
		zone->preload_asset_pointer(type);
		if (field)
		{
			field = static_cast<T*>(zone->get_asset_pointer(type, get_asset_name(type, field)));
		}
	}

	template <typename T>
	void write_string(zone_buffer* buf, T*& field)
	{
		if (field)
		{
			field = buf->write_str(field);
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
	T* write_shared_array(zone_buffer* buf, T*& field, const std::size_t count, const std::uint32_t alignment)
	{
		if (!field)
		{
			return nullptr;
		}

		if (const auto written = buf->find_sub_buffer(field))
		{
			field = written;
			return nullptr;
		}

		buf->align(alignment);
		buf->insert_sub_buffer(field, count);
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
				write_asset(zone, type, assets[i]);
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

		void prepare(zone_buffer* buf, scr_string_t& string)
		{
			string = static_cast<scr_string_t>(buf->write_scriptstring(this->strings_[&string]));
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

	inline bool trace_walk{};

	struct read_walk
	{
		zone_reader& reader;

		void trace(const char* kind, const std::size_t count) const
		{
			if (trace_walk) std::printf("W %s 0x%zX 0x%zX\n", kind, count, this->reader.remaining());
		}

		template <typename T>
		T* array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->trace("a", count * sizeof(T));
			return this->reader.read_array(field, alignment, count);
		}

		template <typename T, typename Size>
		T* sized(T*& field, const std::size_t header_size, Size size, const std::uint32_t alignment)
		{
			this->trace("s", header_size);
			if (this->reader.read_stream(field, alignment, header_size))
			{
				this->reader.read_bytes(size(field) - header_size);
			}

			return field;
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->trace("l", count * sizeof(T));
			return this->reader.read_aliased_array(field, alignment, count);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			this->trace("i", count * sizeof(T));
			return this->reader.read_array(field, alignment, count);
		}

		template <typename T>
		void string(T*& field)
		{
			this->reader.read_string(field);
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			this->reader.read_asset(type, field);
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			this->reader.read_script_string_array(field, count);
		}

		void inline_script_strings(scr_string_t* strings, const std::size_t count)
		{
			this->reader.read_script_strings(strings, count);
		}

		void script_string(scr_string_t& field)
		{
			this->reader.read_script_string(field);
		}

		unsigned int temp_count(unsigned int)
		{
			this->reader.push_stream(XFILE_BLOCK_TEMP);
			this->reader.align(3);
			const auto count = *this->reader.read<unsigned int>();
			this->reader.pop_stream();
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

		void push_stream(const XFileBlock stream)
		{
			this->reader.push_stream(stream);
		}

		void pop_stream()
		{
			this->reader.pop_stream();
		}
	};

	struct write_walk
	{
		zone_base* zone;
		zone_buffer* buf;

		template <typename T>
		T* array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return write_shared_array(this->buf, field, count, alignment);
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
			this->buf->clear_pointer(&field);
			return data;
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return write_array(this->buf, field, count, alignment);
		}

		template <typename T>
		void string(T*& field)
		{
			write_string(this->buf, field);
		}

		template <typename T>
		void asset(const XAssetType type, T*& field)
		{
			write_asset(this->zone, type, field);
		}

		void script_strings(scr_string_t*& field, const std::size_t count)
		{
			write_shared_array(this->buf, field, count, 3);
		}

		void inline_script_strings(scr_string_t*, std::size_t)
		{
		}

		void script_string(scr_string_t&)
		{
		}

		unsigned int temp_count(unsigned int count)
		{
			this->buf->push_stream(XFILE_BLOCK_TEMP);
			this->buf->align(3);
			this->buf->write(&count);
			this->buf->pop_stream();
			return count;
		}

		template <typename T>
		void keep_temp(T*&, std::size_t)
		{
		}

		void push_stream(const XFileBlock stream)
		{
			this->buf->push_stream(stream);
		}

		void pop_stream()
		{
			this->buf->pop_stream();
		}
	};

	struct inline_write_walk : write_walk
	{
		template <typename T>
		T* array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return write_array(this->buf, field, count, alignment);
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return write_array(this->buf, field, count, alignment);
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

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size size, std::uint32_t)
		{
			this->dump.dump_raw(field, field ? static_cast<std::uint32_t>(size(field)) : 0);
			return field;
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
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

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field = this->read.read_raw<T>();
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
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

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field;
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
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

		template <typename T, typename Size>
		T* sized(T*& field, std::size_t, Size, std::uint32_t)
		{
			return field;
		}

		template <typename T>
		T* aliased_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
		}

		template <typename T>
		T* inline_array(T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			return this->array(field, count, alignment);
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
	void walk_asset_array(Walk& walk, const XAssetType type, T**& field, const std::size_t count)
	{
		if (const auto assets = walk.array(field, count, 7))
		{
			for (std::size_t i = 0; i < count; i++)
			{
				walk.asset(type, assets[i]);
			}
		}
	}

	// IW9 has no streamkey asset type. Fields that held one in IW8 are not proven yet.
	template <typename T>
	void walk_stream_key(T* field)
	{
		if (field)
		{
			throw std::runtime_error("stream key fields are not proven for iw9");
		}
	}

	template <typename Walk>
	void walk_spatial_tree(Walk walk, SpatialPartition_Tree*& field)
	{
		if (const auto tree = walk.array(field, 1, 7))
		{
			walk.array(tree->tree, tree->treeSize, 0);
			walk.array(tree->alwaysList, tree->alwaysListLength, 3);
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
				reader.read_string(asset_name_field(*asset));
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
				asset_name_field(*dest) = buf->write_str(this->name());
			}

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
}
