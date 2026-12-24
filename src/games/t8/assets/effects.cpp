#include <std_include.hpp>
#include "effects.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_status_effect_unknown30(zone_reader& reader, StatusEffectUnknown30& value)
		{
			reader.read_asset(ASSET_TYPE_POSTFXBUNDLE, value.unknown40);
			reader.read_asset(ASSET_TYPE_POSTFXBUNDLE, value.unknown48);
			reader.read_asset(ASSET_TYPE_TAGFX, value.unknown50);
			reader.read_asset(ASSET_TYPE_TAGFX, value.unknown58);
			reader.read_asset(ASSET_TYPE_TAGFX, value.unknown60);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, value.unknown70);
			reader.read_asset(ASSET_TYPE_RUMBLE, value.unknown98);
			reader.read_asset(ASSET_TYPE_GESTURE, value.unknownD0);
			reader.read_asset(ASSET_TYPE_GESTURETABLE, value.unknownD8);
		}

		void read_status_effect_unknown1_e8(zone_reader& reader, StatusEffectUnknown1E8& value)
		{
			reader.read_asset(ASSET_TYPE_FX, value.unknown0);
			reader.read_asset(ASSET_TYPE_FX, value.unknown8);
		}
	}

	void ballistic_desc::read(zone_reader& reader, BallisticDesc* asset)
	{

	}

	void beam::read(zone_reader& reader, Beam* asset)
	{
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown10);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown18);
		reader.read_array(asset->unknown68, 3, asset->unknown68Count);
		reader.read_array(asset->unknown80, 3, asset->unknown80Count);
		reader.read_array(asset->unknownC0, 3, asset->unknownC0Count);
		reader.read_array(asset->unknownD8, 3, asset->unknownD8Count);
		reader.read_array(asset->unknown120, 3, asset->unknown120Count);
		reader.read_array(asset->unknown138, 3, asset->unknown138Count);
		reader.read_array(asset->unknown168, 3, asset->unknown168Count);
		reader.read_array(asset->unknown180, 3, asset->unknown180Count);
		reader.read_array(asset->unknown198, 3, asset->unknown198Count);
		reader.read_array(asset->unknown1B0, 3, asset->unknown1B0Count);
		reader.read_array(asset->unknown200, 3, asset->unknown200Count);
		reader.read_array(asset->unknown210, 3, asset->unknown210Count);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown3F8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown400);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown408);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown410);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown418);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown420);
		reader.read_array(asset->unknown470, 3, asset->unknown470Count);
		reader.read_array(asset->unknown488, 3, asset->unknown488Count);
		reader.read_array(asset->unknown4A0, 3, asset->unknown4A0Count);
		reader.read_array(asset->unknown4B8, 3, asset->unknown4B8Count);
	}

	void flame_table::read(zone_reader& reader, FlameTable* asset)
	{
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1C0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1C8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1D0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1D8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1E0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1E8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1F0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1F8);
	}

	void laser::read(zone_reader& reader, Laser* asset)
	{
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown10);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown40);
	}

	void shell_shock::read(zone_reader& reader, ShellShock* asset)
	{
		reader.read_string(asset->unknown70);
		reader.read_string(asset->unknownA0);
	}

	void status_effect::read(zone_reader& reader, StatusEffect* asset)
	{
		reader.read_asset(ASSET_TYPE_STATUSEFFECT, asset->unknown10);
		reader.read_string(asset->unknown20);
		reader.read_asset(ASSET_TYPE_SHELLSHOCK, asset->unknown28);
		read_status_effect_unknown30(reader, asset->unknown30);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown1B0);
		read_status_effect_unknown1_e8(reader, asset->unknown1E8);
		reader.read_array(asset->unknown208, 3, asset->unknown208Count);
	}

	void tag_fx::read(zone_reader& reader, TagFx* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			reader.read_asset(ASSET_TYPE_FX, unknown18[i].unknown0);
			for (auto& entry : unknown18[i].unknown8)
			{
				reader.read_asset(ASSET_TYPE_FX, entry);
			}
		}
	}

	void tracer::read(zone_reader& reader, Tracer* asset)
	{
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown18);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownB0);
		reader.read_array(asset->unknownC8, 3, asset->unknownC8Count);
	}

	void vehicle_fx_def::read(zone_reader& reader, VehicleFxDef* asset)
	{
		for (auto& entry : asset->unknown20)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		for (auto& entry : asset->unknown160)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		for (auto& entry : asset->unknown2A0)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
	}
}
