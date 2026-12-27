#pragma once

namespace zonetool::t8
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
		std::vector<loaded_asset> assets;
	};

	struct asset_loader
	{
		void (*read)(zone_reader& reader, void* asset);
		std::string (*name)(const void* asset);
		void (*dump)(void* asset);
		bool (*is_reference)(const void* asset);
	};

	const asset_loader& get_asset_loader(XAssetType type);
	const zone_layout& get_zone_layout();
	std::string get_asset_name(XAssetType type, const void* header);

	std::unique_ptr<loaded_zone> open_zone(const std::filesystem::path& path);
	void read_assets(loaded_zone& zone);
}
