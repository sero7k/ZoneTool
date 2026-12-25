#include <std_include.hpp>
#include "navmesh.hpp"

#include <io/game_files.hpp>

namespace zonetool::t10::converter::sat::navmesh
{
	void dump(NavMeshData* asset)
	{
		target::NavMeshData converted{};
		copy_field(converted, *asset);
		converted.version = 28;
		dump_target<target::nav_mesh>(target::ASSET_TYPE_NAVMESH, &converted);
	}

	void dump_missing(const std::string& map)
	{
		const auto server_zone = "srv_" + map;
		if (game_files::find_zone(server_zone))
		{
			return;
		}

		target::NavMeshData result{};
		result.name = target::xhash(map);
		result.version = 28;
		target::nav_mesh::dump(&result);
		ZONETOOL_WARNING("\"%s\" has no navmesh, AI cannot navigate", map.data());

		filesystem::file file(server_zone + ".csv");
		file.open("wb");
		file.write(std::format("navmesh,{}\n", target::get_asset_name(target::ASSET_TYPE_NAVMESH, &result)));
		file.close();
	}
}
