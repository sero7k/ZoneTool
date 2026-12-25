#pragma once

namespace zonetool::t10
{
	struct loaded_asset
	{
		XAssetType type;
		void* header;
		bool referenced;
	};

	struct loaded_zone
	{
		std::string name;
		xfile::fastfile file;
		std::unique_ptr<zone_reader> reader;
		std::vector<loaded_asset> assets;
	};

	struct asset_loader
	{
		std::size_t size;
		void (*read)(zone_reader& reader, void* asset);
		const char** (*name)(void* asset);
		XHash* (*hash)(void* asset);
	};

	const asset_loader& get_asset_loader(XAssetType type);
	std::string get_asset_name(XAssetType type, const void* header);
	void* make_asset_stub(zone_memory* mem, XAssetType type, const char* name);
	std::size_t asset_alignment(XAssetType type);

	std::uint32_t type_hash(XAssetType type);
	std::int32_t type_from_hash(std::uint32_t hash);
	XFileBlock stream_block(XFileBlock block);

	void* find_keyed_pointer(std::uint64_t key);
	std::string decrypt_script_string(const char* string);
	void read_script_string_key(zone_reader& reader, scr_string_t& field);
	std::uint64_t script_string_key(std::string_view name);
	void add_encrypted_script_strings(const std::vector<std::string>& strings);
	const std::vector<std::string>& get_built_script_strings();
	std::uint32_t add_script_string_key(const char* name);
	std::uint32_t script_string_key_high(std::uint32_t low);
	std::uint64_t find_written_key(const void* data, std::size_t size);
	std::uint64_t add_written_key(const void* data, std::size_t size, std::uint8_t block, std::uint64_t* field);
	std::uint64_t find_written_string_key(const std::string& value);
	std::uint64_t add_written_string_key(const std::string& value, std::uint8_t block, std::uint64_t* field);
	std::uint32_t finish_written_keys();
	void clear_written_keys();
	void read_asset_reference(zone_reader& reader, XAssetType type, void** field);
	void write_asset_reference(zone_base* zone, zone_buffer* buf, XAssetType type, void** field);
	void add_keyed_pointer(std::uint64_t key, const void* data);
	void count_keyed(std::uint8_t block, int kind, std::size_t size); // TEMPDEBUG
	void print_keyed_stats(); // TEMPDEBUG

	template <typename T>
	T* read_keyed_array(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count = 1)
	{
		const auto value = reinterpret_cast<std::uint64_t>(field);
		if (!value)
		{
			return nullptr;
		}

		const auto key = value & 0x1FFFFFFFFFFFFFFFull;
		if (!(value >> 61 & 1))
		{
			count_keyed(reader.current_block_index(), static_cast<int>(value >> 61), count * sizeof(T)); // TEMPDEBUG
			field = static_cast<T*>(find_keyed_pointer(key)); // sub_2A33C30
			return nullptr;
		}

		count_keyed(reader.current_block_index(), static_cast<int>(value >> 61), count * sizeof(T)); // TEMPDEBUG
		field = reinterpret_cast<T*>(~0ull);
		const auto data = reader.read_array(field, alignment, count);
		if (!(value >> 62 & 1))
		{
			add_keyed_pointer(key, field); // sub_2A33A50
		}

		return data;
	}

	template <typename T>
	void read_keyed_string(zone_reader& reader, T*& field)
	{
		const auto value = reinterpret_cast<std::uint64_t>(field);
		if (!value)
		{
			return;
		}

		const auto key = value & 0x1FFFFFFFFFFFFFFFull;
		if (!(value >> 61 & 1))
		{
			count_keyed(reader.current_block_index(), static_cast<int>(value >> 61), 0); // TEMPDEBUG
			field = static_cast<T*>(find_keyed_pointer(key));
			return;
		}

		count_keyed(reader.current_block_index(), static_cast<int>(value >> 61), 0); // TEMPDEBUG
		field = reinterpret_cast<T*>(~0ull);
		reader.read_string(field);
		if (!(value >> 62 & 1))
		{
			add_keyed_pointer(key, field);
		}
	}

	using load_stop = std::function<bool(const loaded_asset&)>;

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop = {}, std::string* failure = nullptr);
	const std::set<std::pair<XAssetType, std::string>>& get_missing_references(const std::string& zone_name);
}
