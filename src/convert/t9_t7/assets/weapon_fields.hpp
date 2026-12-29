#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::weapon_fields // T9 has no value for these numbers
{
	inline constexpr std::int32_t zonetool::t7::WeaponDef::* def_ints[] =
	{
		&zonetool::t7::WeaponDef::playerAnimType, &zonetool::t7::WeaponDef::penetrateType, &zonetool::t7::WeaponDef::impactType,
		&zonetool::t7::WeaponDef::reticleCenterSize, &zonetool::t7::WeaponDef::reticleSideSize, &zonetool::t7::WeaponDef::hudIconRatio,
		&zonetool::t7::WeaponDef::ammoCounterIconRatio, &zonetool::t7::WeaponDef::ammoCounterClip,
		&zonetool::t7::WeaponDef::jamFireTime,
		&zonetool::t7::WeaponDef::fireDelay,
		&zonetool::t7::WeaponDef::spinUpTime, &zonetool::t7::WeaponDef::spinDownTime, &zonetool::t7::WeaponDef::introFireTime,
		&zonetool::t7::WeaponDef::introFireLength, &zonetool::t7::WeaponDef::lastFireTime, &zonetool::t7::WeaponDef::holdFireTime,
		&zonetool::t7::WeaponDef::slamTime, &zonetool::t7::WeaponDef::castInTime, &zonetool::t7::WeaponDef::castLoopTime,
		&zonetool::t7::WeaponDef::castOutTime, &zonetool::t7::WeaponDef::castOutHitTime, &zonetool::t7::WeaponDef::castTime,
		&zonetool::t7::WeaponDef::burstFireDelay, &zonetool::t7::WeaponDef::meleeChargeTime,
		&zonetool::t7::WeaponDef::meleeChargeTimeAbove, &zonetool::t7::WeaponDef::meleeQueueMeleeEarlyTime,
		&zonetool::t7::WeaponDef::reloadSpecialComboAddTime, &zonetool::t7::WeaponDef::reloadSpecialComboQuickAddTime,
		&zonetool::t7::WeaponDef::adsAltDropTime, &zonetool::t7::WeaponDef::quickDropTime, &zonetool::t7::WeaponDef::quickRaiseTime,
		&zonetool::t7::WeaponDef::chargeSprintInTime, &zonetool::t7::WeaponDef::chargeSprintLoopTime, &zonetool::t7::WeaponDef::chargeSprintOutTime,

		&zonetool::t7::WeaponDef::sprintCombatTime, &zonetool::t7::WeaponDef::sprintCombatCooldownTime, &zonetool::t7::WeaponDef::wallRunInTime,
		&zonetool::t7::WeaponDef::wallRunLoopTime, &zonetool::t7::WeaponDef::wallRunOutTime, &zonetool::t7::WeaponDef::lowReadyInTime,
		&zonetool::t7::WeaponDef::lowReadyLoopTime, &zonetool::t7::WeaponDef::lowReadyOutTime, &zonetool::t7::WeaponDef::contFireInTime,
		&zonetool::t7::WeaponDef::contFireLoopTime, &zonetool::t7::WeaponDef::contFireOutTime, &zonetool::t7::WeaponDef::crawlInTime,
		&zonetool::t7::WeaponDef::crawlForwardTime, &zonetool::t7::WeaponDef::crawlBackTime, &zonetool::t7::WeaponDef::crawlRightTime,
		&zonetool::t7::WeaponDef::crawlLeftTime, &zonetool::t7::WeaponDef::crawlOutFireTime, &zonetool::t7::WeaponDef::crawlOutTime,

		&zonetool::t7::WeaponDef::leapInTime, &zonetool::t7::WeaponDef::leapLoopTime, &zonetool::t7::WeaponDef::leapCancelTime,
		&zonetool::t7::WeaponDef::leapOutTime, &zonetool::t7::WeaponDef::diveInTime, &zonetool::t7::WeaponDef::diveLoopTime,
		&zonetool::t7::WeaponDef::diveOutTime, &zonetool::t7::WeaponDef::swimFromLandTime, &zonetool::t7::WeaponDef::swimIdleLoopTime,
		&zonetool::t7::WeaponDef::swimCombatInTime, &zonetool::t7::WeaponDef::swimCombatCooldownTime, &zonetool::t7::WeaponDef::swimCombatOutTime,
		&zonetool::t7::WeaponDef::swimMovingInTime, &zonetool::t7::WeaponDef::swimMovingForwardTime, &zonetool::t7::WeaponDef::swimMovingBackwardTime,
		&zonetool::t7::WeaponDef::swimMovingLeftTime, &zonetool::t7::WeaponDef::swimMovingRightTime, &zonetool::t7::WeaponDef::swimMovingOutTime,
		&zonetool::t7::WeaponDef::swimSprintInTime, &zonetool::t7::WeaponDef::swimSprintLoopTime, &zonetool::t7::WeaponDef::swimSprintSurfaceLoopTime,
		&zonetool::t7::WeaponDef::swimSprintOutTime, &zonetool::t7::WeaponDef::swimToLandTime, &zonetool::t7::WeaponDef::swimDropTime,
		&zonetool::t7::WeaponDef::doubleJumpInTime, &zonetool::t7::WeaponDef::doubleJumpLoopTime, &zonetool::t7::WeaponDef::doubleJumpCancelTime,
		&zonetool::t7::WeaponDef::doubleJumpOutTime, &zonetool::t7::WeaponDef::deployTime, &zonetool::t7::WeaponDef::breakdownTime,
		&zonetool::t7::WeaponDef::lockOnRadius, &zonetool::t7::WeaponDef::lockOnMinRange, &zonetool::t7::WeaponDef::lockOnMaxRange,
		&zonetool::t7::WeaponDef::lockOnScreenRadius, &zonetool::t7::WeaponDef::lockOnLostSightPivotTimeout, &zonetool::t7::WeaponDef::chargeShotMaxLevel,
		&zonetool::t7::WeaponDef::chargeShotMaxTime, &zonetool::t7::WeaponDef::chargeShotMinTime, &zonetool::t7::WeaponDef::aimAssistAdsDelay,
		&zonetool::t7::WeaponDef::adsMoveSpeedTransitionTimeIn, &zonetool::t7::WeaponDef::shotsBeforeRechamber, &zonetool::t7::WeaponDef::meleeJukeTime,
		&zonetool::t7::WeaponDef::meleeJukeDecelTime, &zonetool::t7::WeaponDef::burstCount, &zonetool::t7::WeaponDef::killIconRatio,
		&zonetool::t7::WeaponDef::reloadAmmoAdd, &zonetool::t7::WeaponDef::reloadStartAdd, &zonetool::t7::WeaponDef::dropAmmoMin,
		&zonetool::t7::WeaponDef::dropAmmoMax, &zonetool::t7::WeaponDef::dropClipAmmoMin, &zonetool::t7::WeaponDef::dropClipAmmoMax,
		&zonetool::t7::WeaponDef::underwaterExplosionSurfaceFXDepth0, &zonetool::t7::WeaponDef::underwaterExplosionSurfaceFXDepth1,
		&zonetool::t7::WeaponDef::idleSpeedFromFireTransitionTime, &zonetool::t7::WeaponDef::adsReloadTransTime,
		&zonetool::t7::WeaponDef::adsGunKickReducedKickBullets, &zonetool::t7::WeaponDef::camo_invisibility_alert_time,
		&zonetool::t7::WeaponDef::camo_invisibility_flicker_extension_time, &zonetool::t7::WeaponDef::camo_invisibility_radius,
		&zonetool::t7::WeaponDef::camo_invisibility_takedown_response_radius, &zonetool::t7::WeaponDef::camo_invisibility_takedown_reveal_time,
		&zonetool::t7::WeaponDef::gadget_max_hitpoints, &zonetool::t7::WeaponDef::lensTransTimeIn, &zonetool::t7::WeaponDef::lensTransTimeOut,
		&zonetool::t7::WeaponDef::power_flicker_frequency, &zonetool::t7::WeaponDef::power_flicker_threshold,
		&zonetool::t7::WeaponDef::power_recharge_delay, &zonetool::t7::WeaponDef::power_recharge_delay_max,
		&zonetool::t7::WeaponDef::power_usable_threshold, &zonetool::t7::WeaponDef::pulse_share_radius, &zonetool::t7::WeaponDef::pulse_enemy_share_type,
		&zonetool::t7::WeaponDef::pulse_share_type, &zonetool::t7::WeaponDef::pulse_type,
	};

	inline constexpr float zonetool::t7::WeaponDef::* def_floats[] =
	{
		&zonetool::t7::WeaponDef::slamJumpHeight, &zonetool::t7::WeaponDef::slamJumpForwardSpeed, &zonetool::t7::WeaponDef::crackSoundRange,
		&zonetool::t7::WeaponDef::crackSoundAngle, &zonetool::t7::WeaponDef::standMoveF, &zonetool::t7::WeaponDef::standRotP,
		&zonetool::t7::WeaponDef::standRotR, &zonetool::t7::WeaponDef::duckedOfsF, &zonetool::t7::WeaponDef::duckedOfsR,
		&zonetool::t7::WeaponDef::duckedOfsU, &zonetool::t7::WeaponDef::duckedMoveF, &zonetool::t7::WeaponDef::sprintScale,
		&zonetool::t7::WeaponDef::lowReadyOfsF, &zonetool::t7::WeaponDef::lowReadyOfsR, &zonetool::t7::WeaponDef::lowReadyOfsU,
		&zonetool::t7::WeaponDef::lowReadyRotP, &zonetool::t7::WeaponDef::lowReadyRotY, &zonetool::t7::WeaponDef::lowReadyRotR,
		&zonetool::t7::WeaponDef::dtpScale, &zonetool::t7::WeaponDef::mantleOfsF, &zonetool::t7::WeaponDef::mantleOfsR,
		&zonetool::t7::WeaponDef::mantleOfsU, &zonetool::t7::WeaponDef::mantleRotP, &zonetool::t7::WeaponDef::mantleRotR,
		&zonetool::t7::WeaponDef::duckedRotP, &zonetool::t7::WeaponDef::duckedRotR, &zonetool::t7::WeaponDef::proneOfsF,
		&zonetool::t7::WeaponDef::proneOfsR, &zonetool::t7::WeaponDef::proneOfsU, &zonetool::t7::WeaponDef::proneRotY, &zonetool::t7::WeaponDef::proneRotR,
		&zonetool::t7::WeaponDef::strafeMoveR, &zonetool::t7::WeaponDef::strafeRotR, &zonetool::t7::WeaponDef::posMoveRate,
		&zonetool::t7::WeaponDef::posProneMoveRate, &zonetool::t7::WeaponDef::standMoveMinSpeed, &zonetool::t7::WeaponDef::duckedMoveMinSpeed,
		&zonetool::t7::WeaponDef::posRotRate, &zonetool::t7::WeaponDef::posProneRotRate, &zonetool::t7::WeaponDef::standRotMinSpeed,
		&zonetool::t7::WeaponDef::duckedRotMinSpeed, &zonetool::t7::WeaponDef::overheatRate, &zonetool::t7::WeaponDef::cooldownRate,
		&zonetool::t7::WeaponDef::overheatEndVal, &zonetool::t7::WeaponDef::spinRate, &zonetool::t7::WeaponDef::targetTetherHorzAng,
		&zonetool::t7::WeaponDef::targetTetherVertAng, &zonetool::t7::WeaponDef::targetLostHorzAng, &zonetool::t7::WeaponDef::targetLostVertAng,
		&zonetool::t7::WeaponDef::enemyCrosshairRange, &zonetool::t7::WeaponDef::jumpMoveSpeedScale,
		&zonetool::t7::WeaponDef::adsFiringSpeedScale, &zonetool::t7::WeaponDef::sprintFiringSpeedScale, &zonetool::t7::WeaponDef::sprintDurationScale,
		&zonetool::t7::WeaponDef::sprintRestoreDelay, &zonetool::t7::WeaponDef::idleCrouchFactor, &zonetool::t7::WeaponDef::idleProneFactor,
		&zonetool::t7::WeaponDef::swayMaxAngle,
		&zonetool::t7::WeaponDef::swayLerpSpeed, &zonetool::t7::WeaponDef::swayPitchScale, &zonetool::t7::WeaponDef::swayYawScale,
		&zonetool::t7::WeaponDef::swayHorizScale, &zonetool::t7::WeaponDef::swayVertScale, &zonetool::t7::WeaponDef::swayShellShockScale,
		&zonetool::t7::WeaponDef::adsSwayMaxAngle, &zonetool::t7::WeaponDef::adsSwayLerpSpeed, &zonetool::t7::WeaponDef::adsSwayTransitionLerpSpeed,
		&zonetool::t7::WeaponDef::adsSwayPitchScale, &zonetool::t7::WeaponDef::adsSwayYawScale, &zonetool::t7::WeaponDef::meleeChargeRange,
		&zonetool::t7::WeaponDef::meleeJukeSpeed, &zonetool::t7::WeaponDef::weaponRestPitch, &zonetool::t7::WeaponDef::weaponRestYaw,
		&zonetool::t7::WeaponDef::weaponRestRoll, &zonetool::t7::WeaponDef::weaponRestLookingUpPitch, &zonetool::t7::WeaponDef::weaponRestLookingUpYaw,
		&zonetool::t7::WeaponDef::weaponRestLookingUpRoll, &zonetool::t7::WeaponDef::weaponRestLookingDownPitch,
		&zonetool::t7::WeaponDef::weaponRestLookingDownYaw, &zonetool::t7::WeaponDef::weaponSwitchCancelTransitionTime,
		&zonetool::t7::WeaponDef::damageConeAngle, &zonetool::t7::WeaponDef::waterSwellRadius, &zonetool::t7::WeaponDef::waterSwellForceScale,
		&zonetool::t7::WeaponDef::adsIdleAmount, &zonetool::t7::WeaponDef::adsIdleSpeed, &zonetool::t7::WeaponDef::adsOverlayWidth,
		&zonetool::t7::WeaponDef::adsOverlayHeight, &zonetool::t7::WeaponDef::adsBobFactor, &zonetool::t7::WeaponDef::adsViewBobMult,
		&zonetool::t7::WeaponDef::adsAimPitch, &zonetool::t7::WeaponDef::adsCrosshairInFrac, &zonetool::t7::WeaponDef::adsCrosshairOutFrac,
		&zonetool::t7::WeaponDef::adsScopeBlurAmount, &zonetool::t7::WeaponDef::adsScopeBlurStart, &zonetool::t7::WeaponDef::meleeAssassinationStateFOV,
		&zonetool::t7::WeaponDef::adsGunKickReducedKickPercent, &zonetool::t7::WeaponDef::adsGunKickAccel, &zonetool::t7::WeaponDef::adsGunKickSpeedMax,
		&zonetool::t7::WeaponDef::adsGunKickSpeedDecay, &zonetool::t7::WeaponDef::adsGunKickStaticDecay, &zonetool::t7::WeaponDef::adsRecoilReturnRate,
		&zonetool::t7::WeaponDef::adsViewKickCenterDuckedScale, &zonetool::t7::WeaponDef::adsViewKickCenterProneScale, &zonetool::t7::WeaponDef::adsSpread,
		&zonetool::t7::WeaponDef::antiQuickScopeTime, &zonetool::t7::WeaponDef::antiQuickScopeScale,
		&zonetool::t7::WeaponDef::antiQuickScopeSpreadMultiplier, &zonetool::t7::WeaponDef::antiQuickScopeSpreadMax,
		&zonetool::t7::WeaponDef::antiQuickScopeSwayFactor, &zonetool::t7::WeaponDef::hipIdleAmount, &zonetool::t7::WeaponDef::hipIdleSpeed,
		&zonetool::t7::WeaponDef::hipGunKickAccel, &zonetool::t7::WeaponDef::hipGunKickSpeedMax, &zonetool::t7::WeaponDef::hipGunKickSpeedDecay,
		&zonetool::t7::WeaponDef::hipGunKickStaticDecay, &zonetool::t7::WeaponDef::aiSpread, &zonetool::t7::WeaponDef::fightDist,
		&zonetool::t7::WeaponDef::maxDist, &zonetool::t7::WeaponDef::adsDofStart, &zonetool::t7::WeaponDef::adsDofEnd,
		&zonetool::t7::WeaponDef::maxGibDistance, &zonetool::t7::WeaponDef::gibChance, &zonetool::t7::WeaponDef::movementMultiplierStrafe,
		&zonetool::t7::WeaponDef::movementMultiplierWalk, &zonetool::t7::WeaponDef::movementMultiplierRun,
		&zonetool::t7::WeaponDef::movementMultiplierSprint, &zonetool::t7::WeaponDef::movementMultiplierProne,
		&zonetool::t7::WeaponDef::movementMultiplierCrouch, &zonetool::t7::WeaponDef::movementMultiplierSlide,
		&zonetool::t7::WeaponDef::movementMultiplierWallrun, &zonetool::t7::WeaponDef::movementMultiplierDoubleJump,
		&zonetool::t7::WeaponDef::movementMultiplierJump, &zonetool::t7::WeaponDef::movementMultiplierLeap,
		&zonetool::t7::WeaponDef::movementMultiplierSprintBob, &zonetool::t7::WeaponDef::movementMultiplierNonSprintBob,
		&zonetool::t7::WeaponDef::movementMultiplierSwim, &zonetool::t7::WeaponDef::camo_invisibility_flicker_radius_extension,
		&zonetool::t7::WeaponDef::escort_drone_burst_count_max, &zonetool::t7::WeaponDef::escort_drone_burst_count_min,
		&zonetool::t7::WeaponDef::blurOutScale, &zonetool::t7::WeaponDef::lensScaleInitial, &zonetool::t7::WeaponDef::lensScaleFinal,
		&zonetool::t7::WeaponDef::lensMinFocalLength, &zonetool::t7::WeaponDef::lensMaxFocalLength, &zonetool::t7::WeaponDef::power_flicker_chance,
		&zonetool::t7::WeaponDef::power_recharge_rate, &zonetool::t7::WeaponDef::power_replenish_factor, &zonetool::t7::WeaponDef::power_usage_rate,
		&zonetool::t7::WeaponDef::shield_blast_protection_120, &zonetool::t7::WeaponDef::shield_blast_protection_30,
		&zonetool::t7::WeaponDef::shield_blast_protection_60, &zonetool::t7::WeaponDef::shield_reflect_aim_assist_lerp,
		&zonetool::t7::WeaponDef::shield_reflect_damage_multiplier, &zonetool::t7::WeaponDef::speed_max_power_usage_rate,
		&zonetool::t7::WeaponDef::speed_max_power_speed_threshold, &zonetool::t7::WeaponDef::speed_sprint_out_scale,
		&zonetool::t7::WeaponDef::speed_wallrun_out_scale, &zonetool::t7::WeaponDef::flashback_rewindDistance,
	};

	inline constexpr bool zonetool::t7::WeaponDef::* def_bools[] =
	{
		&zonetool::t7::WeaponDef::applySpinPitch, &zonetool::t7::WeaponDef::crosshairColorChange, &zonetool::t7::WeaponDef::rifleBullet,
		&zonetool::t7::WeaponDef::aimDownSight, &zonetool::t7::WeaponDef::rechamberWhileAds, &zonetool::t7::WeaponDef::useAsMelee,
		&zonetool::t7::WeaponDef::isScavengable, &zonetool::t7::WeaponDef::isSniperWeapon, &zonetool::t7::WeaponDef::flipKillIcon,
		&zonetool::t7::WeaponDef::segmentedReload, &zonetool::t7::WeaponDef::holdBreathToSteady, &zonetool::t7::WeaponDef::adsSwayViewInsteadOfGun,
		&zonetool::t7::WeaponDef::adsProneMove, &zonetool::t7::WeaponDef::turnoff_onEmpJammed, &zonetool::t7::WeaponDef::can_activate_whenEmpJammed,
		&zonetool::t7::WeaponDef::wielded_stayOn_onHeldKillstreak, &zonetool::t7::WeaponDef::wielded_stayOn_onOffhandThrow,
	};

	inline constexpr std::int32_t zonetool::t7::WeaponVariantDef::* variant_ints[] =
	{
		&zonetool::t7::WeaponVariantDef::reloadSpecialComboTime, &zonetool::t7::WeaponVariantDef::reloadSpecialComboEmptyTime,
		&zonetool::t7::WeaponVariantDef::reloadSpecialComboQuickTime, &zonetool::t7::WeaponVariantDef::reloadSpecialComboQuickEmptyTime,
		&zonetool::t7::WeaponVariantDef::adsAltRaiseTime, &zonetool::t7::WeaponVariantDef::dpadIconRatio,
	};

	inline constexpr float zonetool::t7::WeaponVariantDef::* variant_floats[] =
	{
		&zonetool::t7::WeaponVariantDef::adsSwayHorizScale,
		&zonetool::t7::WeaponVariantDef::adsSwayVertScale, &zonetool::t7::WeaponVariantDef::adsFlinchScalar,
		&zonetool::t7::WeaponVariantDef::adsFiringFlinchScalar, &zonetool::t7::WeaponVariantDef::adsTurnRateScalar,
		&zonetool::t7::WeaponVariantDef::adsWallRunBobScalar, &zonetool::t7::WeaponVariantDef::adsAdditiveFallScalar,
		&zonetool::t7::WeaponVariantDef::adsAdditiveJumpScalar, &zonetool::t7::WeaponVariantDef::adsAdditiveJumpLandScalar,
		&zonetool::t7::WeaponVariantDef::adsOverlayAlphaScale, &zonetool::t7::WeaponVariantDef::kickAlignedInputScalar,
		&zonetool::t7::WeaponVariantDef::kickOpposedInputScalar,
	};

	inline constexpr bool zonetool::t7::WeaponVariantDef::* variant_bools[] =
	{
		&zonetool::t7::WeaponVariantDef::noAmmoOnDpadIcon, &zonetool::t7::WeaponVariantDef::usingLeftHandProneIK,
	};

	inline constexpr std::int32_t zonetool::t7::WeaponDef::* equipment_ints[] =
	{
		&zonetool::t7::WeaponDef::weaponType, &zonetool::t7::WeaponDef::offhandClass, &zonetool::t7::WeaponDef::offhandSlot,
		&zonetool::t7::WeaponDef::reticleMinOfs, &zonetool::t7::WeaponDef::sharedAmmoCap, &zonetool::t7::WeaponDef::meleeDelay,
		&zonetool::t7::WeaponDef::quickTossTime, &zonetool::t7::WeaponDef::meleeAltTime, &zonetool::t7::WeaponDef::fuseTime,
		&zonetool::t7::WeaponDef::aifuseTime, &zonetool::t7::WeaponDef::projectileSpeed, &zonetool::t7::WeaponDef::projectileSpeedRelativeUp,
		&zonetool::t7::WeaponDef::curveballMaxRadius, &zonetool::t7::WeaponDef::auxiliaryTraceCount,
	};

	inline constexpr float zonetool::t7::WeaponDef::* equipment_floats[] =
	{
		&zonetool::t7::WeaponDef::whizbyRange, &zonetool::t7::WeaponDef::standMoveR, &zonetool::t7::WeaponDef::standMoveU,
		&zonetool::t7::WeaponDef::duckedMoveR, &zonetool::t7::WeaponDef::duckedMoveU, &zonetool::t7::WeaponDef::proneMoveR,
		&zonetool::t7::WeaponDef::proneMoveU, &zonetool::t7::WeaponDef::damageToOwnerScalar, &zonetool::t7::WeaponDef::meleeChargeMinRange,
		&zonetool::t7::WeaponDef::auxiliaryTraceRadius, &zonetool::t7::WeaponDef::vehicleProjectileDamageScalar,
		&zonetool::t7::WeaponDef::vehicleProjectileSplashDamageScalar,
	};

	inline constexpr bool zonetool::t7::WeaponDef::* equipment_bools[] =
	{
		&zonetool::t7::WeaponDef::clipOnly, &zonetool::t7::WeaponDef::canUseUnderWater, &zonetool::t7::WeaponDef::waterMovement,
		&zonetool::t7::WeaponDef::destroyableByTrophySystem, &zonetool::t7::WeaponDef::drawOffhandModelInHand, &zonetool::t7::WeaponDef::ignoresFlakJacket,
		&zonetool::t7::WeaponDef::timedDetonation, &zonetool::t7::WeaponDef::offhandHoldIsCancelable,
	};

	inline constexpr std::int32_t zonetool::t7::WeaponDef::* projectile_ints[] =
	{
		&zonetool::t7::WeaponDef::reticleMinOfs, &zonetool::t7::WeaponDef::detonateDelay, &zonetool::t7::WeaponDef::detonateTime, &zonetool::t7::WeaponDef::meleeAltTime,
		&zonetool::t7::WeaponDef::reloadShowRocketTime, &zonetool::t7::WeaponDef::projectileKickback, &zonetool::t7::WeaponDef::auxiliaryTraceCount,
		&zonetool::t7::WeaponDef::lockOnSpeed, &zonetool::t7::WeaponDef::explosionCameraShakeDuration, &zonetool::t7::WeaponDef::explosionCameraShakeRadius,
		&zonetool::t7::WeaponDef::destabilizeDistance,
	};

	inline constexpr float zonetool::t7::WeaponDef::* projectile_floats[] =
	{
		&zonetool::t7::WeaponDef::whizbyRange, &zonetool::t7::WeaponDef::damageToOwnerScalar, &zonetool::t7::WeaponDef::maxSteeringAccel,
		&zonetool::t7::WeaponDef::explosionCameraShakeScale, &zonetool::t7::WeaponDef::destabilizationRateTime, &zonetool::t7::WeaponDef::destabilizationCurvatureMax,
		&zonetool::t7::WeaponDef::auxiliaryTraceRadius, &zonetool::t7::WeaponDef::waterSwellMaxDepth, &zonetool::t7::WeaponDef::weaponHeadObjectiveHeight,
		&zonetool::t7::WeaponDef::vehicleProjectileDamageScalar, &zonetool::t7::WeaponDef::vehicleProjectileSplashDamageScalar,
	};

	inline constexpr bool zonetool::t7::WeaponDef::* projectile_bools[] =
	{
		&zonetool::t7::WeaponDef::canUseUnderWater, &zonetool::t7::WeaponDef::destroyableByTrophySystem, &zonetool::t7::WeaponDef::skipBattlechatterReload,
		&zonetool::t7::WeaponDef::noPing,
	};

	inline constexpr std::int32_t zonetool::t7::WeaponDef::* melee_ints[] =
	{
		&zonetool::t7::WeaponDef::meleeChargeDelay, &zonetool::t7::WeaponDef::meleeChargeDelayAbove,
	};

	inline constexpr bool zonetool::t7::WeaponDef::* melee_bools[] =
	{
		&zonetool::t7::WeaponDef::unlimitedAmmo, &zonetool::t7::WeaponDef::canUseUnderWater, &zonetool::t7::WeaponDef::suppressAmmoReserveDisplay,
		&zonetool::t7::WeaponDef::noQuickDropWhenEmpty, &zonetool::t7::WeaponDef::skipBattlechatterKill, &zonetool::t7::WeaponDef::disableWeaponRest,
		&zonetool::t7::WeaponDef::meleeServerResponse, &zonetool::t7::WeaponDef::disallowMeleeChargeInAir,
	};

	inline constexpr const char* zonetool::t7::WeaponDef::* def_strings[] = // the engine reads them without a null check
	{
		&zonetool::t7::WeaponDef::modeName, &zonetool::t7::WeaponDef::parentWeaponName, &zonetool::t7::WeaponDef::projectileSound,
		&zonetool::t7::WeaponDef::projectileFireSound, &zonetool::t7::WeaponDef::pullbackSound, &zonetool::t7::WeaponDef::pullbackSoundPlayer,
		&zonetool::t7::WeaponDef::fireSound, &zonetool::t7::WeaponDef::fireSoundPlayer, &zonetool::t7::WeaponDef::fireBurstSound,
		&zonetool::t7::WeaponDef::fireBurstSoundPlayer, &zonetool::t7::WeaponDef::suppressedRapidFireBurstSound,
		&zonetool::t7::WeaponDef::suppressedRapidFireBurstSoundPlayer, &zonetool::t7::WeaponDef::loopFireSound,
		&zonetool::t7::WeaponDef::loopFireSoundPlayer, &zonetool::t7::WeaponDef::loopFireSoundLeft, &zonetool::t7::WeaponDef::loopFireSoundPlayerLeft,
		&zonetool::t7::WeaponDef::loopFireEndSound, &zonetool::t7::WeaponDef::loopFireEndSoundPlayer,
		&zonetool::t7::WeaponDef::suppressedRapidLoopFireSound, &zonetool::t7::WeaponDef::suppressedRapidLoopFireSoundPlayer,
		&zonetool::t7::WeaponDef::startFireSound, &zonetool::t7::WeaponDef::stopFireSound, &zonetool::t7::WeaponDef::killcamStartFireSound,
		&zonetool::t7::WeaponDef::startFireSoundPlayer, &zonetool::t7::WeaponDef::stopFireSoundPlayer,
		&zonetool::t7::WeaponDef::killcamStartFireSoundPlayer, &zonetool::t7::WeaponDef::lastShotSound, &zonetool::t7::WeaponDef::lastShotSoundPlayer,
		&zonetool::t7::WeaponDef::emptyFireSound, &zonetool::t7::WeaponDef::emptyFireSoundPlayer, &zonetool::t7::WeaponDef::crackSound,
		&zonetool::t7::WeaponDef::whizbySound, &zonetool::t7::WeaponDef::holdFireSound, &zonetool::t7::WeaponDef::holdFireSoundPlayer,
		&zonetool::t7::WeaponDef::chargeShotMaxSound, &zonetool::t7::WeaponDef::chargeShotMaxSoundPlayer, &zonetool::t7::WeaponDef::fireDelayStartSound,
		&zonetool::t7::WeaponDef::fireDelayStartSoundPlayer, &zonetool::t7::WeaponDef::rechamberSound, &zonetool::t7::WeaponDef::rechamberSoundPlayer,
		&zonetool::t7::WeaponDef::reloadSound, &zonetool::t7::WeaponDef::reloadSoundPlayer, &zonetool::t7::WeaponDef::reloadEmptySound,
		&zonetool::t7::WeaponDef::reloadEmptySoundPlayer, &zonetool::t7::WeaponDef::reloadStartSound, &zonetool::t7::WeaponDef::reloadStartSoundPlayer,
		&zonetool::t7::WeaponDef::reloadEndSound, &zonetool::t7::WeaponDef::reloadEndSoundPlayer, &zonetool::t7::WeaponDef::rotateLoopSound,
		&zonetool::t7::WeaponDef::rotateLoopSoundPlayer, &zonetool::t7::WeaponDef::rotateStopSound, &zonetool::t7::WeaponDef::rotateStopSoundPlayer,
		&zonetool::t7::WeaponDef::deploySound, &zonetool::t7::WeaponDef::deploySoundPlayer, &zonetool::t7::WeaponDef::finishDeploySound,
		&zonetool::t7::WeaponDef::finishDeploySoundPlayer, &zonetool::t7::WeaponDef::breakdownSound, &zonetool::t7::WeaponDef::breakdownSoundPlayer,
		&zonetool::t7::WeaponDef::finishBreakdownSound, &zonetool::t7::WeaponDef::finishBreakdownSoundPlayer, &zonetool::t7::WeaponDef::detonateSound,
		&zonetool::t7::WeaponDef::detonateSoundPlayer, &zonetool::t7::WeaponDef::overheatSound, &zonetool::t7::WeaponDef::overheatSoundPlayer,
		&zonetool::t7::WeaponDef::adsZoomSound, &zonetool::t7::WeaponDef::adsZoomOutSound, &zonetool::t7::WeaponDef::shellCasing,
		&zonetool::t7::WeaponDef::shellCasingPlayer, &zonetool::t7::WeaponDef::lockOnStartSound, &zonetool::t7::WeaponDef::lockOnFinishSound,
		&zonetool::t7::WeaponDef::lockOnLostSound, &zonetool::t7::WeaponDef::lockOnNeededFireSound, &zonetool::t7::WeaponDef::weaponSwitchCancelSound,
		&zonetool::t7::WeaponDef::standMountedWeapdef, &zonetool::t7::WeaponDef::crouchMountedWeapdef, &zonetool::t7::WeaponDef::proneMountedWeapdef,
		&zonetool::t7::WeaponDef::fireTypeString, &zonetool::t7::WeaponDef::sharedAmmoCapName, &zonetool::t7::WeaponDef::spinLoopSound,
		&zonetool::t7::WeaponDef::spinLoopSoundPlayer, &zonetool::t7::WeaponDef::startSpinSound, &zonetool::t7::WeaponDef::startSpinSoundPlayer,
		&zonetool::t7::WeaponDef::stopSpinSound, &zonetool::t7::WeaponDef::stopSpinSoundPlayer, &zonetool::t7::WeaponDef::reticleWidget,
		&zonetool::t7::WeaponDef::luigiLockOnWidget, &zonetool::t7::WeaponDef::lockonSeekerSearchSound, &zonetool::t7::WeaponDef::lockonSeekerLockedSound,
		&zonetool::t7::WeaponDef::lockonTargetLockedSound, &zonetool::t7::WeaponDef::lockonTargetFiredOnSound, &zonetool::t7::WeaponDef::stackSound,
		&zonetool::t7::WeaponDef::grenadeWeapon, &zonetool::t7::WeaponDef::DualWieldWeapon, &zonetool::t7::WeaponDef::projExplosionSound,
		&zonetool::t7::WeaponDef::projExplosionSoundPlayer, &zonetool::t7::WeaponDef::projSmokeStartSound, &zonetool::t7::WeaponDef::projSmokeLoopSound,
		&zonetool::t7::WeaponDef::projSmokeEndSound, &zonetool::t7::WeaponDef::projDudSound, &zonetool::t7::WeaponDef::mortarShellSound,
		&zonetool::t7::WeaponDef::tankShellSound, &zonetool::t7::WeaponDef::splitWeapon, &zonetool::t7::WeaponDef::projIgnitionSound,
		&zonetool::t7::WeaponDef::projtileRepulsedSound, &zonetool::t7::WeaponDef::aiVsAiAccuracyGraph, &zonetool::t7::WeaponDef::aiVsPlayerAccuracyGraph,
		&zonetool::t7::WeaponDef::useHintString, &zonetool::t7::WeaponDef::dropHintString, &zonetool::t7::WeaponDef::script,
		&zonetool::t7::WeaponDef::throwBackType, &zonetool::t7::WeaponDef::hackerTriggerOriginTag, &zonetool::t7::WeaponDef::spawnInfluencer,
	};
}
