#include <std_include.hpp>
#include "suit.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void suit_def::walk(Walk walk, SuitDef& asset)
	{
		walk.asset(ASSET_TYPE_CAMERA, asset.cam_helmetCam);
		walk.string(asset.doubleJump_sound.name);
		walk.string(asset.doubleJump_soundPlayer.name);
		walk.string(asset.doubleJump_releaseSound.name);
		walk.string(asset.doubleJump_releaseSoundPlayer.name);
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.animPackage);
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.animPackageL);
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.animPackageR);
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.animPackageRelaxed);
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.animPackageSafe);
		walk.asset(ASSET_TYPE_AI_ASM, asset.asmAsset);
		walk.asset(ASSET_TYPE_AI_ANIM_SET, asset.animsetAsset);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.scriptableDef);
		walk.asset(ASSET_TYPE_RUMBLE, asset.groundPound_activationRumble);
		walk.string(asset.groundPound_activationSound.name);
		walk.string(asset.groundPound_activationSoundPlayer.name);
		walk.asset(ASSET_TYPE_RUMBLE, asset.groundPound_landingRumble);
		walk.string(asset.groundPound_landingSound.name);
		walk.string(asset.groundPound_landingSoundPlayer.name);
		walk.asset(ASSET_TYPE_RUMBLE, asset.landing_rumbleLowHeight);
		walk.asset(ASSET_TYPE_RUMBLE, asset.landing_rumbleMediumHeight);
		walk.asset(ASSET_TYPE_RUMBLE, asset.landing_rumbleHighHeight);
		walk.asset(ASSET_TYPE_RUMBLE, asset.landing_rumbleExtremeHeight);
		walk.asset(ASSET_TYPE_RUMBLE, asset.footstep_rumble);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_slide);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_creep_left);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_creep_right);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_walk_left);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_walk_right);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_run_left);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_run_right);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_sprint_left);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.footstepvfx_sprint_right);
		walk.asset(ASSET_TYPE_XMODEL, asset.skydive_parachuteViewModel);
		walk.asset(ASSET_TYPE_XMODEL, asset.skydive_parachuteWorldModel);
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.skydive_freefallCinematicMotion);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallLookHorizForceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallStickHorizForceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallLookHorizDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallStickHorizDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallLookVertDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallStickVertDragIncreaseGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallStickVertDragReductionGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallTurnMultiplierGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_freefallTurnMultiplierPitchGraph);
		walk.string(asset.skydive_freefallAmbientSound.name);
		walk.string(asset.skydive_freefallHighSpeedSound.name);
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.skydive_canopyCinematicMotion);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyLookHorizForceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyStickHorizForceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyLookHorizDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyStickHorizDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyLookVertDragGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyStickVertDragIncreaseGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyStickVertDragReductionGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyTurnMultiplierGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_canopyTurnMultiplierPitchGraph);
		walk.string(asset.skydive_canopyAmbientSound.name);
		walk.string(asset.skydive_canopyHighSpeedSound.name);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_wmAnimFreefallLeftStickXToRollGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_wmAnimFreefallRightStickXToRollGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camFreefallPitchToDistanceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camFreefallPitchToForwardOffsetGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camParachutePitchToDistanceGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camParachutePitchToForwardOffsetGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camParachutePitchToModelPitchForwardOffsetGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camParachutePitchToModelRollSideOffsetGraph);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.skydive_camParachutePitchToModelRollUpOffsetGraph);
		walk.string(asset.nvg_blindSound.name);
	}

	template class walked_asset<suit_def, SuitDef, ASSET_TYPE_SUIT>;
}
