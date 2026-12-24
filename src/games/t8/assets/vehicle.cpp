#include <std_include.hpp>
#include "vehicle.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void vehicle::read(zone_reader& reader, Vehicle* asset)
	{
		reader.read_array(asset->unknown140, 3, asset->unknown140Count);
		for (auto& entry : asset->unknown398)
		{
		}
		for (auto& entry : asset->unknown7A0)
		{
		}
		for (auto& entry : asset->unknownF38)
		{
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, entry.unknown0);
		}
		reader.read_asset(ASSET_TYPE_VEHICLESOUNDDEF, asset->unknown1188);
		reader.read_asset(ASSET_TYPE_VEHICLESOUNDDEF, asset->unknown1190);
		reader.read_string(asset->unknown11D8);
		for (auto& entry : asset->unknown1270)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, entry);
		}
		for (auto& entry : asset->unknown12A0)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, entry);
		}
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1308);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1310);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1318);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1320);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown1330);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown1340);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown1350);
		reader.read_asset(ASSET_TYPE_VEHICLEFXDEF, asset->unknown1360);
		for (auto& pointer : asset->unknown1368)
		{
			reader.read_asset(ASSET_TYPE_VEHICLEFXDEF, pointer);
		}
		reader.read_asset(ASSET_TYPE_FX, asset->unknown13A0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown13C0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown13E8);
		for (auto& entry : asset->unknown1408)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		for (auto& entry : asset->unknown1438)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		for (auto& entry : asset->unknown1468)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		for (auto& entry : asset->unknown1498)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		reader.read_string(asset->unknown14D8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown14F0);
		reader.read_string(asset->unknown14F8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1540);
		reader.read_string(asset->unknown1558);
		reader.read_string(asset->unknown1568);
		reader.read_string(asset->unknown1578);
		reader.read_string(asset->unknown1588);
		reader.read_string(asset->unknown1598);
		reader.read_string(asset->unknown15A8);
		reader.read_string(asset->unknown15B8);
		reader.read_string(asset->unknown15C8);
		reader.read_string(asset->unknown15D8);
		reader.read_string(asset->unknown15E8);
		reader.read_string(asset->unknown15F8);
		reader.read_string(asset->unknown1608);
		reader.read_string(asset->unknown1618);
		reader.read_string(asset->unknown1628);
		reader.read_string(asset->unknown1638);
		reader.read_string(asset->unknown1648);
		reader.read_string(asset->unknown1658);
		reader.read_string(asset->unknown1668);
		reader.read_array(asset->unknown1678, 3, asset->unknown1678Count);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown16B0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown16C0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown16C8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1980);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1988);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1990);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1998);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown19A0);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown19A8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown19B0);
		reader.read_asset(ASSET_TYPE_ANIMSTATEMACHINE, asset->unknown19B8);
		reader.read_asset(ASSET_TYPE_ANIMSELECTORTABLE, asset->unknown19C0);
		reader.read_asset(ASSET_TYPE_ANIMMAPPINGTABLE, asset->unknown19C8);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown19D8);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown19E0);
		reader.read_asset(ASSET_TYPE_DESTRUCTIBLEDEF, asset->unknown19E8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown19F0);
		read_script_bundle_object(reader, asset->unknown1A10);
	}

	void vehicle_sound_def::read(zone_reader& reader, VehicleSoundDef* asset)
	{
		reader.read_string(asset->unknown388);
		reader.read_string(asset->unknown760);
		reader.read_string(asset->unknownA80);
		if (const auto unknown_a88 = reader.read_array(asset->unknownA88, 7))
		{
			reader.read_string(unknown_a88->unknown0);
		}
	}
}
