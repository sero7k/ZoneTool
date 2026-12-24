#include <std_include.hpp>

#include "../include.hpp"
#include "stterrain.hpp"

namespace zonetool::iw9::converter::jup::stterrain
{
	namespace
	{
		namespace target = zonetool::jup;
	}

	void dump(StTerrain* asset)
	{
		if (asset->surfaceCount || asset->mapsCount || asset->imageGroupCount || asset->lightmapCount || asset->unknownB0Count || asset->unknown108Count)
		{
			ZONETOOL_WARNING("stterrain \"%s\": %u terrain surfaces are not converted", xhash_name(asset->name).data(), asset->surfaceCount); // TODO: StTerrain surfaces
			return;
		}

		target::StTerrain converted{};
		converted.name.value = asset->name.value;
		std::memcpy(converted.unknown80, asset->unknown58, sizeof(asset->unknown58));
		target::st_terrain::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_ST_TERRAIN), target::get_asset_name(target::ASSET_TYPE_ST_TERRAIN, &converted));
	}

	void dump(VHMData* asset)
	{
		if (asset->layerCount)
		{
			ZONETOOL_WARNING("vhmdata \"%s\": %u height map layers are not converted", xhash_name(asset->name).data(), asset->layerCount); // TODO: VHMData layers
			return;
		}

		target::VHMData converted{};
		converted.name.value = asset->name.value;
		target::vhm_data::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_VHMDATA), target::get_asset_name(target::ASSET_TYPE_VHMDATA, &converted));
	}
}
