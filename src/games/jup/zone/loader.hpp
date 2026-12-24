#pragma once

namespace zonetool::jup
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

	using load_stop = std::function<bool(const loaded_asset&)>;

	std::string decrypt_script_string(const char* string);

	using load_until_last = std::function<bool(XAssetType)>;

	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop = {});
	std::unique_ptr<loaded_zone> load_zone(const std::filesystem::path& path, const load_stop& stop, const load_until_last& wanted);
}
