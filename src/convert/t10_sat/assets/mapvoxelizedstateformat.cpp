#include <std_include.hpp>
#include "mapvoxelizedstateformat.hpp"

namespace zonetool::t10::converter::sat::mapvoxelizedstateformat
{
	namespace
	{
		target::MapVoxelizedFootstepTables* convert_footstep_tables(const MapVoxelizedFootstepTables* tables, utils::memory::allocator& allocator)
		{
			return convert_array<target::MapVoxelizedFootstepTables>(tables, 1, allocator, [](const MapVoxelizedFootstepTables& source, target::MapVoxelizedFootstepTables& result)
			{
				copy_field(result.unknown0, source.unknown0);
				copy_field(result.unknown8, source.unknown8);
				copy_field(result.unknown10, source.unknown10);
			});
		}
	}

	void dump(MapVoxelizedStateFormat* asset)
	{
		utils::memory::allocator allocator;
		target::MapVoxelizedStateFormat converted{};
		copy_field(converted.name, asset->name);
		copy_field(converted.unknown8, asset->unknown8);
		converted.unknown10Type = asset->unknown10Type;
		converted.unknown10 = asset->unknown10;
		converted.unknown20Type = asset->unknown20Type;
		converted.unknown20 = asset->unknown20;
		converted.unknown28 = asset->unknown28;
		if (asset->unknown20Type == 2)
		{
			ZONETOOL_WARNING("mapvoxelizedstateformat \"%016llX\": the footstep and blood trail decals are not set", asset->name.value);
			converted.footstepTables = convert_footstep_tables(asset->footstepTables, allocator);
		}

		dump_target<target::map_voxelized_state_format>(target::ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, &converted);
	}
}
