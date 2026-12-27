#pragma once

namespace zonetool::sat
{
	struct loaded_asset
	{
		XAssetType type;
		void* header;
		bool referenced;
	};

	struct late_asset
	{
		XAssetType type;
		std::string name;
		XAssetType user_type;
	};

	struct loaded_zone
	{
		std::string name;
		xfile::fastfile file;
		std::unique_ptr<zone_reader> reader;
		std::vector<loaded_asset> assets;
		std::vector<late_asset> late_assets;
		std::vector<std::string> encrypted_script_strings;
		std::uint64_t preload_walk_size{};
		std::uint64_t preload_block_size{};
	};

	struct asset_loader
	{
		std::size_t size;
		void (*read)(zone_reader& reader, void* asset);
		const char** (*name)(void* asset);
		XHash* (*hash)(void* asset);
	};

	struct content_array
	{
		const char* source;
		std::string bytes;
	};

	void set_unique_content(const void* field);

	class content_scope
	{
	private:
		const void* field_;
		const void* data_;
		std::size_t type_;
		bool shared_;

	public:
		content_scope(const void* field, const void* data, std::size_t size, std::size_t type, bool shared);
		~content_scope();

		content_scope(const content_scope&) = delete;
		content_scope& operator=(const content_scope&) = delete;
	};

	const asset_loader& get_asset_loader(XAssetType type);
	std::string get_asset_name(XAssetType type, const void* header);
	void* make_asset_stub(zone_memory* mem, XAssetType type, const char* name);
	bool is_preload_record_type(std::int32_t type);
	bool has_side_heap(std::int32_t type);
	std::uint64_t asset_table_hash(std::string_view table);
	extern const std::vector<std::uint8_t> heap_blocks;
	std::size_t asset_alignment(XAssetType type);

	std::uint32_t text_hash(std::string_view text);
	std::uint32_t type_hash(XAssetType type);
	std::int32_t type_from_hash(std::uint32_t hash);
	XFileBlock stream_block(XFileBlock block);

	void* find_keyed_pointer(std::uint64_t key);
	void read_script_string_key(zone_reader& reader, scr_string_t& field);
	std::uint64_t script_string_key(std::string_view name);
	void add_encrypted_script_strings(const std::vector<std::string>& strings);
	const std::vector<std::string>& get_built_script_strings();
	std::uint32_t add_script_string_key(const char* name);
	std::uint32_t script_string_key_high(std::uint32_t low);
	void begin_written_asset();
	std::uint64_t find_written_key(std::uint64_t content);
	std::uint64_t add_written_key(std::uint64_t content, std::uint64_t* field);
	std::uint64_t find_written_element(const void* element);
	std::uint64_t add_written_element(const void* element, std::uint64_t* field);
	std::uint64_t string_content(std::string_view value);
	std::uint64_t array_content(const void* data, std::size_t size, std::size_t type);
	std::size_t content_type(const std::type_info& type, std::uint32_t alignment, std::uint32_t element_type);
	void write_shared_heap(zone_buffer* buf, std::uint64_t content, const void* data, std::size_t size, std::uint32_t alignment);
	shared_heap_totals get_shared_heap_totals();
	void set_field_content(const void* field, std::uint64_t content);
	std::uint64_t written_pointer(std::uint64_t key);
	std::uint32_t finish_written_keys();
	void clear_written_keys();
	void read_asset_reference(zone_reader& reader, XAssetType type, void** field);
	void write_asset_reference(zone_base* zone, zone_buffer* buf, XAssetType type, void** field);
	void add_keyed_pointer(std::uint64_t key, const void* data);

	void* find_shared_pointer(std::uint64_t key);
	void add_shared_pointer(std::uint64_t key, const void* data);
	const void* find_loaded_key(std::uint64_t key);

	class keyed_scope
	{
	private:
		zone_reader& reader_;
		std::uint64_t value_;
		std::uint64_t shared_{};
		std::size_t remaining_{};
		bool follows_{};
		bool heap_{};

	public:
		keyed_scope(zone_reader& reader, void** field);
		~keyed_scope();

		keyed_scope(const keyed_scope&) = delete;
		keyed_scope& operator=(const keyed_scope&) = delete;

		bool follows() const { return this->follows_; }
		void set(const void* data) const;
	};

	template <typename T>
	class keyed_data
	{
	private:
		keyed_scope scope_;
		T* data_{};

	public:
		keyed_data(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count)
			: scope_(reader, reinterpret_cast<void**>(const_cast<std::remove_const_t<T>**>(&field)))
		{
			if (this->scope_.follows())
			{
				this->data_ = reader.read_array(field, alignment, count);
				this->scope_.set(field);
			}
		}

		template <typename Size>
		keyed_data(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t header_size, Size size)
			: scope_(reader, reinterpret_cast<void**>(const_cast<std::remove_const_t<T>**>(&field)))
		{
			if (this->scope_.follows() && reader.read_stream(field, alignment, header_size))
			{
				reader.read_bytes(size(field) - header_size);
				this->data_ = field;
				this->scope_.set(field);
			}
		}

		operator T*() const { return this->data_; }
		T* operator->() const { return this->data_; }
	};

	template <typename T>
	keyed_data<T> read_keyed_array(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count = 1)
	{
		return keyed_data<T>(reader, field, alignment, count);
	}

	template <typename T>
	void read_keyed_string(zone_reader& reader, T*& field)
	{
		const keyed_scope scope(reader, reinterpret_cast<void**>(const_cast<std::remove_const_t<T>**>(&field)));
		if (scope.follows())
		{
			reader.read_string(field);
			scope.set(field);
		}
	}

	using load_stop = std::function<bool(const loaded_asset&)>;

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop = {},
		std::vector<std::string>* failures = nullptr);
}
