#pragma once

namespace zonetool::t8
{
	struct loaded_zone
	{
		std::string name;
		xfile::fastfile file;
		std::unique_ptr<zone_reader> reader;
		XAssetList list;
	};

	const zone_layout& get_zone_layout();
	std::unique_ptr<loaded_zone> open_zone(const std::filesystem::path& path);
}
