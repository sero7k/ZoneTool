#pragma once

namespace zonetool::t7
{
	struct loaded_asset
	{
		XAssetType type;
		void* header;
	};

	struct loaded_zone
	{
		std::string name;
		xfile::fastfile file;
		std::unique_ptr<zone_reader> reader;
		XAssetList list;
		std::vector<std::uint32_t> script_strings;
		std::vector<loaded_asset> assets;
	};

	struct asset_loader
	{
		std::size_t size;
		std::size_t alignment;
		void (*read)(zone_reader& reader, void* asset);
		void (*write)(zone_script_writer& writer, void* asset);
		std::string (*name)(const void* asset);
		void (*copy_name)(void* destination, const void* source);
		void (*set_name)(void* asset, const char* name);
	};

	struct asset_file_chunk
	{
		std::uint8_t block;
		std::uint64_t offset;
		std::uint8_t source_block;
		std::uint64_t source_offset;
		std::uint64_t size;
	};

	struct asset_file_pointer
	{
		std::uint8_t block;
		std::uint64_t offset;
		std::uint8_t target_block;
		std::uint64_t target_offset;
	};

	struct asset_file
	{
		std::unique_ptr<loaded_zone> zone;
		std::string source_zone;
		std::vector<asset_file_chunk> chunks;
		std::vector<asset_file_pointer> pointers;
	};

	struct address_range
	{
		std::uint64_t end;
		std::uint64_t target;
	};

	const asset_loader& get_asset_loader(XAssetType type);
	void set_resolve_references(bool enabled);
	const zone_layout& get_zone_layout();
	const xfile::format& get_xfile_format();
	std::string get_asset_name(XAssetType type, const void* header);
	bool is_name_stub(XAssetType type, const void* header);
	void set_asset_name(XAssetType type, void* header, const char* name);

	std::unique_ptr<loaded_zone> open_zone(const std::filesystem::path& path);
	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, bool stop_at_error = false);
	std::unique_ptr<loaded_zone> load_zone(std::string name, xfile::fastfile file, bool stop_at_error = false);

	void write_inline_asset(zone_script_writer& writer, std::int32_t type, const void* header);
	void write_asset_list(zone_script_writer& writer, const XAssetList& list);

	std::string get_asset_file_path(XAssetType type, const std::string& name);
	std::string write_asset_file(const loaded_zone& zone, const XAsset& asset, const std::unordered_set<const void*>& list_headers);
	std::string write_converted_asset_file(const XAsset& asset);
	asset_file load_asset_file(const std::string& name, const std::string& data);
}
