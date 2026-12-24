#include <std_include.hpp>
#include "tables.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void read_script_bundle_object(zone_reader& reader, ScriptBundleObject& object)
	{
		check_layout(reader, object, {&object.keyValues, &object.lists});
		reader.read_array(object.keyValues, 7, object.keyValueCount);

		const auto lists = reader.read_array(object.lists, 7, object.listCount);
		for (auto i = 0ull; lists && i < object.listCount; i++)
		{
			check_layout(reader, lists[i], {&lists[i].objects});
			const auto objects = reader.read_array(lists[i].objects, 7, lists[i].objectCount);
			for (auto j = 0ull; objects && j < lists[i].objectCount; j++)
			{
				read_script_bundle_object(reader, objects[j]);
			}
		}
	}

	void string_table::read(zone_reader& reader, StringTable* asset)
	{
		check_layout(reader, *asset, {&asset->values, &asset->cellOrder, &asset->hashes});

		const auto cell_count = asset->columnCount * asset->rowCount;
		const auto values = reader.read_array(asset->values, 7, cell_count);
		for (auto i = 0; values && i < cell_count; i++)
		{
			const auto is_string = values[i].type < 2 || values[i].type > 8;
			check_layout(reader, values[i], {is_string ? &values[i].string : nullptr});
			if (is_string)
			{
				reader.read_string(values[i].string);
			}
		}

		reader.read_array(asset->cellOrder, 1, cell_count);
		reader.read_array(asset->hashes, 7, asset->hashCount);
	}

	void structured_table::read(zone_reader& reader, StructuredTable* asset)
	{
		check_layout(reader, *asset, {&asset->cells, &asset->cellIndices, &asset->properties, &asset->propertyIndices});

		const auto cell_count = asset->entryCount * asset->propertyCount;
		const auto cells = reader.read_array(asset->cells, 7, cell_count);
		for (auto i = 0; cells && i < cell_count; i++)
		{
			check_layout(reader, cells[i], {cells[i].type != 2 ? &cells[i].string : nullptr});
			if (cells[i].type != 2)
			{
				reader.read_string(cells[i].string);
			}
		}

		reader.read_array(asset->cellIndices, 3, cell_count);

		const auto properties = reader.read_array(asset->properties, 7, asset->propertyCount);
		for (auto i = 0; properties && i < asset->propertyCount; i++)
		{
			check_layout(reader, properties[i], {&properties[i].name});
			reader.read_string(properties[i].name);
		}

		reader.read_array(asset->propertyIndices, 3, asset->propertyCount);
	}

	void key_value_pairs::read(zone_reader& reader, KeyValuePairs* asset)
	{
		check_layout(reader, *asset, {&asset->keyValuePairs});
		const auto pairs = reader.read_array(asset->keyValuePairs, 7, asset->numVariables);
		for (auto i = 0; pairs && i < asset->numVariables; i++)
		{
			check_layout(reader, pairs[i], {&pairs[i].value});
			reader.read_string(pairs[i].value);
		}
	}

	void key_value_pairs::dump(KeyValuePairs* asset)
	{
		std::string text = "key,value\n";
		for (auto i = 0; asset->keyValuePairs && i < asset->numVariables; i++)
		{
			const auto& pair = asset->keyValuePairs[i];
			text += std::format("{},{}\n", xhash_name({.value = pair.key}), pair.value ? pair.value : "");
		}

		filesystem::file file(std::format("keyvaluepairs/{}.csv", xhash_name(asset->name)));
		file.open("wb");
		file.write(text);
		file.close();
	}

	void bg_cache::read(zone_reader& reader, BGCache* asset)
	{
		check_layout(reader, *asset, {&asset->infos});
		const auto infos = reader.read_array(asset->infos, 7, asset->infoCount);
		for (auto i = 0u; infos && i < asset->infoCount; i++)
		{
			check_layout(reader, infos[i], {});
		}
	}

	void script_bundle::read(zone_reader& reader, ScriptBundle* asset)
	{
		check_layout(reader, *asset, {&asset->object.keyValues, &asset->object.lists});
		read_script_bundle_object(reader, asset->object);
	}

	namespace
	{
		void read_arena_seasons_unknown20_unknown8(zone_reader& reader, ArenaSeasonsUnknown20Unknown8& value)
		{
			const auto unknown18 = reader.read_array(value.unknown18, 7, value.unknown18Count);
			for (auto i = 0ull; unknown18 && i < value.unknown18Count; i++)
			{
				if (const auto unknown0 = reader.read_array(unknown18[i].unknown0, 7))
				{
					reader.read_array(unknown0->unknown18, 7, unknown0->unknown18Count);
				}
			}
		}

		void read_player_sounds_table_unknown10(zone_reader& reader, PlayerSoundsTableUnknown10& value)
		{
			reader.read_array(value.unknown0, 7);
		}

		void read_cg_media_table_unknown10(zone_reader& reader, CgMediaTableUnknown10& value)
		{
			if (const auto unknown0 = reader.read_array(value.unknown0, 7))
			{
				for (auto& entry : unknown0->unknown10)
				{
					read_player_sounds_table_unknown10(reader, entry);
				}
			}
		}

		void read_d_log_event_unknown40_unknown10(zone_reader& reader, DLogEventUnknown40Unknown10& value)
		{
			reader.read_string(value.unknown10);
			reader.read_array(value.unknown18, 7, value.unknown18Count);
		}

		void read_map_table_unknown18_unknown0(zone_reader& reader, MapTableUnknown18Unknown0& value)
		{
			reader.read_string(value.unknown0);
			reader.read_string(value.unknown40);
			reader.read_string(value.unknown68);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknownE0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknownE8);
			reader.read_string(value.unknownF0);
			reader.read_string(value.unknownF8);
			reader.read_asset(ASSET_TYPE_OBJECTIVELIST, value.unknown100);
			reader.read_string(value.unknown108);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLELIST, value.unknown110);
			reader.read_string(value.unknown138);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown140);
			reader.read_asset_array(ASSET_TYPE_PLAYERROLETEMPLATE, value.unknown150, value.unknown150Count);
			read_script_bundle_object(reader, value.unknown178);
		}

		void read_playlistglobalsettings_unknown18(zone_reader& reader, PlaylistglobalsettingsUnknown18& value)
		{
			reader.read_string(value.unknown18);

			const auto unknown30 = reader.read_array(value.unknown30, 7, value.unknown30Count);
			for (auto i = 0ull; unknown30 && i < value.unknown30Count; i++)
			{
				reader.read_string(unknown30[i].unknown10);
			}

			reader.read_array(value.unknown40, 7, value.unknown40Count);
		}

		void read_playlists_unknown40_unknown40_unknown0(zone_reader& reader, PlaylistsUnknown40Unknown40Unknown0& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown38);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown40);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown48);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown50);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown58);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown60);
			reader.read_string(value.unknownA8);

			const auto unknown_e0 = reader.read_array(value.unknownE0, 7, value.unknownE0Count);
			for (auto i = 0ull; unknown_e0 && i < value.unknownE0Count; i++)
			{
				reader.read_string(unknown_e0[i].unknown10);
			}

			const auto unknown_f0 = reader.read_array(value.unknownF0, 7, value.unknownF0Count);
			for (auto i = 0ull; unknown_f0 && i < value.unknownF0Count; i++)
			{
				read_playlistglobalsettings_unknown18(reader, unknown_f0[i]);
			}

			const auto unknown100 = reader.read_array(value.unknown100, 7, value.unknown100Count);
			for (auto i = 0ull; unknown100 && i < value.unknown100Count; i++)
			{
				reader.read_array(unknown100[i].unknown0, 7);
				if (const auto unknown8 = reader.read_array(unknown100[i].unknown8, 7))
				{
					const auto unknown30 = reader.read_array(unknown8->unknown30, 7, unknown8->unknown30Count);
					for (auto j = 0ull; unknown30 && j < unknown8->unknown30Count; j++)
					{
						read_playlistglobalsettings_unknown18(reader, unknown30[j]);
					}
				}
			}

			read_script_bundle_object(reader, value.unknown118);
		}

		void read_ai_type_unknown_aa0(zone_reader& reader, AITypeUnknownAA0& value)
		{
			if (const auto unknown0 = reader.read_array(value.unknown0, 7))
			{
				read_script_bundle_object(reader, unknown0->unknown20);
			}
		}
	}

	void arena_seasons::read(zone_reader& reader, ArenaSeasons* asset)
	{
		const auto unknown20 = reader.read_array(asset->unknown20, 7, asset->unknown20Count);
		for (auto i = 0ull; unknown20 && i < asset->unknown20Count; i++)
		{
			if (const auto unknown8 = reader.read_array(unknown20[i].unknown8, 7))
			{
				read_arena_seasons_unknown20_unknown8(reader, *unknown8);
			}
		}

		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			reader.read_array(unknown28[i].unknown10, 3, unknown28[i].unknown10Count);
		}
	}

	void bitfield::read(zone_reader& reader, BitField* asset)
	{
		reader.read_array(asset->unknown20, 7, asset->unknown20Count * asset->unknown18);
	}

	void bullet_penetration::read(zone_reader& reader, BulletPenetration* asset)
	{

	}

	void cg_media_table::read(zone_reader& reader, CgMediaTable* asset)
	{
		for (auto& entry : asset->unknown10)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown30)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown50)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown70)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown90)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknownB0)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknownD0)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknownF0)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown110)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown130)
		{
			read_cg_media_table_unknown10(reader, entry);
		}
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown150);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown158);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown160);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown168);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown170);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown178);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown180);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown188);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown190);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown198);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1A0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1A8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1B0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1B8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1C0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1C8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1D0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1D8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1E0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1E8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1F0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown1F8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown200);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown208);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown210);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown218);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown220);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown228);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown230);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown238);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown240);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown248);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown250);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown258);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown260);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown268);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown270);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown278);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown280);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown288);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown290);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown298);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2A0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2A8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2B0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2B8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2C0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown2C8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown2D0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2D8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2E0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2E8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2F0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown2F8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown300);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown308);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown310);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown318);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown320);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown328);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown330);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown338);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown340);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown348);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown350);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown358);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown360);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown368);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown370);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown378);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown380);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown388);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown390);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown398);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3A0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3A8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3B0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3B8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3C0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3C8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3D0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3D8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3E0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3E8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3F0);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown3F8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown400);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown408);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown410);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown418);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown420);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown428);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown430);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown438);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown440);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown448);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown450);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown458);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown460);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown468);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown470);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown478);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown480);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown488);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown490);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown498);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4A0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4A8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4B0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4B8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4C0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4C8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4D0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4D8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4E0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4E8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4F0);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown4F8);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown500);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown508);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown510);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown518);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown520);
	}

	void dlog_event::read(zone_reader& reader, DLogEvent* asset)
	{
		reader.read_string(asset->unknown0);
		reader.read_asset(ASSET_TYPE_DDL, asset->unknown38);

		const auto unknown40 = reader.read_array(asset->unknown40, 7, asset->unknown40Count);
		for (auto i = 0ull; unknown40 && i < asset->unknown40Count; i++)
		{
			if (const auto unknown10 = reader.read_array(unknown40[i].unknown10, 7))
			{
				read_d_log_event_unknown40_unknown10(reader, *unknown10);
			}
		}

		reader.read_array(asset->unknown50, 7, asset->unknown50Count);

		const auto unknown60 = reader.read_array(asset->unknown60, 7, asset->unknown60Count);
		for (auto i = 0ull; unknown60 && i < asset->unknown60Count; i++)
		{
			if (const auto unknown8 = reader.read_array(unknown60[i].unknown8, 7))
			{
				reader.read_array(unknown8->unknown28, 3, unknown8->unknown28Count);
			}
		}
	}

	void feature_table::read(zone_reader& reader, FeatureTable* asset)
	{

	}

	void footstep_table::read(zone_reader& reader, FootstepTable* asset)
	{
		for (auto& entry : asset->unknown10)
		{
			read_player_sounds_table_unknown10(reader, entry);
		}
	}

	void leaderboard_def::read(zone_reader& reader, LeaderboardDef* asset)
	{
		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			reader.read_string(unknown28[i].unknown0);
		}
	}

	void loc_dmg_table::read(zone_reader& reader, LocDmgTable* asset)
	{

	}

	void map_table::read(zone_reader& reader, MapTable* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_map_table_unknown18_unknown0(reader, unknown18[i]);
		}
	}

	void map_table_list::read(zone_reader& reader, MapTableList* asset)
	{
		reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		reader.read_array(asset->unknown38, 7, asset->unknown38Count);
		reader.read_array(asset->unknown48, 7, asset->unknown48Count);
		reader.read_array(asset->unknown58, 7, asset->unknown58Count);
		reader.read_array(asset->unknown68, 7, asset->unknown68Count);
		reader.read_array(asset->unknown78, 7, asset->unknown78Count);
		reader.read_array(asset->unknown88, 7, asset->unknown88Count);
	}

	void playlists::read(zone_reader& reader, Playlists* asset)
	{
		const auto unknown20 = reader.read_array(asset->unknown20, 7, asset->unknown20Count);
		for (auto i = 0ull; unknown20 && i < asset->unknown20Count; i++)
		{
			reader.read_array(unknown20[i].unknown0, 7);
		}

		const auto unknown30 = reader.read_array(asset->unknown30, 7, asset->unknown30Count);
		for (auto i = 0ull; unknown30 && i < asset->unknown30Count; i++)
		{
			if (const auto unknown0 = reader.read_array(unknown30[i].unknown0, 7))
			{
				const auto unknown30_data = reader.read_array(unknown0->unknown30, 7, unknown0->unknown30Count);
				for (auto j = 0ull; unknown30_data && j < unknown0->unknown30Count; j++)
				{
					read_playlistglobalsettings_unknown18(reader, unknown30_data[j]);
				}
			}
		}

		const auto unknown40 = reader.read_array(asset->unknown40, 7, asset->unknown40Count);
		for (auto i = 0ull; unknown40 && i < asset->unknown40Count; i++)
		{
			const auto unknown40_data = reader.read_array(unknown40[i].unknown40, 7, unknown40[i].unknown40Count);
			for (auto j = 0ull; unknown40_data && j < unknown40[i].unknown40Count; j++)
			{
				read_playlists_unknown40_unknown40_unknown0(reader, unknown40_data[j]);
			}
		}
	}

	void playlist_schedule::read(zone_reader& reader, PlaylistSchedule* asset)
	{
		const auto unknown30 = reader.read_array(asset->unknown30, 7, asset->unknown30Count);
		for (auto i = 0ull; unknown30 && i < asset->unknown30Count; i++)
		{
			reader.read_array(unknown30[i].unknown20, 3, unknown30[i].unknown20Count);
		}
	}

	void script_bundle_list::read(zone_reader& reader, ScriptBundleList* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_ai_type_unknown_aa0(reader, unknown18[i]);
		}
	}
}
