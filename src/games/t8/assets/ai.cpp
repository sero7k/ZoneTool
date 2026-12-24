#include <std_include.hpp>
#include "ai.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_ai_type_unknown_aa0(zone_reader& reader, AITypeUnknownAA0& value)
		{
			if (const auto unknown0 = reader.read_array(value.unknown0, 7))
			{
				read_script_bundle_object(reader, unknown0->unknown20);
			}
		}

		void read_anim_selector_table_unknown10(zone_reader& reader, AnimSelectorTableUnknown10& value)
		{
			reader.read_array(value.unknown10, 7, value.unknown10Count);

			const auto unknown20 = reader.read_array(value.unknown20, 7, value.unknown20Count);
			for (auto i = 0ull; unknown20 && i < value.unknown20Count; i++)
			{
				reader.read_array(unknown20[i].unknown0, 7, unknown20[i].unknown0Count);
			}
		}

		void read_behavior_state_machine_unknown10_unknown0(zone_reader& reader, BehaviorStateMachineUnknown10Unknown0& value)
		{
			reader.read_array(value.unknown68, 7, value.unknown68Count);
		}
	}

	void aim_table::read(zone_reader& reader, AimTable* asset)
	{

	}

	void ai_type::read(zone_reader& reader, AIType* asset)
	{
		reader.read_string(asset->unknown10);
		for (auto& pointer : asset->unknown38)
		{
			reader.read_asset(ASSET_TYPE_WEAPON, pointer);
		}
		reader.read_asset(ASSET_TYPE_WEAPON, asset->unknown7B8);
		reader.read_asset(ASSET_TYPE_WEAPON, asset->unknown7C0);
		reader.read_asset(ASSET_TYPE_WEAPON, asset->unknown7C8);
		reader.read_asset(ASSET_TYPE_WEAPON, asset->unknown7D0);
		reader.read_asset(ASSET_TYPE_WEAPON, asset->unknown7E0);
		reader.read_asset(ASSET_TYPE_FOOTSTEPTABLE, asset->unknown890);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown8A0);
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->unknown8A8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown920);
		for (auto& pointer : asset->unknownA08)
		{
			reader.read_asset(ASSET_TYPE_CHARACTER, pointer);
		}
		reader.read_asset(ASSET_TYPE_BEHAVIORTREE, asset->unknownA50);
		reader.read_asset(ASSET_TYPE_ANIMSTATEMACHINE, asset->unknownA58);
		reader.read_asset(ASSET_TYPE_ANIMSELECTORTABLE, asset->unknownA60);
		for (auto& pointer : asset->unknownA70)
		{
			reader.read_asset(ASSET_TYPE_ANIMMAPPINGTABLE, pointer);
		}
		reader.read_asset(ASSET_TYPE_AIMTABLE, asset->unknownA88);
		reader.read_asset(ASSET_TYPE_SHOOTTABLE, asset->unknownA90);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknownA98);
		for (auto& entry : asset->unknownAA0)
		{
			read_ai_type_unknown_aa0(reader, entry);
		}
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknownAC8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknownAD0);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknownAF0);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknownDE0);
	}

	void anim_mapping_table::read(zone_reader& reader, AnimMappingTable* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_array(unknown10[i].unknown10, 7, unknown10[i].unknown10Count);
		}
	}

	void anim_selector_table::read(zone_reader& reader, AnimSelectorTable* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			read_anim_selector_table_unknown10(reader, unknown10[i]);
		}
	}

	void anim_state_machine::read(zone_reader& reader, AnimStateMachine* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_array(unknown10[i].unknown18, 3, unknown10[i].unknown18Count);
		}

		const auto unknown20 = reader.read_array(asset->unknown20, 7, asset->unknown20Count);
		for (auto i = 0ull; unknown20 && i < asset->unknown20Count; i++)
		{
			reader.read_array(unknown20[i].unknownC0, 3, unknown20[i].unknownC0Count);
		}

		reader.read_array(asset->unknown30, 7, asset->unknown30Count);
	}

	void behavior_state_machine::read(zone_reader& reader, BehaviorStateMachine* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			read_behavior_state_machine_unknown10_unknown0(reader, unknown10[i]);
		}
	}

	void behavior_tree::read(zone_reader& reader, BehaviorTree* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_array(unknown10[i].unknown20, 3, unknown10[i].unknown20Count);
			reader.read_asset(ASSET_TYPE_BEHAVIORSTATEMACHINE, unknown10[i].unknown30);
		}

		reader.read_array(asset->unknown20, 3, asset->unknown20Count);
	}

	void character::read(zone_reader& reader, Character* asset)
	{
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown18);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown20);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown28);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown30);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown38);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown40);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown48);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown50);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown58);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown60);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown68);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown70);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown78);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown80);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown88);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown90);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown98);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownA0);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknownA8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownB0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownB8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownC0);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknownC8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownD0);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknownD8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownE0);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknownE8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownF0);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknownF8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown100);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown108);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown110);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown118);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown120);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown128);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown130);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown138);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown140);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->unknown148);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown150);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown160);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown170);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown180);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown190);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1A0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1B0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1C0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1D0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1E0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown1F0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown200);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown210);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown220);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown230);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown240);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown250);
		reader.read_asset(ASSET_TYPE_RAGDOLL, asset->unknown260);
		reader.read_string(asset->unknown268);
		reader.read_string(asset->unknown270);
	}

	void shoot_table::read(zone_reader& reader, ShootTable* asset)
	{

	}

	void tactical_query::read(zone_reader& reader, TacticalQuery* asset)
	{
		for (auto& pointer : asset->unknown20)
		{
			reader.read_string(pointer);
		}
	}

	void xmodel_alias::read(zone_reader& reader, XModelAlias* asset)
	{
		for (auto& pointer : asset->unknown10)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, pointer);
		}
	}
}
