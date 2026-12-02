#include <std_include.hpp>
#include "vehicle.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_data_list(Walk& walk, VehicleDataList& list)
		{
			if (const auto entries = walk.array(list.entries, list.entryCount, 7))
			{
				for (auto i = 0u; i < list.entryCount; i++)
				{
					walk.array(entries[i].unknown0, entries[i].unknown0Count, 3);
					walk.array(entries[i].unknown18, entries[i].unknown18Size, 0);
				}
			}
		}

		template <typename Walk>
		void walk_fx_set(Walk& walk, VehicleFxSet& set)
		{
			for (auto& fx : set.fx)
			{
				walk.asset(ASSET_TYPE_VFX, fx);
			}
		}

		template <typename Walk>
		void walk_physics(Walk& walk, VehiclePhysicsDef& physics)
		{
			walk.asset(ASSET_TYPE_CURVE, physics.curve330);
			walk.asset(ASSET_TYPE_CURVE, physics.curve338);
			walk.asset(ASSET_TYPE_CURVE, physics.curve370);
			walk.asset(ASSET_TYPE_CURVE, physics.curve378);
			walk.asset(ASSET_TYPE_CURVE, physics.curve380);
			walk.asset(ASSET_TYPE_CURVE, physics.curve428);
			walk.asset(ASSET_TYPE_CURVE, physics.curve430);
			walk.asset(ASSET_TYPE_CURVE, physics.curve438);
			walk.asset(ASSET_TYPE_CURVE, physics.curve440);
			walk.asset(ASSET_TYPE_CURVE, physics.curve450);
			walk.asset(ASSET_TYPE_CURVE, physics.curve468);

			for (auto& trick : physics.tricks)
			{
				walk.asset(ASSET_TYPE_VEHICLETRICK, trick);
			}

			walk.array(physics.unknown760, physics.unknown760Count, 3);
			for (auto& list : physics.dataLists)
			{
				walk_data_list(walk, list);
			}

			walk.asset(ASSET_TYPE_VFX, physics.fx8D8);

			walk.asset(ASSET_TYPE_SKELETONCONSTRAINTS, physics.skeletonConstraints);
			for (auto& constraints : physics.skeletonConstraintsList)
			{
				walk.asset(ASSET_TYPE_SKELETONCONSTRAINTS, constraints);
			}

			walk.string(physics.unknown1248);
			walk.string(physics.unknown1250);

			for (auto& footstep : physics.footsteps)
			{
				walk.asset(ASSET_TYPE_FOOTSTEP_VFX, footstep.footstep);
			}

			walk_fx_set(walk, physics.fxSet14E8);
			walk_fx_set(walk, physics.fxSet1508);
			walk_fx_set(walk, physics.fxSet1530);
			walk_fx_set(walk, physics.fxSet1550);
			walk_fx_set(walk, physics.fxSet1570);
			walk_fx_set(walk, physics.fxSet1590);
			walk_fx_set(walk, physics.fxSet15B0);
			walk_fx_set(walk, physics.fxSet15D0);
			walk_fx_set(walk, physics.fxSet1608);
			walk_fx_set(walk, physics.fxSet1628);
			walk_fx_set(walk, physics.fxSet1650);
			walk_fx_set(walk, physics.fxSet1670);
			walk.asset(ASSET_TYPE_VFX, physics.fx16A0);
		}
	}

	template <typename Walk>
	void vehicle::walk(Walk walk, VehicleDef& asset)
	{
		walk.string(asset.unknown10);
		walk.script_string(asset.unknown24);
		walk.string(asset.unknown90);

		if (asset.model.type == 2)
		{
			walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, asset.model.compositeModel);
		}
		else if (asset.model.type == 1)
		{
			walk.asset(ASSET_TYPE_XMODEL, asset.model.model);
		}

		if (const auto parts = walk.array(asset.scriptableParts, asset.scriptablePartCount, 7))
		{
			for (auto i = 0u; i < asset.scriptablePartCount; i++)
			{
				walk.script_string(parts[i].unknown0);
				walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, parts[i].compositeModel);
				walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, parts[i].scriptableVariant);
			}
		}

		walk.array(asset.unknownC0, asset.scriptablePartCount, 3);

		walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, asset.scriptableVariant);
		walk.asset(ASSET_TYPE_CAMERA, asset.cameraD8);
		walk.asset(ASSET_TYPE_CAMERA, asset.cameraE0);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk_data_list(walk, asset.dataList108);
		walk.string(asset.unknown1A0);

		walk_physics(walk, asset.physics);

		walk.asset(ASSET_TYPE_TRIGGEREFFECT, asset.triggerEffect);
		walk_data_list(walk, asset.dataList18E0);
		walk.asset(ASSET_TYPE_VFX, asset.fx1930);
		walk.asset(ASSET_TYPE_VFX, asset.fx1938);
		walk.string(asset.unknown1B10);
		walk.string(asset.unknown1B18);
		walk.string(asset.unknown1B20);
		walk.string(asset.unknown1B28);

		for (auto& seat : asset.seats)
		{
			walk.string(seat.unknown0);
			walk.asset(ASSET_TYPE_WEAPON, seat.weapon);
			walk.asset(ASSET_TYPE_CAMERA, seat.camera);
		}

		walk.asset(ASSET_TYPE_VFX, asset.fx1CA0);
		walk.asset(ASSET_TYPE_VFX, asset.fx1CA8);

		for (auto& group : asset.curveGroups)
		{
			for (auto& entry : group.curves)
			{
				walk.asset(ASSET_TYPE_CURVE, entry.curve);
			}
		}

		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.cinematicMotion);
		for (auto& motion : asset.cinematicMotions)
		{
			walk.asset(ASSET_TYPE_CINEMATIC_MOTION, motion);
		}

		walk.asset(ASSET_TYPE_MATERIAL, asset.material2290);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material2298);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material22A0);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material22A8);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material22B0);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material22B8);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank22D0);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank22D8);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank22E0);

		walk.array(asset.unknown2410, asset.unknown2410Count, 3);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.materialSfxTable);

		walk.string(asset.unknown2540);
		walk.string(asset.unknown2548);
		walk.string(asset.unknown2550);
		walk.asset(ASSET_TYPE_MOVINGPLATFORM, asset.movingPlatform);

		for (auto& slot : asset.fxSlots)
		{
			walk.asset(ASSET_TYPE_VFX, slot.fx);
		}

		walk.asset(ASSET_TYPE_FOLIAGESFXTABLE, asset.foliageSfxTable);
	}

	template <typename Walk>
	void vehicle_trick::walk(Walk walk, VehicleTrick& asset)
	{
		walk.script_string(asset.unknown8);

		const auto set_count = asset.curves.type == 1 ? 3u : asset.curves.type == 0 ? 1u : 0u;
		for (auto i = 0u; i < set_count; i++)
		{
			for (auto& curve : asset.curves.sets[i].curves)
			{
				walk.asset(ASSET_TYPE_XANIMCURVE, curve);
			}
		}

		walk.asset(ASSET_TYPE_VFX, asset.fx);
	}

	template <typename Walk>
	void skeleton_constraints::walk(Walk walk, SkeletonConstraints& asset)
	{
		walk.array(asset.constraints, asset.constraintCount, 3);
	}

	template <typename Walk>
	void trigger_effect::walk(Walk, TriggerEffect&)
	{
	}

	template class walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>;
	template class walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>;
	template class walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>;
	template class walked_asset<trigger_effect, TriggerEffect, ASSET_TYPE_TRIGGEREFFECT>;
}
