#include <std_include.hpp>
#include "vehicle.hpp"
#include "rawfile.hpp"

namespace zonetool::sat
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
		void walk_curves(Walk& walk, VehicleCurves& curves)
		{
			for (auto& group : curves.groups)
			{
				for (auto& entry : group.curves)
				{
					walk.asset(ASSET_TYPE_CURVE, entry.curve);
				}
				walk.asset(ASSET_TYPE_CURVE, group.curve30);
				walk.asset(ASSET_TYPE_VEHLEANOUTANIMCURVESET, group.leanOutCurves);
			}

			walk.asset(ASSET_TYPE_CINEMATIC_MOTION, curves.cinematicMotion);
			for (auto& motion : curves.cinematicMotions)
			{
				walk.asset(ASSET_TYPE_CINEMATIC_MOTION, motion);
			}
		}

		template <typename Walk>
		void walk_parts(Walk& walk, VehicleParts& parts)
		{
			if (const auto entries = walk.shared_array(parts.entries, parts.count, 7))
			{
				for (auto i = 0u; i < parts.count; i++)
				{
					walk.script_string(entries[i].name);
					walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, entries[i].compositeModel);
					walk.asset(ASSET_TYPE_XMODEL, entries[i].model);
					walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, entries[i].scriptableVariant);
					walk.asset(ASSET_TYPE_VEHICLEBLUEPRINT, entries[i].blueprint);
				}
			}

			walk.array(parts.unknown8, parts.count, 3);
			walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, parts.scriptableVariant);
		}

		template <typename Walk>
		void walk_physics(Walk& walk, VehiclePhysicsDef& physics)
		{
			walk.string(physics.unknown8);
			for (auto& curve : physics.curves)
			{
				walk.asset(ASSET_TYPE_CURVE, curve);
			}
			walk.asset(ASSET_TYPE_CURVE, physics.curve60);
			walk.asset(ASSET_TYPE_CURVE, physics.curve78);
		}

		template <typename Walk>
		void walk_handling(Walk& walk, VehicleHandlingDef& handling)
		{
			walk_keyed_curve(walk, handling.curve150);
			walk_keyed_curve(walk, handling.curve170);
			walk_keyed_curve(walk, handling.curve290);
			for (auto& trick : handling.tricks)
			{
				walk.asset(ASSET_TYPE_VEHICLETRICK, trick);
			}
			walk_keyed_curve(walk, handling.curve3D0);
			for (auto& curve : handling.curves428)
			{
				walk_keyed_curve(walk, curve);
			}
			for (auto& curve : handling.curves828)
			{
				walk_keyed_curve(walk, curve);
			}
			for (auto& curve : handling.curves9E8)
			{
				walk_keyed_curve(walk, curve);
			}
		}

		template <typename Walk>
		void walk_seats(Walk& walk, VehicleSeats& seats)
		{
			for (auto& seat : seats.seats)
			{
				walk.string(seat.unknown8);
				walk.asset(ASSET_TYPE_WEAPON, seat.weapon);
				walk.asset(ASSET_TYPE_CAMERA, seat.camera);
				walk.asset(ASSET_TYPE_TURRETSHOOTSTYLE, seat.shootStyle);
			}
		}

		template <typename Walk>
		void walk_effects(Walk& walk, VehicleEffects& effects)
		{
			walk.asset(ASSET_TYPE_VFX, effects.fx0);
			walk.asset(ASSET_TYPE_VFX, effects.fx8);
			walk.string(effects.unknown10);
			walk.string(effects.unknown18);
			for (auto& slot : effects.slots)
			{
				walk.asset(ASSET_TYPE_VFX, slot.fx);
			}

			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, effects.footsteps[0].footstep);
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, effects.footsteps[1].footstep);
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, effects.footsteps[14].footstep);
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, effects.footsteps[15].footstep);
			for (auto i = 2; i < 14; i++)
			{
				walk.asset(ASSET_TYPE_FOOTSTEP_VFX, effects.footsteps[i].footstep);
			}

			for (auto& set : effects.fxSets248)
			{
				walk_fx_set(walk, set);
			}
			for (auto& set : effects.fxSets388)
			{
				walk_fx_set(walk, set);
			}
			for (auto& set : effects.fxSets348)
			{
				walk_fx_set(walk, set);
			}

			walk.asset(ASSET_TYPE_VFX, effects.fx3C8);
			walk.asset(ASSET_TYPE_VFX, effects.fx3D0);
			walk.asset(ASSET_TYPE_VECTORFIELD, effects.vectorField);
			walk_keyed_curve(walk, effects.curve);
		}

		template <typename Walk>
		void walk_sounds(Walk& walk, VehicleSounds& sounds)
		{
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds.soundBank900);
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, sounds.soundBank908);
			if (const auto list = walk.array(sounds.soundBanks, 1, 7))
			{
				if (const auto entries = walk.array(list->entries, list->count, 7))
				{
					for (auto i = 0u; i < list->count; i++)
					{
						walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, entries[i].soundBank);
					}
				}
			}

			walk.asset(ASSET_TYPE_SOUNDBANKPACKAGE, sounds.soundBankPackage);
			walk.asset(ASSET_TYPE_WEATHERPRECIPITATIONSFXPACKAGE, sounds.precipitationSfx990);
			walk.asset(ASSET_TYPE_WEATHERPRECIPITATIONSFXPACKAGE, sounds.precipitationSfx998);
			walk.shared_array(sounds.unknown100, sounds.unknown100Count, 3);
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, sounds.materialSfxTable);
			walk.asset(ASSET_TYPE_FOLIAGEIMPACTFXTABLE, sounds.foliageImpactFxTable);
			walk.string(sounds.unknown8E8);
			walk.string(sounds.unknown8F0);
		}
	}

	template <typename Walk>
	void vehicle::walk(Walk walk, VehicleDef& asset)
	{
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk.script_string(asset.unknown38);
		walk.asset(ASSET_TYPE_SNDFUTZ, asset.sndFutz);
		walk.string(asset.unknown80);
		walk.asset(ASSET_TYPE_TRIGGEREFFECT, asset.triggerEffect);
		for (auto& constraints : asset.skeletonConstraints)
		{
			walk.asset(ASSET_TYPE_SKELETONCONSTRAINTS, constraints);
		}

		walk_curves(walk, asset.curves);

		if (asset.model.type == 2)
		{
			walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, asset.model.compositeModel);
		}
		else if (asset.model.type == 1)
		{
			walk.asset(ASSET_TYPE_XMODEL, asset.model.model);
		}

		walk.asset(ASSET_TYPE_VEHICLETUNABLES, asset.tunables);
		walk.asset(ASSET_TYPE_PHYSICSASSET, asset.physicsAsset);
		walk.asset(ASSET_TYPE_MOVINGPLATFORM, asset.movingPlatform);
		walk_parts(walk, asset.parts);
		walk_physics(walk, asset.physics);
		walk_handling(walk, asset.handling);
		walk_keyed_curve(walk, asset.curve1D90);
		for (auto& camera : asset.cameras)
		{
			walk.asset(ASSET_TYPE_CAMERA, camera);
		}

		walk_seats(walk, asset.seats);
		walk_effects(walk, asset.effects);
		walk_sounds(walk, asset.sounds);
		walk.asset(ASSET_TYPE_VFX, asset.fx3228);
		walk.asset(ASSET_TYPE_VFX, asset.fx3230);

		for (auto& image : asset.icons.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}
		walk.string(asset.icons.unknown38);
		walk.string(asset.icons.unknown48);

		walk.asset(ASSET_TYPE_AIOBSTACLE, asset.aiObstacle);
		walk.array(asset.unknown32B0, asset.unknown32B0Count * 2, 0);
		walk.asset(ASSET_TYPE_VEHICLE, asset.vehicle32C8);
		walk.asset(ASSET_TYPE_VEHICLE, asset.vehicle32D0);
		walk_bundle_data(walk, asset.bundleData);

		walk.asset(ASSET_TYPE_WEAPON, asset.anims.weapon);
		for (auto& anim : asset.anims.anims)
		{
			walk.asset(ASSET_TYPE_XANIMPARTS, anim);
		}
	}

	template <typename Walk>
	void vehicle_tunables::walk(Walk walk, VehicleTunables& asset)
	{
		walk.asset(ASSET_TYPE_VEHICLETUNABLES, asset.unknown8);
		walk.asset(ASSET_TYPE_VEHICLETUNABLES, asset.unknown10);
		walk.asset(ASSET_TYPE_CAMERA, asset.camera);
		walk_keyed_curve(walk, asset.curve58);
		walk_keyed_curve(walk, asset.curve70);
		walk_keyed_curve(walk, asset.curve88);
		walk_keyed_curve(walk, asset.curveC8);
		walk_keyed_curve(walk, asset.curve290);
	}

	template <typename Walk>
	void vehicle_trick::walk(Walk walk, VehicleTrick& asset)
	{
		walk.script_string(asset.unknownD0);

		for (auto& set : asset.curves.sets)
		{
			for (auto& curve : set.curves)
			{
				walk.asset(ASSET_TYPE_XANIMCURVE, curve);
			}
		}

		walk.asset(ASSET_TYPE_CURVE, asset.curve10);
		walk.asset(ASSET_TYPE_CURVE, asset.curve20);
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
	template class walked_asset<vehicle_tunables, VehicleTunables, ASSET_TYPE_VEHICLETUNABLES>;
	template class walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>;
	template class walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>;
	template class walked_asset<trigger_effect, TriggerEffect, ASSET_TYPE_TRIGGEREFFECT>;
}
