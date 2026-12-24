#include <std_include.hpp>
#include "player.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_character_body_type_unknown138(zone_reader& reader, CharacterBodyTypeUnknown138& value)
		{
			reader.read_array(value.unknown0, 1, value.unknown0Count);
			reader.read_array(value.unknown8, 1, value.unknown8Count);
		}

		void read_customization_table_unknown18_unknown0(zone_reader& reader, CustomizationTableUnknown18Unknown0& value)
		{
			reader.read_asset(ASSET_TYPE_PLAYERROLETEMPLATE, value.unknown8);
		}

		void read_customization_table_unknown28(zone_reader& reader, CustomizationTableUnknown28& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown20);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown28);
			reader.read_asset(ASSET_TYPE_CHARMIXER, value.unknown38);
			read_script_bundle_object(reader, value.unknown40);
		}

		void read_player_animation_unknown30(zone_reader& reader, PlayerAnimationUnknown30& value)
		{
			reader.read_string(value.unknown0);

			const auto unknown10 = reader.read_array(value.unknown10, 7, value.unknown10Count);
			for (auto i = 0ull; unknown10 && i < value.unknown10Count; i++)
			{
				reader.read_array(unknown10[i].unknown8, 3, unknown10[i].unknown8Count);
				reader.read_array(unknown10[i].unknown10, 3, unknown10[i].unknown10Count);
				reader.read_array(unknown10[i].unknown18, 3, unknown10[i].unknown10Count);
			}
		}

		void read_player_outfit_unknown68(zone_reader& reader, PlayerOutfitUnknown68& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown28);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, value.unknown30);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown38);
			reader.read_asset_array(ASSET_TYPE_MATERIAL, value.unknown48, value.unknown48Count);
		}

		void read_player_outfit_unknown78(zone_reader& reader, PlayerOutfitUnknown78& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown28);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown30);
			reader.read_asset_array(ASSET_TYPE_MATERIAL, value.unknown40, value.unknown40Count);
			reader.read_asset_array(ASSET_TYPE_MATERIAL, value.unknown50, value.unknown50Count);
		}

		void read_player_outfit_unknown_b8_unknown58(zone_reader& reader, PlayerOutfitUnknownB8Unknown58& value)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown0);
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown8);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown10);
		}

		void read_player_outfit_unknown_b8_unknown68_unknown0(zone_reader& reader, PlayerOutfitUnknownB8Unknown68Unknown0& value)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown28);
		}

		void read_player_outfit_unknown_b8(zone_reader& reader, PlayerOutfitUnknownB8& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown38);

			const auto unknown58 = reader.read_array(value.unknown58, 7, value.unknown58Count);
			for (auto i = 0ull; unknown58 && i < value.unknown58Count; i++)
			{
				read_player_outfit_unknown_b8_unknown58(reader, unknown58[i]);
			}

			reader.read_array(value.unknown60, 1, value.unknown58Count);

			const auto unknown68 = reader.read_array(value.unknown68, 7, value.unknown68Count);
			for (auto i = 0ull; unknown68 && i < value.unknown68Count; i++)
			{
				if (const auto unknown0 = reader.read_array(unknown68[i].unknown0, 7))
				{
					read_player_outfit_unknown_b8_unknown68_unknown0(reader, *unknown0);
				}
				reader.read_array(unknown68[i].unknown8, 3, unknown68[i].unknown8Count);
			}
		}

		void read_player_outfit_unknown_c8(zone_reader& reader, PlayerOutfitUnknownC8& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown38);
			reader.read_array(value.unknown48, 1, value.unknown48Count);

			const auto unknown58 = reader.read_array(value.unknown58, 7, value.unknown58Count);
			for (auto i = 0ull; unknown58 && i < value.unknown58Count; i++)
			{
				read_player_outfit_unknown_b8(reader, unknown58[i]);
			}
		}

		void read_ai_type_unknown_aa0(zone_reader& reader, AITypeUnknownAA0& value)
		{
			if (const auto unknown0 = reader.read_array(value.unknown0, 7))
			{
				read_script_bundle_object(reader, unknown0->unknown20);
			}
		}

		void read_player_sounds_table_unknown10(zone_reader& reader, PlayerSoundsTableUnknown10& value)
		{
			reader.read_array(value.unknown0, 7);
		}

		void read_player_talent_template_unknown18(zone_reader& reader, PlayerTalentTemplateUnknown18& value)
		{
			if (const auto unknown0 = reader.read_array(value.unknown0, 7))
			{
				read_script_bundle_object(reader, unknown0->unknown118);
			}
		}

		void read_spray_or_gesture_item_unknown20_unknown18(zone_reader& reader, SprayOrGestureItemUnknown20Unknown18& value)
		{
			reader.read_asset(ASSET_TYPE_GESTURE, value.unknown0);
			reader.read_asset(ASSET_TYPE_GESTURE, value.unknown8);
			reader.read_array(value.unknown18, 7, value.unknown18Count);
		}

		void read_spray_or_gesture_item_unknown20(zone_reader& reader, SprayOrGestureItemUnknown20& value)
		{
			reader.read_asset(ASSET_TYPE_GESTURE, value.unknown0);
			reader.read_asset(ASSET_TYPE_GESTURE, value.unknown8);

			const auto unknown18 = reader.read_array(value.unknown18, 7, value.unknown18Count);
			for (auto i = 0ull; unknown18 && i < value.unknown18Count; i++)
			{
				read_spray_or_gesture_item_unknown20_unknown18(reader, unknown18[i]);
			}
		}
	}

	void character_body_type::read(zone_reader& reader, CharacterBodyType* asset)
	{
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown40);
		reader.read_string(asset->unknown48);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown50);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown58);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown60);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown68);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown70);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown78);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown80);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown88);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown90);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown98);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownA0);
		reader.read_asset_array(ASSET_TYPE_PLAYEROUTFIT, asset->unknownB0, asset->unknownB0Count);
		read_script_bundle_object(reader, asset->unknownC8);
		reader.read_asset(ASSET_TYPE_PLAYERSOUNDSTABLE, asset->unknownE8);
		reader.read_asset(ASSET_TYPE_PLAYERFXTABLE, asset->unknownF0);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknownF8);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown100);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown108);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown110);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown118);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown120);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown128);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown130);
		read_character_body_type_unknown138(reader, asset->unknown138);

		const auto unknown150 = reader.read_array(asset->unknown150, 7, asset->unknownB0Count);
		for (auto i = 0ull; unknown150 && i < asset->unknownB0Count; i++)
		{
			reader.read_array(unknown150[i].unknown0, 1, unknown150[i].unknown0Count);
		}
	}

	void char_mixer::read(zone_reader& reader, CharMixer* asset)
	{
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown10);
	}

	void customization_table::read(zone_reader& reader, CustomizationTable* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			if (const auto unknown0 = reader.read_array(unknown18[i].unknown0, 7))
			{
				read_customization_table_unknown18_unknown0(reader, *unknown0);
			}
		}

		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			read_customization_table_unknown28(reader, unknown28[i]);
		}
	}

	void motion_matching_input::read(zone_reader& reader, MotionMatchingInput* asset)
	{

	}

	void player_animation::read(zone_reader& reader, PlayerAnimation* asset)
	{
		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
		reader.read_array(asset->unknown20, 7, asset->unknown18Count);

		const auto unknown30 = reader.read_array(asset->unknown30, 7, asset->unknown30Count);
		for (auto i = 0ull; unknown30 && i < asset->unknown30Count; i++)
		{
			read_player_animation_unknown30(reader, unknown30[i]);
		}

		const auto unknown40 = reader.read_array(asset->unknown40, 7, asset->unknown40Count);
		for (auto i = 0ull; unknown40 && i < asset->unknown40Count; i++)
		{
			read_player_animation_unknown30(reader, unknown40[i]);
		}
	}

	void player_fx_table::read(zone_reader& reader, PlayerFxTable* asset)
	{
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown10);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown18);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown20);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown28);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown30);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown38);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown40);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown48);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown50);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown58);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown60);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown68);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown70);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown78);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown80);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown88);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown90);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown98);
		reader.read_asset(ASSET_TYPE_FX, asset->unknownA0);
	}

	void player_movement_tunables::read(zone_reader& reader, PlayerMovementTunables* asset)
	{

	}

	void player_outfit::read(zone_reader& reader, PlayerOutfit* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown28);
		reader.read_asset(ASSET_TYPE_PLAYERFXTABLE, asset->unknown38);
		reader.read_asset(ASSET_TYPE_TAGFX, asset->unknown40);
		reader.read_asset(ASSET_TYPE_RAGDOLL, asset->unknown48);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown50);

		const auto unknown68 = reader.read_array(asset->unknown68, 7, asset->unknown68Count);
		for (auto i = 0ull; unknown68 && i < asset->unknown68Count; i++)
		{
			read_player_outfit_unknown68(reader, unknown68[i]);
		}

		const auto unknown78 = reader.read_array(asset->unknown78, 7, asset->unknown78Count);
		for (auto i = 0ull; unknown78 && i < asset->unknown78Count; i++)
		{
			read_player_outfit_unknown78(reader, unknown78[i]);
		}

		const auto unknown88 = reader.read_array(asset->unknown88, 7, asset->unknown88Count);
		for (auto i = 0ull; unknown88 && i < asset->unknown88Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown88[i].unknown28);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, unknown88[i].unknown30);
			for (auto& pointer : unknown88[i].unknown38)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, pointer);
			}
		}

		const auto unknown98 = reader.read_array(asset->unknown98, 7, asset->unknown98Count);
		for (auto i = 0ull; unknown98 && i < asset->unknown98Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown98[i].unknown28);
			for (auto& entry : unknown98[i].unknown30)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, entry);
			}
		}

		const auto unknown_a8 = reader.read_array(asset->unknownA8, 7, asset->unknownA8Count);
		for (auto i = 0ull; unknown_a8 && i < asset->unknownA8Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown_a8[i].unknown28);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, unknown_a8[i].unknown30);
			for (auto& entry : unknown_a8[i].unknown38)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, entry);
			}
		}

		const auto unknown_b8 = reader.read_array(asset->unknownB8, 7, asset->unknownB8Count);
		for (auto i = 0ull; unknown_b8 && i < asset->unknownB8Count; i++)
		{
			read_player_outfit_unknown_b8(reader, unknown_b8[i]);
		}

		const auto unknown_c8 = reader.read_array(asset->unknownC8, 7, asset->unknownC8Count);
		for (auto i = 0ull; unknown_c8 && i < asset->unknownC8Count; i++)
		{
			read_player_outfit_unknown_c8(reader, unknown_c8[i]);
		}

		const auto unknown_d8 = reader.read_array(asset->unknownD8, 7, asset->unknownD8Count);
		for (auto i = 0ull; unknown_d8 && i < asset->unknownD8Count; i++)
		{
			read_player_outfit_unknown_c8(reader, unknown_d8[i]);
		}

		const auto unknown_e8 = reader.read_array(asset->unknownE8, 7, asset->unknownE8Count);
		for (auto i = 0ull; unknown_e8 && i < asset->unknownE8Count; i++)
		{
			reader.read_array(unknown_e8[i].unknown0, 1, unknown_e8[i].unknown0Count);
			reader.read_array(unknown_e8[i].unknown8, 1, unknown_e8[i].unknown8Count);
		}

		const auto unknown_f8 = reader.read_array(asset->unknownF8, 7, asset->unknownF8Count);
		for (auto i = 0ull; unknown_f8 && i < asset->unknownF8Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown_f8[i].unknown48);
			reader.read_asset(ASSET_TYPE_IMAGE, unknown_f8[i].unknown50);
		}
	}

	void player_role_category::read(zone_reader& reader, PlayerRoleCategory* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown30);
		read_script_bundle_object(reader, asset->unknown40);
	}

	void player_role_category_table::read(zone_reader& reader, PlayerRoleCategoryTable* asset)
	{
		reader.read_asset_array(ASSET_TYPE_PLAYERROLECATEGORY, asset->unknown18, asset->unknown18Count);
	}

	void player_role_template::read(zone_reader& reader, PlayerRoleTemplate* asset)
	{
		reader.read_asset(ASSET_TYPE_CHARACTERBODYTYPE, asset->unknown30);
		reader.read_asset(ASSET_TYPE_PLAYERROLECATEGORY, asset->unknown38);
		reader.read_asset(ASSET_TYPE_PLAYERMOVEMENTTUNABLES, asset->unknown40);
		reader.read_asset(ASSET_TYPE_PLAYERTALENTTEMPLATE, asset->unknown48);
		read_script_bundle_object(reader, asset->unknown80);

		const auto unknown1_b0 = reader.read_array(asset->unknown1B0, 7, 4);
		for (auto i = 0ull; unknown1_b0 && i < 4; i++)
		{
			read_ai_type_unknown_aa0(reader, unknown1_b0[i]);
		}
	}

	void player_sounds_table::read(zone_reader& reader, PlayerSoundsTable* asset)
	{
		for (auto& entry : asset->unknown10)
		{
			read_player_sounds_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown5B8)
		{
			read_player_sounds_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknown5F8)
		{
			read_player_sounds_table_unknown10(reader, entry);
		}
		for (auto& entry : asset->unknownB80)
		{
			read_player_sounds_table_unknown10(reader, entry);
		}
	}

	void player_talent_template::read(zone_reader& reader, PlayerTalentTemplate* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_player_talent_template_unknown18(reader, unknown18[i]);
		}

		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			read_player_talent_template_unknown18(reader, unknown28[i]);
		}
	}

	void spray_or_gesture_item::read(zone_reader& reader, SprayOrGestureItem* asset)
	{
		const auto type = asset->type.value & 0x7FFFFFFFFFFFFFFF;
		if (type == SPRAY_OR_GESTURE_TYPE_GESTURE)
		{
			read_spray_or_gesture_item_unknown20(reader, asset->gesture);
		}
		else if (type == SPRAY_OR_GESTURE_TYPE_SPRAY)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, asset->material);
		}
		read_script_bundle_object(reader, asset->unknown40);
	}

	void spray_or_gesture_list::read(zone_reader& reader, SprayOrGestureList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_SPRAYORGESTUREITEM, asset->unknown18, asset->unknown18Count);
	}

	void talent::read(zone_reader& reader, Talent* asset)
	{
		read_script_bundle_object(reader, asset->unknown118);
	}
}
