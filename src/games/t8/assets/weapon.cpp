#include <std_include.hpp>
#include "weapon.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_attachment_unique_unknown_c0_unknown8(zone_reader& reader, AttachmentUniqueUnknownC0Unknown8& value, const AttachmentUnique& owner)
		{
			reader.read_asset_array(ASSET_TYPE_XMODEL, value.unknown0, owner.unknownBC);
			reader.read_asset_array(ASSET_TYPE_XMODEL, value.unknown8, owner.unknownBC);
			reader.read_array(value.unknown10, 3, owner.unknownBC);
			reader.read_array(value.unknown18, 3, owner.unknownBC);
			reader.read_array(value.unknown20, 3, owner.unknownBC);
		}

		void read_attachment_unique_unknown2_b0(zone_reader& reader, AttachmentUniqueUnknown2B0& value, const AttachmentUnique& owner)
		{
			reader.read_asset_array(ASSET_TYPE_XMODEL, value.unknown0, owner.unknownBC);
			reader.read_array(value.unknown8, 3, owner.unknownBC);
			reader.read_array(value.unknown10, 3, owner.unknownBC);
			reader.read_array(value.unknown18, 3, owner.unknownBC);
		}

		void read_attachment_unique_unknown410(zone_reader& reader, AttachmentUniqueUnknown410& value)
		{
			const auto unknown0 = reader.read_array(value.unknown0, 7, value.unknown0Count);
			for (auto i = 0ull; unknown0 && i < value.unknown0Count; i++)
			{
				const auto unknown0_data = reader.read_array(unknown0[i].unknown0, 7, unknown0[i].unknown0Count);
				for (auto j = 0ull; unknown0_data && j < unknown0[i].unknown0Count; j++)
				{
					for (auto& pointer : unknown0_data[j].unknown0)
					{
						if (const auto pointer_data = reader.read_array(pointer, 7))
						{
							reader.read_asset_array(ASSET_TYPE_MATERIAL, pointer_data->unknown0, pointer_data->unknown0Count);
						}
					}
				}
			}
		}

		void read_weapon_unknown_a88(zone_reader& reader, WeaponUnknownA88& value, const Weapon& owner)
		{
			reader.read_asset_array(ASSET_TYPE_XMODEL, value.unknown0, owner.unknownA70Count);
			reader.read_array(value.unknown8, 3, owner.unknownA70Count);
			reader.read_array(value.unknown10, 3, owner.unknownA70Count);
			reader.read_array(value.unknown18, 3, owner.unknownA70Count);
		}

		void read_weapon_unknown1420(zone_reader& reader, WeaponUnknown1420& value)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown8);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown10);
			reader.read_asset(ASSET_TYPE_FX, value.unknown18);
		}

		void read_player_outfit_unknown_b8_unknown68_unknown0(zone_reader& reader, PlayerOutfitUnknownB8Unknown68Unknown0& value)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown28);
		}

		void read_weapon_camo_unknown10(zone_reader& reader, WeaponCamoUnknown10& value)
		{
			const auto unknown0 = reader.read_array(value.unknown0, 7, value.unknown0Count);
			for (auto i = 0ull; unknown0 && i < value.unknown0Count; i++)
			{
				reader.read_asset_array(ASSET_TYPE_MATERIAL, unknown0[i].unknown0, unknown0[i].unknown0Count);
				reader.read_asset_array(ASSET_TYPE_IMAGE, unknown0[i].unknown8, unknown0[i].unknown0Count);

				const auto unknown10 = reader.read_array(unknown0[i].unknown10, 7, unknown0[i].unknown0Count);
				for (auto j = 0ull; unknown10 && j < unknown0[i].unknown0Count; j++)
				{
					read_player_outfit_unknown_b8_unknown68_unknown0(reader, unknown10[j]);
				}
			}
		}
	}

	void attachment::read(zone_reader& reader, Attachment* asset)
	{
		reader.read_asset(ASSET_TYPE_ATTACHMENT, asset->unknown10);
		reader.read_string(asset->unknown3E8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown428);
		for (auto& pointer : asset->unknown430)
		{
			reader.read_asset(ASSET_TYPE_STATUSEFFECT, pointer);
		}
	}

	void attachment_unique::read(zone_reader& reader, AttachmentUnique* asset)
	{
		reader.read_asset(ASSET_TYPE_ATTACHMENTUNIQUE, asset->unknown10);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown48);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown50);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown58);
		reader.read_array(asset->unknownA8, 3);
		reader.read_array(asset->unknownB0, 3);
		for (auto& entry : asset->unknownC0)
		{
			for (auto& record : entry.unknown8)
			{
				read_attachment_unique_unknown_c0_unknown8(reader, record, *asset);
			}
			for (auto& record : entry.unknown58)
			{
				read_attachment_unique_unknown_c0_unknown8(reader, record, *asset);
			}
			reader.read_asset(ASSET_TYPE_IMAGE, entry.unknownD8);
		}
		for (auto& entry : asset->unknown2B0)
		{
			read_attachment_unique_unknown2_b0(reader, entry, *asset);
		}
		for (auto& entry : asset->unknown350)
		{
			read_attachment_unique_unknown2_b0(reader, entry, *asset);
		}
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown3F0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown3F8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown400);
		reader.read_asset(ASSET_TYPE_WEAPONCAMO, asset->unknown408);
		read_attachment_unique_unknown410(reader, asset->unknown410);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown440);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown448);
		reader.read_asset_array(ASSET_TYPE_XANIM, asset->unknown490, 340);
		reader.read_asset_array(ASSET_TYPE_XANIM, asset->unknown498, 300);
		reader.read_asset_array(ASSET_TYPE_GESTURE, asset->unknown4C8, 8);
		reader.read_array(asset->unknown500, 3);
		reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->unknown540);
		reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->unknown548);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown778);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown780);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown788);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown790);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknown7C0);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknown7C8);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknown7D0);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknown7D8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown7E0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown7E8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown7F0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown7F8);
		reader.read_asset_array(ASSET_TYPE_TRACER, asset->unknown838, 4);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknown840);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknown848);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknown850);
	}

	void gesture::read(zone_reader& reader, Gesture* asset)
	{
		for (auto& pointer : asset->unknown20)
		{
			reader.read_asset(ASSET_TYPE_XANIM, pointer);
		}
		for (auto& pointer : asset->unknownC0)
		{
			reader.read_asset(ASSET_TYPE_XANIM, pointer);
		}
		for (auto& pointer : asset->unknown108)
		{
			reader.read_asset(ASSET_TYPE_XANIM, pointer);
		}
	}

	void gesture_table::read(zone_reader& reader, GestureTable* asset)
	{
		for (auto& pointer : asset->unknown10)
		{
			reader.read_asset(ASSET_TYPE_GESTURE, pointer);
		}
	}

	void shared_weapon_sounds::read(zone_reader& reader, SharedWeaponSounds* asset)
	{
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown10);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown18);
		for (auto& pointer : asset->unknown20)
		{
			reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, pointer);
		}
	}

	void weapon::read(zone_reader& reader, Weapon* asset)
	{
		reader.read_asset(ASSET_TYPE_WEAPONTUNABLES, asset->unknownA58);
		reader.read_asset(ASSET_TYPE_WEAPONTUNABLES, asset->unknownA60);
		reader.read_asset_array(ASSET_TYPE_XANIM, asset->unknown8B8, 340);
		reader.read_asset_array(ASSET_TYPE_XANIM, asset->unknown8C0, 300);
		reader.read_asset(ASSET_TYPE_XANIM, asset->unknownA68);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownA70, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownA78, asset->unknownA70Count);
		reader.read_array(asset->unknown8C8, 3);
		reader.read_array(asset->unknown8D0, 3);
		reader.read_array(asset->unknown8D8, 3);
		for (auto& entry : asset->unknownA88)
		{
			read_weapon_unknown_a88(reader, entry, *asset);
		}
		for (auto& entry : asset->unknownB28)
		{
			read_weapon_unknown_a88(reader, entry, *asset);
		}
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownA80);
		reader.read_asset(ASSET_TYPE_XCAM, asset->unknown8E8);
		reader.read_asset(ASSET_TYPE_XCAM, asset->unknown8F0);
		reader.read_asset(ASSET_TYPE_XCAM, asset->unknown8F8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownBC8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownBD0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownBD8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownBE0);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownBF0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownBE8);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownBF8);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownC00);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownC08);
		reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->unknownC10);
		reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->unknownC18);
		for (auto& entry : asset->unknownC20)
		{
			reader.read_asset(ASSET_TYPE_TAGFX, entry);
		}
		for (auto& entry : asset->unknownC40)
		{
			reader.read_asset(ASSET_TYPE_TAGFX, entry);
		}
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownC60);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownC68);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownC70);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownC78);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownC80);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownC88);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownC90);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownC98);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownCA0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownCA8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownCB0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownCB8);
		reader.read_array(asset->unknownCC0, 3, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownCC8, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownCD0, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownCD8, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->unknownCE0, asset->unknownA70Count);
		reader.read_array(asset->unknownCE8, 7, asset->unknownA70Count);
		reader.read_array(asset->unknownCF0, 7, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknownCF8, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknownD00, asset->unknownA70Count);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknownD08, asset->unknownA70Count);
		reader.read_array(asset->unknownD10, 7, asset->unknownA70Count);
		reader.read_array(asset->unknownD18, 0, asset->unknownA70Count);
		reader.read_array(asset->unknownD20, 0, asset->unknownA70Count);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownD28);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownD30);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD38);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD40);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD48);
		for (auto& entry : asset->unknown1420)
		{
			read_weapon_unknown1420(reader, entry);
		}
		reader.read_string(asset->unknown8B0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD50);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD58);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknownD60);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknownD68);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknownD70);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknownD78);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknownD80);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD88);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD90);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownD98);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownDA0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownDA8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownDB0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownDB8);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknown930);
		reader.read_asset(ASSET_TYPE_BALLISTICDESC, asset->unknownEA8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownE90);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownE98);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownEA0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownEB0);
		reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->unknownEB8);
		reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->unknownEC0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownEC8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownED0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownED8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownEE0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownEE8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownEF0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownEF8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF00);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF08);
		reader.read_array(asset->unknown938, 3, asset->unknown938Count);
		reader.read_array(asset->unknown950, 3, asset->unknown938Count);
		reader.read_array(asset->unknown940, 3, asset->unknown940Count);
		reader.read_array(asset->unknown958, 3, asset->unknown940Count);
		reader.read_array(asset->unknown948, 3, asset->unknown948Count);
		reader.read_array(asset->unknown960, 3, asset->unknown948Count);
		reader.read_asset_array(ASSET_TYPE_GESTURE, asset->unknown968, 8);
		if (const auto unknown978 = reader.read_array(asset->unknown978, 7))
		{
			for (auto& pointer : unknown978->unknown0)
			{
				reader.read_asset(ASSET_TYPE_GESTURETABLE, pointer);
			}
		}
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDC0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDC8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDD0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDD8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDE0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDE8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDF0);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownDF8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE00);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE08);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE10);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE18);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE20);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknownE28);
		reader.read_asset_array(ASSET_TYPE_TRACER, asset->unknownA20, 5);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknownE30);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknownE38);
		reader.read_asset(ASSET_TYPE_LASER, asset->unknownE40);
		reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->unknownE48);
		reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->unknownE50);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE58);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE60);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE68);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE70);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE78);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE80);
		reader.read_asset(ASSET_TYPE_BEAM, asset->unknownE88);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF10);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF18);
		for (auto& entry : asset->unknownF20)
		{
			reader.read_asset(ASSET_TYPE_FX, entry);
		}
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF38);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF40);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF48);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF50);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF58);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF60);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF68);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF70);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownF78);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownF80);
		reader.read_asset(ASSET_TYPE_WEAPONCAMO, asset->unknownA28);
		read_attachment_unique_unknown410(reader, asset->unknownA30);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF88);
		for (auto& entry : asset->unknown980)
		{
			reader.read_asset(ASSET_TYPE_STATUSEFFECT, entry.unknown0);
		}
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF90);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownF98);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownFA0);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknownFB8);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknownFC0);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknownFC8);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknownFD0);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->unknownFD8);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->unknownFE0);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->unknownFE8);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->unknownFF0);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->unknownFF8);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->unknown1000);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1008);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1010);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1018);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1020);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1028);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1030);
		if (const auto unknown_a40 = reader.read_array(asset->unknownA40, 7))
		{
			for (auto& pointer : unknown_a40->unknown0)
			{
				reader.read_asset(ASSET_TYPE_ATTACHMENT, pointer);
			}
		}
		if (const auto unknown_a48 = reader.read_array(asset->unknownA48, 7))
		{
			for (auto& pointer : unknown_a48->unknown0)
			{
				reader.read_asset(ASSET_TYPE_ATTACHMENTUNIQUE, pointer);
			}
		}
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown1038);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown1040);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown1048);
		reader.read_array(asset->unknownA50, 3);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown1050);
	}

	void weapon_camo::read(zone_reader& reader, WeaponCamo* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			read_weapon_camo_unknown10(reader, unknown10[i]);
		}
	}

	void weapon_tunables::read(zone_reader& reader, WeaponTunables* asset)
	{
		reader.read_array(asset->unknown4C8, 3, asset->unknown4C8Count);
		reader.read_string(asset->unknown18);
		reader.read_string(asset->unknown28);
		reader.read_array(asset->unknown8, 3);
		reader.read_array(asset->unknown10, 3);
		reader.read_array(asset->unknown0, 3);
		reader.read_string(asset->unknown20);
	}
}
