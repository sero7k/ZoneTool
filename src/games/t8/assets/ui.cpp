#include <std_include.hpp>
#include "ui.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_player_global_tunables_unknown10_unknown0_unknown20(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown0Unknown20& value)
		{
			for (auto& entry : value.unknown0)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown20)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown40)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown60)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown80)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
		}

		void read_player_global_tunables_unknown10_unknown0_unknown120(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown0Unknown120& value)
		{
			reader.read_array(value.unknown0, 3, value.unknown0Count);
			reader.read_array(value.unknown10, 3, value.unknown10Count);
			reader.read_array(value.unknown20, 3, value.unknown20Count);
			reader.read_array(value.unknown30, 3, value.unknown30Count);
			reader.read_array(value.unknown40, 3, value.unknown40Count);
			reader.read_array(value.unknown50, 3, value.unknown50Count);
			reader.read_array(value.unknown60, 3, value.unknown60Count);
			reader.read_array(value.unknown70, 3, value.unknown70Count);
			reader.read_array(value.unknown80, 3, value.unknown80Count);
			reader.read_array(value.unknown90, 3, value.unknown90Count);
			reader.read_array(value.unknownA0, 3, value.unknownA0Count);
			reader.read_array(value.unknownB0, 3, value.unknownB0Count);
			reader.read_array(value.unknownC0, 3, value.unknownC0Count);
			reader.read_array(value.unknownD0, 3, value.unknownD0Count);
			reader.read_array(value.unknownE0, 3, value.unknownE0Count);
			reader.read_array(value.unknownF0, 3, value.unknownF0Count);
			reader.read_array(value.unknown100, 3, value.unknown100Count);
		}

		void read_player_global_tunables_unknown10_unknown0(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown0& value)
		{
			reader.read_array(value.unknown0, 3, value.unknown0Count);
			reader.read_array(value.unknown10, 3, value.unknown10Count);
			read_player_global_tunables_unknown10_unknown0_unknown20(reader, value.unknown20);
			for (auto& entry : value.unknownC0)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknownE0)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown100)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			read_player_global_tunables_unknown10_unknown0_unknown120(reader, value.unknown120);
		}

		void read_player_global_tunables_unknown10_unknown238_unknown0(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown238Unknown0& value)
		{
			reader.read_array(value.unknown0, 3, value.unknown0Count);
			for (auto& entry : value.unknown10)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown30)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown50)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
		}

		void read_player_global_tunables_unknown10_unknown238_unknown220(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown238Unknown220& value)
		{
			reader.read_array(value.unknown0, 3, value.unknown0Count);
			reader.read_array(value.unknown10, 3, value.unknown10Count);
			reader.read_array(value.unknown20, 3, value.unknown20Count);
			for (auto& entry : value.unknown30)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			reader.read_array(value.unknown50, 3, value.unknown50Count);
			for (auto& entry : value.unknown60)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			for (auto& entry : value.unknown80)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
		}

		void read_player_global_tunables_unknown10_unknown238(zone_reader& reader, PlayerGlobalTunablesUnknown10Unknown238& value)
		{
			read_player_global_tunables_unknown10_unknown238_unknown0(reader, value.unknown0);
			read_player_global_tunables_unknown10_unknown238_unknown0(reader, value.unknown80);
			reader.read_array(value.unknown100, 3, value.unknown100Count);
			reader.read_array(value.unknown110, 3, value.unknown110Count);
			reader.read_array(value.unknown120, 3, value.unknown120Count);
			reader.read_array(value.unknown130, 3, value.unknown130Count);
			reader.read_array(value.unknown140, 3, value.unknown140Count);
			reader.read_array(value.unknown150, 3, value.unknown150Count);
			reader.read_array(value.unknown160, 3, value.unknown160Count);
			reader.read_array(value.unknown170, 3, value.unknown170Count);
			reader.read_array(value.unknown180, 3, value.unknown180Count);
			reader.read_array(value.unknown190, 3, value.unknown190Count);
			reader.read_array(value.unknown1A0, 3, value.unknown1A0Count);
			reader.read_array(value.unknown1B0, 3, value.unknown1B0Count);
			reader.read_array(value.unknown1C0, 3, value.unknown1C0Count);
			reader.read_array(value.unknown1D0, 3, value.unknown1D0Count);
			reader.read_array(value.unknown1E0, 3, value.unknown1E0Count);
			reader.read_array(value.unknown1F0, 3, value.unknown1F0Count);
			for (auto& entry : value.unknown200)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			read_player_global_tunables_unknown10_unknown238_unknown220(reader, value.unknown220);
			for (auto& entry : value.unknown2C0)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
			reader.read_array(value.unknown2E0, 3, value.unknown2E0Count);
			for (auto& entry : value.unknown2F0)
			{
				reader.read_array(entry.unknown0, 3, entry.unknown0Count);
			}
		}
	}

	void font_icon::read(zone_reader& reader, FontIcon* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown18[i].unknown8);
		}

		reader.read_array(asset->unknown20, 3, asset->unknown20Count);
	}

	void objective::read(zone_reader& reader, Objective* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown68);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown80);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownC8);
		read_script_bundle_object(reader, asset->unknownF0);
	}

	void objective_list::read(zone_reader& reader, ObjectiveList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_OBJECTIVE, asset->unknown18, asset->unknown18Count);
	}

	void player_global_tunables::read(zone_reader& reader, PlayerGlobalTunables* asset)
	{
		for (auto& entry : asset->unknown10)
		{
			read_player_global_tunables_unknown10_unknown0(reader, entry.unknown0);
			read_player_global_tunables_unknown10_unknown238(reader, entry.unknown238);
		}
		reader.read_array(asset->unknownFE8, 3, asset->unknownFE8Count);
		reader.read_array(asset->unknownFF8, 3, asset->unknownFF8Count);
		for (auto& entry : asset->unknown1008)
		{
			reader.read_array(entry.unknown0, 3, entry.unknown0Count);
		}
	}
}
