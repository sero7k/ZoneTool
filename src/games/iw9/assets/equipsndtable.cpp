#include <std_include.hpp>
#include "equipsndtable.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk>
		void walk_chances(Walk& walk, EquipmentChanceRattleTypes*& field, const EquipmentSoundTable* asset)
		{
			const auto cloth_types = walk.array(field, asset->numClothTypes, 7);
			if (!cloth_types)
			{
				return;
			}

			for (auto i = 0u; i < asset->numClothTypes; i++)
			{
				const auto rattle_types = walk.array(cloth_types[i].chances, asset->numWeaponRattleTypes, 7);
				if (!rattle_types)
				{
					continue;
				}

				for (auto j = 0u; j < asset->numWeaponRattleTypes; j++)
				{
					walk.array(rattle_types[j].chances, asset->numMoveTypes, 3);
				}
			}
		}
	}

	template <typename Walk>
	void equipment_sound_table::walk(Walk walk, EquipmentSoundTable& asset)
	{

		if (const auto cloth_types = walk.array(asset.clothTypes, asset.numClothTypes, 7))
		{
			for (auto i = 0u; i < asset.numClothTypes; i++)
			{
				walk.string(cloth_types[i].foleyName);
				walk.string(cloth_types[i].footstepName);
			}
		}

		if (const auto rattle_types = walk.array(asset.weaponRattleTypes, asset.numWeaponRattleTypes, 7))
		{
			for (auto i = 0u; i < asset.numWeaponRattleTypes; i++)
			{
				walk.string(rattle_types[i].szName);
			}
		}

		walk_chances(walk, asset.chancesPLR, &asset);
		walk_chances(walk, asset.chancesNPC, &asset);
		walk.array(asset.mvmtClothFootstepSoundSets, asset.numClothTypes, 7);
		walk.array(asset.mvmtClothFootstepCeilingSoundSets, asset.numClothTypes, 7);

		if (const auto foley = walk.array(asset.mvmtClothFoleySoundSets, asset.numClothTypes, 7))
		{
			for (auto i = 0u; i < asset.numClothTypes; i++)
			{
				walk.array(foley[i].soundSetsPre, asset.numMoveTypes, 7);
				walk.array(foley[i].soundSetsPost, asset.numMoveTypes, 7);
			}
		}

		if (const auto rattle = walk.array(asset.mvmtRattleSoundSets, asset.numWeaponRattleTypes, 7))
		{
			for (auto i = 0u; i < asset.numWeaponRattleTypes; i++)
			{
				walk.array(rattle[i].soundSets, asset.numMoveTypes, 7);
			}
		}

		walk.array(asset.mvmtAccentSoundSets.soundSets, asset.numMoveTypes, 7);
		walk.array(asset.mvmtMantleSoundSets, asset.numClothTypes, 7);
		walk.array(asset.mvmtStanceSoundSets, asset.numClothTypes, 7);
		walk.array(asset.meleeAttackVMSoundSets, asset.numClothTypes, 7);
		walk.array(asset.meleeAttackWMSoundSets, asset.numClothTypes, 7);
		walk.array(asset.meleeCharacterSoundSets, asset.numClothTypes, 7);
	}

	template class walked_asset<equipment_sound_table, EquipmentSoundTable, ASSET_TYPE_EQUIPMENT_SND_TABLE>;
}
