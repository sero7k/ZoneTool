#include <std_include.hpp>
#include "vehicle.hpp"

namespace zonetool::iw9
{
	namespace
	{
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
			walk.asset(ASSET_TYPE_CURVE, physics.curve358);
			walk.asset(ASSET_TYPE_CURVE, physics.curve360);
			walk.asset(ASSET_TYPE_CURVE, physics.curve398);
			walk.asset(ASSET_TYPE_CURVE, physics.curve3A0);
			walk.asset(ASSET_TYPE_CURVE, physics.curve3A8);
			walk.asset(ASSET_TYPE_CURVE, physics.curve450);
			walk.asset(ASSET_TYPE_CURVE, physics.curve458);
			walk.asset(ASSET_TYPE_CURVE, physics.curve460);
			walk.asset(ASSET_TYPE_CURVE, physics.curve468);
			walk.asset(ASSET_TYPE_CURVE, physics.curveSlot470.curve);
			walk.asset(ASSET_TYPE_CURVE, physics.curveSlot488.curve);

			for (auto& trick : physics.tricks)
			{
				walk.asset(ASSET_TYPE_VEHICLETRICK, trick);
			}

			walk.array(physics.unknown790, physics.unknown790Count, 3);
			walk.asset(ASSET_TYPE_VFX, physics.unknown828.fx);

			walk.asset(ASSET_TYPE_SKELETONCONSTRAINTS, physics.skeletonConstraints);
			for (auto& constraints : physics.skeletonConstraintsList)
			{
				walk.asset(ASSET_TYPE_SKELETONCONSTRAINTS, constraints);
			}

			walk.string(physics.unknown11E0);
			walk.string(physics.unknown11E8);

			for (auto& footstep : physics.footsteps)
			{
				walk.asset(ASSET_TYPE_FOOTSTEP_VFX, footstep.footstep);
			}

			walk_fx_set(walk, physics.fxSet1480);
			walk_fx_set(walk, physics.fxSet14A0);
			walk_fx_set(walk, physics.fxSet14C8);
			walk_fx_set(walk, physics.fxSet14E8);
			walk_fx_set(walk, physics.fxSet1508);
			walk_fx_set(walk, physics.fxSet1528);
			walk_fx_set(walk, physics.fxSet1548);
			walk_fx_set(walk, physics.fxSet1568);
			walk_fx_set(walk, physics.fxSet15A0);
			walk_fx_set(walk, physics.fxSet15C0);
			walk_fx_set(walk, physics.fxSet15E8);
			walk_fx_set(walk, physics.fxSet1608);
			walk.asset(ASSET_TYPE_VFX, physics.fx1638);
		}
	}

	template <typename Walk>
	void vehicle::walk(Walk walk, VehicleDef& asset)
	{

		walk.string(asset.unknown10);
		walk.script_string(asset.unknown24);
		walk.string(asset.unknown70);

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

		walk.array(asset.unknownA0, asset.scriptablePartCount, 3);

		walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, asset.scriptableVariant);
		walk.asset(ASSET_TYPE_CAMERA, asset.cameraB8);
		walk.asset(ASSET_TYPE_CAMERA, asset.cameraC0);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk.asset(ASSET_TYPE_CURVE, asset.curveE0);
		walk.string(asset.unknown170);

		walk_physics(walk, asset.physics);

		walk.asset(ASSET_TYPE_VFX, asset.fx1878);
		walk.asset(ASSET_TYPE_VFX, asset.fx1880);
		walk.string(asset.unknown1A48);
		walk.string(asset.unknown1A50);
		walk.string(asset.unknown1A58);
		walk.string(asset.unknown1A60);

		for (auto& seat : asset.seats)
		{
			walk.string(seat.unknown0);
			walk.asset(ASSET_TYPE_WEAPON, seat.weapon);
			walk.asset(ASSET_TYPE_CAMERA, seat.camera);
		}

		walk.asset(ASSET_TYPE_VFX, asset.fx1BC8);
		walk.asset(ASSET_TYPE_VFX, asset.fx1BD0);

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

		walk.asset(ASSET_TYPE_MATERIAL, asset.material21B8);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material21C0);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material21C8);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material21D0);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material21D8);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material21E0);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank21F8);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank2200);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBank2208);

		walk.array(asset.unknown22F8.unknown40, asset.unknown22F8.unknown40Count, 3);

		walk.string(asset.unknown2470);
		walk.string(asset.unknown2478);
		walk.string(asset.unknown2480);
		walk.asset(ASSET_TYPE_MOVINGPLATFORM, asset.movingPlatform);

		for (auto& slot : asset.fxSlots)
		{
			walk.asset(ASSET_TYPE_VFX, slot.fx);
		}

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

		for (auto& entry : asset.unknownC8)
		{
			walk.asset(ASSET_TYPE_CURVE, entry.curve);
		}

		walk.asset(ASSET_TYPE_VFX, asset.fx);

	}

	template <typename Walk>
	void skeleton_constraints::walk(Walk walk, SkeletonConstraints& asset)
	{
		walk.array(asset.constraints, asset.constraintCount, 3);
	}

	template class walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>;
	template class walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>;
	template class walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>;
}
