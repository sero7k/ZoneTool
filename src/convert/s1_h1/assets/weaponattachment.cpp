#include <std_include.hpp>
#include "../include.hpp"
#include "weaponattachment.hpp"
#include "weapondef.hpp"

#include <h1/assets/weaponattachment.hpp>

namespace zonetool::s1
{
	namespace converter::h1
	{
		namespace weaponattachment
		{
			namespace
			{
#define FIELD_PAIR(__s1__, __h1__) \
	{static_cast<unsigned short>(offsetof(WeaponDef, __s1__)), static_cast<unsigned short>(offsetof(zonetool::h1::WeaponDef, __h1__))}

				const std::unordered_map<unsigned short, unsigned short>& get_field_offsets()
				{
					static const std::unordered_map<unsigned short, unsigned short> field_offsets =
					{
						FIELD_PAIR(name, name),
						FIELD_PAIR(szDisplayName, szDisplayName),
						FIELD_PAIR(szAltWeaponName, szAltWeaponName),
						FIELD_PAIR(gunModel, gunModel),
						FIELD_PAIR(handModel, handModel),
						FIELD_PAIR(persistentArmXModel, persistentArmXModel),
						FIELD_PAIR(lobWorldModelName, lobWorldModelName),
						FIELD_PAIR(szXAnimsRightHanded, szXAnimsRightHanded),
						FIELD_PAIR(szXAnimsLeftHanded, szXAnimsLeftHanded),
						FIELD_PAIR(hideTags, hideTags),
						FIELD_PAIR(attachments, attachments),
						FIELD_PAIR(szXAnims, szXAnims),
						FIELD_PAIR(animOverrides, animOverrides),
						FIELD_PAIR(soundOverrides, soundOverrides),
						FIELD_PAIR(fxOverrides, fxOverrides),
						FIELD_PAIR(reloadOverrides, reloadOverrides),
						FIELD_PAIR(notetrackOverrides, notetrackOverrides),
						FIELD_PAIR(notetrackSoundMapKeys, notetrackSoundMapKeys),
						FIELD_PAIR(notetrackSoundMapValues, notetrackSoundMapValues),
						FIELD_PAIR(notetrackRumbleMapKeys, notetrackRumbleMapKeys),
						FIELD_PAIR(notetrackRumbleMapValues, notetrackRumbleMapValues),
						FIELD_PAIR(notetrackFXMapKeys, notetrackFXMapKeys),
						FIELD_PAIR(notetrackFXMapValues, notetrackFXMapValues),
						FIELD_PAIR(notetrackFXMapTagValues, notetrackFXMapTagValues),
						FIELD_PAIR(szAdsrBaseSetting, szAdsrBaseSetting),
						FIELD_PAIR(viewFlashEffect, viewFlashEffect),
						FIELD_PAIR(viewBodyFlashEffect, viewBodyFlashEffect),
						FIELD_PAIR(worldFlashEffect, worldFlashEffect),
						FIELD_PAIR(viewFlashADSEffect, viewFlashADSEffect),
						FIELD_PAIR(viewBodyFlashADSEffect, viewBodyFlashADSEffect),
						FIELD_PAIR(signatureViewFlashEffect, signatureViewFlashEffect),
						FIELD_PAIR(signatureViewBodyFlashEffect, signatureViewBodyFlashEffect),
						FIELD_PAIR(signatureWorldFlashEffect, signatureWorldFlashEffect),
						FIELD_PAIR(signatureViewFlashADSEffect, signatureViewFlashADSEffect),
						FIELD_PAIR(signatureViewBodyFlashADSEffect, signatureViewBodyFlashADSEffect),
						FIELD_PAIR(meleeHitEffect, meleeHitEffect),
						FIELD_PAIR(meleeMissEffect, meleeMissEffect),
						FIELD_PAIR(pickupSound, pickupSound),
						FIELD_PAIR(pickupSoundPlayer, pickupSoundPlayer),
						FIELD_PAIR(ammoPickupSound, ammoPickupSound),
						FIELD_PAIR(ammoPickupSoundPlayer, ammoPickupSoundPlayer),
						FIELD_PAIR(projectileSound, projectileSound),
						FIELD_PAIR(pullbackSound, pullbackSound),
						FIELD_PAIR(pullbackSoundPlayer, pullbackSoundPlayer),
						FIELD_PAIR(fireSound, fireSound),
						FIELD_PAIR(fireSoundPlayer, fireSoundPlayer),
						FIELD_PAIR(fireSoundPlayerAkimbo, fireSoundPlayerAkimbo),
						FIELD_PAIR(fireMedSound, fireMedSound),
						FIELD_PAIR(fireMedSoundPlayer, fireMedSoundPlayer),
						FIELD_PAIR(fireHighSound, fireHighSound),
						FIELD_PAIR(fireHighSoundPlayer, fireHighSoundPlayer),
						FIELD_PAIR(fireLoopSound, fireLoopSound),
						FIELD_PAIR(fireLoopSoundPlayer, fireLoopSoundPlayer),
						FIELD_PAIR(fireMedLoopSound, fireMedLoopSound),
						FIELD_PAIR(fireMedLoopSoundPlayer, fireMedLoopSoundPlayer),
						FIELD_PAIR(fireHighLoopSound, fireHighLoopSound),
						FIELD_PAIR(fireHighLoopSoundPlayer, fireHighLoopSoundPlayer),
						FIELD_PAIR(fireLoopEndPointSound, fireLoopEndPointSound),
						FIELD_PAIR(fireLoopEndPointSoundPlayer, fireLoopEndPointSoundPlayer),
						FIELD_PAIR(fireStopSound, fireStopSound),
						FIELD_PAIR(fireStopSoundPlayer, fireStopSoundPlayer),
						FIELD_PAIR(fireMedStopSound, fireMedStopSound),
						FIELD_PAIR(fireMedStopSoundPlayer, fireMedStopSoundPlayer),
						FIELD_PAIR(fireHighStopSound, fireHighStopSound),
						FIELD_PAIR(fireHighStopSoundPlayer, fireHighStopSoundPlayer),
						FIELD_PAIR(fireLastSound, fireLastSound),
						FIELD_PAIR(fireLastSoundPlayer, fireLastSoundPlayer),
						FIELD_PAIR(fireFirstSound, fireFirstSound),
						FIELD_PAIR(fireFirstSoundPlayer, fireFirstSoundPlayer),
						FIELD_PAIR(fireCustomSound, fireCustomSound),
						FIELD_PAIR(fireCustomSoundPlayer, fireCustomSoundPlayer),
						FIELD_PAIR(emptyFireSound, emptyFireSound),
						FIELD_PAIR(emptyFireSoundPlayer, emptyFireSoundPlayer),
						FIELD_PAIR(adsRequiredFireSoundPlayer, adsRequiredFireSoundPlayer),
						FIELD_PAIR(meleeSwipeSound, meleeSwipeSound),
						FIELD_PAIR(meleeSwipeSoundPlayer, meleeSwipeSoundPlayer),
						FIELD_PAIR(meleeHitSound, meleeHitSound),
						FIELD_PAIR(meleeHitSoundPlayer, meleeHitSoundPlayer),
						FIELD_PAIR(meleeMissSound, meleeMissSound),
						FIELD_PAIR(meleeMissSoundPlayer, meleeMissSoundPlayer),
						FIELD_PAIR(rechamberSound, rechamberSound),
						FIELD_PAIR(rechamberSoundPlayer, rechamberSoundPlayer),
						FIELD_PAIR(reloadSound, reloadSound),
						FIELD_PAIR(reloadSoundPlayer, reloadSoundPlayer),
						FIELD_PAIR(reloadEmptySound, reloadEmptySound),
						FIELD_PAIR(reloadEmptySoundPlayer, reloadEmptySoundPlayer),
						FIELD_PAIR(reloadStartSound, reloadStartSound),
						FIELD_PAIR(reloadStartSoundPlayer, reloadStartSoundPlayer),
						FIELD_PAIR(reloadEndSound, reloadEndSound),
						FIELD_PAIR(reloadEndSoundPlayer, reloadEndSoundPlayer),
						FIELD_PAIR(detonateSound, detonateSound),
						FIELD_PAIR(detonateSoundPlayer, detonateSoundPlayer),
						FIELD_PAIR(nightVisionWearSound, nightVisionWearSound),
						FIELD_PAIR(nightVisionWearSoundPlayer, nightVisionWearSoundPlayer),
						FIELD_PAIR(nightVisionRemoveSound, nightVisionRemoveSound),
						FIELD_PAIR(nightVisionRemoveSoundPlayer, nightVisionRemoveSoundPlayer),
						FIELD_PAIR(altSwitchSound, altSwitchSound),
						FIELD_PAIR(altSwitchSoundPlayer, altSwitchSoundPlayer),
						FIELD_PAIR(raiseSound, raiseSound),
						FIELD_PAIR(raiseSoundPlayer, raiseSoundPlayer),
						FIELD_PAIR(firstRaiseSound, firstRaiseSound),
						FIELD_PAIR(firstRaiseSoundPlayer, firstRaiseSoundPlayer),
						FIELD_PAIR(putawaySound, putawaySound),
						FIELD_PAIR(putawaySoundPlayer, putawaySoundPlayer),
						FIELD_PAIR(scanSound, scanSound),
						FIELD_PAIR(changeVariableZoomSound, changeVariableZoomSound),
						FIELD_PAIR(adsUpSound, adsUpSound),
						FIELD_PAIR(adsDownSound, adsDownSound),
						FIELD_PAIR(adsCrosshairEnemySound, adsCrosshairEnemySound),
						FIELD_PAIR(bounceSound, bounceSound),
						FIELD_PAIR(rollingSound, rollingSound),
						FIELD_PAIR(viewShellEjectEffect, viewShellEjectEffect),
						FIELD_PAIR(worldShellEjectEffect, worldShellEjectEffect),
						FIELD_PAIR(viewLastShotEjectEffect, viewLastShotEjectEffect),
						FIELD_PAIR(worldLastShotEjectEffect, worldLastShotEjectEffect),
						FIELD_PAIR(viewMagEjectEffect, viewMagEjectEffect),
						FIELD_PAIR(reticleCenter, reticleCenter),
						FIELD_PAIR(reticleSide, reticleSide),
						FIELD_PAIR(worldModel, worldModel),
						FIELD_PAIR(worldClipModel, worldClipModel),
						FIELD_PAIR(rocketModel, rocketModel),
						FIELD_PAIR(knifeModel, knifeModel),
						FIELD_PAIR(worldKnifeModel, worldKnifeModel),
						FIELD_PAIR(hudIcon, hudIcon),
						FIELD_PAIR(pickupIcon, pickupIcon),
						FIELD_PAIR(minimapIconFriendly, minimapIconFriendly),
						FIELD_PAIR(minimapIconEnemy, minimapIconEnemy),
						FIELD_PAIR(minimapIconNeutral, minimapIconNeutral),
						FIELD_PAIR(ammoCounterIcon, ammoCounterIcon),
						FIELD_PAIR(szAmmoName, szAmmoName),
						FIELD_PAIR(szClipName, szClipName),
						FIELD_PAIR(szSharedAmmoCapName, szSharedAmmoCapName),
						FIELD_PAIR(physCollmap, physCollmap),
						FIELD_PAIR(physPreset, physPreset),
						FIELD_PAIR(szUseHintString, szUseHintString),
						FIELD_PAIR(dropHintString, dropHintString),
						FIELD_PAIR(locationDamageMultipliers, locationDamageMultipliers),
						FIELD_PAIR(fireRumble, fireRumble),
						FIELD_PAIR(fireMedRumble, fireMedRumble),
						FIELD_PAIR(fireHighRumble, fireHighRumble),
						FIELD_PAIR(meleeImpactRumble, meleeImpactRumble),
						FIELD_PAIR(tracerType, tracerType),
						FIELD_PAIR(signatureTracerType, signatureTracerType),
						FIELD_PAIR(laserType, laserType),
						FIELD_PAIR(turretOverheatSound, turretOverheatSound),
						FIELD_PAIR(turretOverheatEffect, turretOverheatEffect),
						FIELD_PAIR(turretBarrelSpinRumble, turretBarrelSpinRumble),
						FIELD_PAIR(turretBarrelSpinMaxSnd, turretBarrelSpinMaxSnd),
						FIELD_PAIR(turretBarrelSpinUpSnd[0], turretBarrelSpinUpSnd[0]),
						FIELD_PAIR(turretBarrelSpinUpSnd[1], turretBarrelSpinUpSnd[1]),
						FIELD_PAIR(turretBarrelSpinUpSnd[2], turretBarrelSpinUpSnd[2]),
						FIELD_PAIR(turretBarrelSpinUpSnd[3], turretBarrelSpinUpSnd[3]),
						FIELD_PAIR(turretBarrelSpinDownSnd[0], turretBarrelSpinDownSnd[0]),
						FIELD_PAIR(turretBarrelSpinDownSnd[1], turretBarrelSpinDownSnd[1]),
						FIELD_PAIR(turretBarrelSpinDownSnd[2], turretBarrelSpinDownSnd[2]),
						FIELD_PAIR(turretBarrelSpinDownSnd[3], turretBarrelSpinDownSnd[3]),
						FIELD_PAIR(missileConeSoundAlias, missileConeSoundAlias),
						FIELD_PAIR(missileConeSoundAliasAtBase, missileConeSoundAliasAtBase),
						FIELD_PAIR(stowOffsetModel, stowOffsetModel),
						FIELD_PAIR(turretHydraulicSettings, turretHydraulicSettings),
						FIELD_PAIR(altWeapon, altWeapon),
						FIELD_PAIR(numAttachments, numAttachments),
						FIELD_PAIR(numAnimOverrides, numAnimOverrides),
						FIELD_PAIR(numSoundOverrides, numSoundOverrides),
						FIELD_PAIR(numFXOverrides, numFXOverrides),
						FIELD_PAIR(numReloadStateTimerOverrides, numReloadStateTimerOverrides),
						FIELD_PAIR(numNotetrackOverrides, numNotetrackOverrides),
						FIELD_PAIR(playerAnimType, playerAnimType),
						FIELD_PAIR(weapType, weapType),
						FIELD_PAIR(weapClass, weapClass),
						FIELD_PAIR(penetrateType, penetrateType),
						FIELD_PAIR(penetrateDepth, penetrateDepth),
						FIELD_PAIR(impactType, impactType),
						FIELD_PAIR(inventoryType, inventoryType),
						FIELD_PAIR(fireType, fireType),
						FIELD_PAIR(fireBarrels, fireBarrels),
						FIELD_PAIR(adsFireMode, adsFireMode),
						FIELD_PAIR(burstFireCooldown, burstFireCooldown),
						FIELD_PAIR(greebleType, greebleType),
						FIELD_PAIR(autoReloadType, autoReloadType),
						FIELD_PAIR(autoHolsterType, autoHolsterType),
						FIELD_PAIR(offhandClass, offhandClass),
						FIELD_PAIR(stance, stance),
						FIELD_PAIR(reticleCenterSize, reticleCenterSize),
						FIELD_PAIR(reticleSideSize, reticleSideSize),
						FIELD_PAIR(reticleMinOfs, reticleMinOfs),
						FIELD_PAIR(activeReticleType, activeReticleType),
						FIELD_PAIR(standMove[0], standMove[0]),
						FIELD_PAIR(standMove[1], standMove[1]),
						FIELD_PAIR(standMove[2], standMove[2]),
						FIELD_PAIR(standRot[0], standRot[0]),
						FIELD_PAIR(standRot[1], standRot[1]),
						FIELD_PAIR(standRot[2], standRot[2]),
						FIELD_PAIR(strafeMove[0], strafeMove[0]),
						FIELD_PAIR(strafeMove[1], strafeMove[1]),
						FIELD_PAIR(strafeMove[2], strafeMove[2]),
						FIELD_PAIR(strafeRot[0], strafeRot[0]),
						FIELD_PAIR(strafeRot[1], strafeRot[1]),
						FIELD_PAIR(strafeRot[2], strafeRot[2]),
						FIELD_PAIR(duckedOfs[0], duckedOfs[0]),
						FIELD_PAIR(duckedOfs[1], duckedOfs[1]),
						FIELD_PAIR(duckedOfs[2], duckedOfs[2]),
						FIELD_PAIR(duckedMove[0], duckedMove[0]),
						FIELD_PAIR(duckedMove[1], duckedMove[1]),
						FIELD_PAIR(duckedMove[2], duckedMove[2]),
						FIELD_PAIR(duckedRot[0], duckedRot[0]),
						FIELD_PAIR(duckedRot[1], duckedRot[1]),
						FIELD_PAIR(duckedRot[2], duckedRot[2]),
						FIELD_PAIR(proneOfs[0], proneOfs[0]),
						FIELD_PAIR(proneOfs[1], proneOfs[1]),
						FIELD_PAIR(proneOfs[2], proneOfs[2]),
						FIELD_PAIR(proneMove[0], proneMove[0]),
						FIELD_PAIR(proneMove[1], proneMove[1]),
						FIELD_PAIR(proneMove[2], proneMove[2]),
						FIELD_PAIR(proneRot[0], proneRot[0]),
						FIELD_PAIR(proneRot[1], proneRot[1]),
						FIELD_PAIR(proneRot[2], proneRot[2]),
						FIELD_PAIR(posMoveRate, posMoveRate),
						FIELD_PAIR(posProneMoveRate, posProneMoveRate),
						FIELD_PAIR(standMoveMinSpeed, standMoveMinSpeed),
						FIELD_PAIR(duckedMoveMinSpeed, duckedMoveMinSpeed),
						FIELD_PAIR(proneMoveMinSpeed, proneMoveMinSpeed),
						FIELD_PAIR(posRotRate, posRotRate),
						FIELD_PAIR(posProneRotRate, posProneRotRate),
						FIELD_PAIR(hudIconRatio, hudIconRatio),
						FIELD_PAIR(pickupIconRatio, pickupIconRatio),
						FIELD_PAIR(ammoCounterIconRatio, ammoCounterIconRatio),
						FIELD_PAIR(ammoCounterClip, ammoCounterClip),
						FIELD_PAIR(startAmmo, startAmmo),
						FIELD_PAIR(maxAmmo, maxAmmo),
						FIELD_PAIR(minAmmoReq, minAmmoReq),
						FIELD_PAIR(clipSize, clipSize),
						FIELD_PAIR(shotCount, shotCount),
						FIELD_PAIR(sharedAmmoCapIndex, sharedAmmoCapIndex),
						FIELD_PAIR(sharedAmmoCap, sharedAmmoCap),
						FIELD_PAIR(damage, damage),
						FIELD_PAIR(playerDamage, playerDamage),
						FIELD_PAIR(meleeDamage, meleeDamage),
						FIELD_PAIR(damageType, damageType),
						FIELD_PAIR(stateTimers.fireDelay, stateTimers.fireDelay),
						FIELD_PAIR(stateTimers.meleeDelay, stateTimers.meleeDelay),
						FIELD_PAIR(stateTimers.meleeChargeDelay, stateTimers.meleeChargeDelay),
						FIELD_PAIR(stateTimers.detonateDelay, stateTimers.detonateDelay),
						FIELD_PAIR(stateTimers.fireTime, stateTimers.fireTime),
						FIELD_PAIR(stateTimers.rechamberTime, stateTimers.rechamberTime),
						FIELD_PAIR(stateTimers.rechamberTimeOneHanded, stateTimers.rechamberTimeOneHanded),
						FIELD_PAIR(stateTimers.rechamberBoltTime, stateTimers.rechamberBoltTime),
						FIELD_PAIR(stateTimers.holdFireTime, stateTimers.holdFireTime),
						FIELD_PAIR(stateTimers.grenadePrimeReadyToThrowTime, stateTimers.grenadePrimeReadyToThrowTime),
						FIELD_PAIR(stateTimers.detonateTime, stateTimers.detonateTime),
						FIELD_PAIR(stateTimers.meleeTime, stateTimers.meleeTime),
						FIELD_PAIR(stateTimers.meleeChargeTime, stateTimers.meleeChargeTime),
						FIELD_PAIR(stateTimers.reloadTime, stateTimers.reloadTime),
						FIELD_PAIR(stateTimers.reloadShowRocketTime, stateTimers.reloadShowRocketTime),
						FIELD_PAIR(stateTimers.reloadEmptyTime, stateTimers.reloadEmptyTime),
						FIELD_PAIR(stateTimers.reloadAddTime, stateTimers.reloadAddTime),
						FIELD_PAIR(stateTimers.reloadEmptyAddTime, stateTimers.reloadEmptyAddTime),
						FIELD_PAIR(stateTimers.reloadStartTime, stateTimers.reloadStartTime),
						FIELD_PAIR(stateTimers.reloadStartAddTime, stateTimers.reloadStartAddTime),
						FIELD_PAIR(stateTimers.reloadEndTime, stateTimers.reloadEndTime),
						FIELD_PAIR(stateTimers.reloadTimeDualWield, stateTimers.reloadTimeDualWield),
						FIELD_PAIR(stateTimers.reloadAddTimeDualWield, stateTimers.reloadAddTimeDualWield),
						FIELD_PAIR(stateTimers.reloadEmptyDualMag, stateTimers.reloadEmptyDualMag),
						FIELD_PAIR(stateTimers.reloadEmptyAddTimeDualMag, stateTimers.reloadEmptyAddTimeDualMag),
						FIELD_PAIR(stateTimers.speedReloadTime, stateTimers.speedReloadTime),
						FIELD_PAIR(stateTimers.speedReloadAddTime, stateTimers.speedReloadAddTime),
						FIELD_PAIR(stateTimers.dropTime, stateTimers.dropTime),
						FIELD_PAIR(stateTimers.raiseTime, stateTimers.raiseTime),
						FIELD_PAIR(stateTimers.altDropTime, stateTimers.altDropTime),
						FIELD_PAIR(stateTimers.altRaiseTime, stateTimers.altRaiseTime),
						FIELD_PAIR(stateTimers.quickDropTime, stateTimers.quickDropTime),
						FIELD_PAIR(stateTimers.quickRaiseTime, stateTimers.quickRaiseTime),
						FIELD_PAIR(stateTimers.firstRaiseTime, stateTimers.firstRaiseTime),
						FIELD_PAIR(stateTimers.breachRaiseTime, stateTimers.breachRaiseTime),
						FIELD_PAIR(stateTimers.emptyRaiseTime, stateTimers.emptyRaiseTime),
						FIELD_PAIR(stateTimers.emptyDropTime, stateTimers.emptyDropTime),
						FIELD_PAIR(stateTimers.sprintInTime, stateTimers.sprintInTime),
						FIELD_PAIR(stateTimers.sprintLoopTime, stateTimers.sprintLoopTime),
						FIELD_PAIR(stateTimers.sprintOutTime, stateTimers.sprintOutTime),
						FIELD_PAIR(stateTimers.stunnedTimeBegin, stateTimers.stunnedTimeBegin),
						FIELD_PAIR(stateTimers.stunnedTimeLoop, stateTimers.stunnedTimeLoop),
						FIELD_PAIR(stateTimers.stunnedTimeEnd, stateTimers.stunnedTimeEnd),
						FIELD_PAIR(stateTimers.nightVisionWearTime, stateTimers.nightVisionWearTime),
						FIELD_PAIR(stateTimers.nightVisionWearTimeFadeOutEnd, stateTimers.nightVisionWearTimeFadeOutEnd),
						FIELD_PAIR(stateTimers.nightVisionWearTimePowerUp, stateTimers.nightVisionWearTimePowerUp),
						FIELD_PAIR(stateTimers.nightVisionRemoveTime, stateTimers.nightVisionRemoveTime),
						FIELD_PAIR(stateTimers.nightVisionRemoveTimePowerDown, stateTimers.nightVisionRemoveTimePowerDown),
						FIELD_PAIR(stateTimers.nightVisionRemoveTimeFadeInStart, stateTimers.nightVisionRemoveTimeFadeInStart),
						FIELD_PAIR(stateTimers.fuseTime, stateTimers.fuseTime),
						FIELD_PAIR(stateTimers.aiFuseTime, stateTimers.aiFuseTime),
						FIELD_PAIR(stateTimers.missileTime, stateTimers.missileTime),
						FIELD_PAIR(stateTimers.primeTime, stateTimers.primeTime),
						FIELD_PAIR(stateTimers.bHoldFullPrime, stateTimers.bHoldFullPrime),
						FIELD_PAIR(stateTimers.blastFrontTime, stateTimers.blastFrontTime),
						FIELD_PAIR(stateTimers.blastRightTime, stateTimers.blastRightTime),
						FIELD_PAIR(stateTimers.blastBackTime, stateTimers.blastBackTime),
						FIELD_PAIR(stateTimers.blastLeftTime, stateTimers.blastLeftTime),
						FIELD_PAIR(stateTimers.slideInTime, stateTimers.slideInTime),
						FIELD_PAIR(stateTimers.slideLoopTime, stateTimers.slideLoopTime),
						FIELD_PAIR(stateTimers.slideOutTime, stateTimers.slideOutTime),
						FIELD_PAIR(stateTimers.highJumpInTime, stateTimers.highJumpInTime),
						FIELD_PAIR(stateTimers.highJumpDropInTime, stateTimers.highJumpDropInTime),
						FIELD_PAIR(stateTimers.highJumpDropLoopTime, stateTimers.highJumpDropLoopTime),
						FIELD_PAIR(stateTimers.highJumpDropLandTime, stateTimers.highJumpDropLandTime),
						FIELD_PAIR(stateTimers.dodgeTime, stateTimers.dodgeTime),
						FIELD_PAIR(stateTimers.landDipTime, stateTimers.landDipTime),
						FIELD_PAIR(stateTimers.hybridSightInTime, stateTimers.hybridSightInTime),
						FIELD_PAIR(stateTimers.hybridSightOutTime, stateTimers.hybridSightOutTime),
						FIELD_PAIR(stateTimers.offhandSwitchTime, stateTimers.offhandSwitchTime),
						FIELD_PAIR(stateTimers.heatCooldownInTime, stateTimers.heatCooldownInTime),
						FIELD_PAIR(stateTimers.heatCooldownOutTime, stateTimers.heatCooldownOutTime),
						FIELD_PAIR(stateTimers.heatCooldownOutReadyTime, stateTimers.heatCooldownOutReadyTime),
						FIELD_PAIR(stateTimers.overheatOutTime, stateTimers.overheatOutTime),
						FIELD_PAIR(stateTimers.overheatOutReadyTime, stateTimers.overheatOutReadyTime),
						FIELD_PAIR(stateTimers, stateTimers),
						FIELD_PAIR(akimboStateTimers.fireDelay, akimboStateTimers.fireDelay),
						FIELD_PAIR(akimboStateTimers.meleeDelay, akimboStateTimers.meleeDelay),
						FIELD_PAIR(akimboStateTimers.meleeChargeDelay, akimboStateTimers.meleeChargeDelay),
						FIELD_PAIR(akimboStateTimers.detonateDelay, akimboStateTimers.detonateDelay),
						FIELD_PAIR(akimboStateTimers.fireTime, akimboStateTimers.fireTime),
						FIELD_PAIR(akimboStateTimers.rechamberTime, akimboStateTimers.rechamberTime),
						FIELD_PAIR(akimboStateTimers.rechamberTimeOneHanded, akimboStateTimers.rechamberTimeOneHanded),
						FIELD_PAIR(akimboStateTimers.rechamberBoltTime, akimboStateTimers.rechamberBoltTime),
						FIELD_PAIR(akimboStateTimers.holdFireTime, akimboStateTimers.holdFireTime),
						FIELD_PAIR(akimboStateTimers.grenadePrimeReadyToThrowTime, akimboStateTimers.grenadePrimeReadyToThrowTime),
						FIELD_PAIR(akimboStateTimers.detonateTime, akimboStateTimers.detonateTime),
						FIELD_PAIR(akimboStateTimers.meleeTime, akimboStateTimers.meleeTime),
						FIELD_PAIR(akimboStateTimers.meleeChargeTime, akimboStateTimers.meleeChargeTime),
						FIELD_PAIR(akimboStateTimers.reloadTime, akimboStateTimers.reloadTime),
						FIELD_PAIR(akimboStateTimers.reloadShowRocketTime, akimboStateTimers.reloadShowRocketTime),
						FIELD_PAIR(akimboStateTimers.reloadEmptyTime, akimboStateTimers.reloadEmptyTime),
						FIELD_PAIR(akimboStateTimers.reloadAddTime, akimboStateTimers.reloadAddTime),
						FIELD_PAIR(akimboStateTimers.reloadEmptyAddTime, akimboStateTimers.reloadEmptyAddTime),
						FIELD_PAIR(akimboStateTimers.reloadStartTime, akimboStateTimers.reloadStartTime),
						FIELD_PAIR(akimboStateTimers.reloadStartAddTime, akimboStateTimers.reloadStartAddTime),
						FIELD_PAIR(akimboStateTimers.reloadEndTime, akimboStateTimers.reloadEndTime),
						FIELD_PAIR(akimboStateTimers.reloadTimeDualWield, akimboStateTimers.reloadTimeDualWield),
						FIELD_PAIR(akimboStateTimers.reloadAddTimeDualWield, akimboStateTimers.reloadAddTimeDualWield),
						FIELD_PAIR(akimboStateTimers.reloadEmptyDualMag, akimboStateTimers.reloadEmptyDualMag),
						FIELD_PAIR(akimboStateTimers.reloadEmptyAddTimeDualMag, akimboStateTimers.reloadEmptyAddTimeDualMag),
						FIELD_PAIR(akimboStateTimers.speedReloadTime, akimboStateTimers.speedReloadTime),
						FIELD_PAIR(akimboStateTimers.speedReloadAddTime, akimboStateTimers.speedReloadAddTime),
						FIELD_PAIR(akimboStateTimers.dropTime, akimboStateTimers.dropTime),
						FIELD_PAIR(akimboStateTimers.raiseTime, akimboStateTimers.raiseTime),
						FIELD_PAIR(akimboStateTimers.altDropTime, akimboStateTimers.altDropTime),
						FIELD_PAIR(akimboStateTimers.altRaiseTime, akimboStateTimers.altRaiseTime),
						FIELD_PAIR(akimboStateTimers.quickDropTime, akimboStateTimers.quickDropTime),
						FIELD_PAIR(akimboStateTimers.quickRaiseTime, akimboStateTimers.quickRaiseTime),
						FIELD_PAIR(akimboStateTimers.firstRaiseTime, akimboStateTimers.firstRaiseTime),
						FIELD_PAIR(akimboStateTimers.breachRaiseTime, akimboStateTimers.breachRaiseTime),
						FIELD_PAIR(akimboStateTimers.emptyRaiseTime, akimboStateTimers.emptyRaiseTime),
						FIELD_PAIR(akimboStateTimers.emptyDropTime, akimboStateTimers.emptyDropTime),
						FIELD_PAIR(akimboStateTimers.sprintInTime, akimboStateTimers.sprintInTime),
						FIELD_PAIR(akimboStateTimers.sprintLoopTime, akimboStateTimers.sprintLoopTime),
						FIELD_PAIR(akimboStateTimers.sprintOutTime, akimboStateTimers.sprintOutTime),
						FIELD_PAIR(akimboStateTimers.stunnedTimeBegin, akimboStateTimers.stunnedTimeBegin),
						FIELD_PAIR(akimboStateTimers.stunnedTimeLoop, akimboStateTimers.stunnedTimeLoop),
						FIELD_PAIR(akimboStateTimers.stunnedTimeEnd, akimboStateTimers.stunnedTimeEnd),
						FIELD_PAIR(akimboStateTimers.nightVisionWearTime, akimboStateTimers.nightVisionWearTime),
						FIELD_PAIR(akimboStateTimers.nightVisionWearTimeFadeOutEnd, akimboStateTimers.nightVisionWearTimeFadeOutEnd),
						FIELD_PAIR(akimboStateTimers.nightVisionWearTimePowerUp, akimboStateTimers.nightVisionWearTimePowerUp),
						FIELD_PAIR(akimboStateTimers.nightVisionRemoveTime, akimboStateTimers.nightVisionRemoveTime),
						FIELD_PAIR(akimboStateTimers.nightVisionRemoveTimePowerDown, akimboStateTimers.nightVisionRemoveTimePowerDown),
						FIELD_PAIR(akimboStateTimers.nightVisionRemoveTimeFadeInStart, akimboStateTimers.nightVisionRemoveTimeFadeInStart),
						FIELD_PAIR(akimboStateTimers.fuseTime, akimboStateTimers.fuseTime),
						FIELD_PAIR(akimboStateTimers.aiFuseTime, akimboStateTimers.aiFuseTime),
						FIELD_PAIR(akimboStateTimers.missileTime, akimboStateTimers.missileTime),
						FIELD_PAIR(akimboStateTimers.primeTime, akimboStateTimers.primeTime),
						FIELD_PAIR(akimboStateTimers.bHoldFullPrime, akimboStateTimers.bHoldFullPrime),
						FIELD_PAIR(akimboStateTimers.blastFrontTime, akimboStateTimers.blastFrontTime),
						FIELD_PAIR(akimboStateTimers.blastRightTime, akimboStateTimers.blastRightTime),
						FIELD_PAIR(akimboStateTimers.blastBackTime, akimboStateTimers.blastBackTime),
						FIELD_PAIR(akimboStateTimers.blastLeftTime, akimboStateTimers.blastLeftTime),
						FIELD_PAIR(akimboStateTimers.slideInTime, akimboStateTimers.slideInTime),
						FIELD_PAIR(akimboStateTimers.slideLoopTime, akimboStateTimers.slideLoopTime),
						FIELD_PAIR(akimboStateTimers.slideOutTime, akimboStateTimers.slideOutTime),
						FIELD_PAIR(akimboStateTimers.highJumpInTime, akimboStateTimers.highJumpInTime),
						FIELD_PAIR(akimboStateTimers.highJumpDropInTime, akimboStateTimers.highJumpDropInTime),
						FIELD_PAIR(akimboStateTimers.highJumpDropLoopTime, akimboStateTimers.highJumpDropLoopTime),
						FIELD_PAIR(akimboStateTimers.highJumpDropLandTime, akimboStateTimers.highJumpDropLandTime),
						FIELD_PAIR(akimboStateTimers.dodgeTime, akimboStateTimers.dodgeTime),
						FIELD_PAIR(akimboStateTimers.landDipTime, akimboStateTimers.landDipTime),
						FIELD_PAIR(akimboStateTimers.hybridSightInTime, akimboStateTimers.hybridSightInTime),
						FIELD_PAIR(akimboStateTimers.hybridSightOutTime, akimboStateTimers.hybridSightOutTime),
						FIELD_PAIR(akimboStateTimers.offhandSwitchTime, akimboStateTimers.offhandSwitchTime),
						FIELD_PAIR(akimboStateTimers.heatCooldownInTime, akimboStateTimers.heatCooldownInTime),
						FIELD_PAIR(akimboStateTimers.heatCooldownOutTime, akimboStateTimers.heatCooldownOutTime),
						FIELD_PAIR(akimboStateTimers.heatCooldownOutReadyTime, akimboStateTimers.heatCooldownOutReadyTime),
						FIELD_PAIR(akimboStateTimers.overheatOutTime, akimboStateTimers.overheatOutTime),
						FIELD_PAIR(akimboStateTimers.overheatOutReadyTime, akimboStateTimers.overheatOutReadyTime),
						FIELD_PAIR(akimboStateTimers, akimboStateTimers),
						FIELD_PAIR(autoAimRange, autoAimRange),
						FIELD_PAIR(aimAssistRange, aimAssistRange),
						FIELD_PAIR(aimAssistRangeAds, aimAssistRangeAds),
						FIELD_PAIR(aimPadding, aimPadding),
						FIELD_PAIR(enemyCrosshairRange, enemyCrosshairRange),
						FIELD_PAIR(moveSpeedScale, moveSpeedScale),
						FIELD_PAIR(adsMoveSpeedScale, adsMoveSpeedScale),
						FIELD_PAIR(sprintDurationScale, sprintDurationScale),
						FIELD_PAIR(adsZoomFov, adsZoomFov),
						FIELD_PAIR(adsZoomInFrac, adsZoomInFrac),
						FIELD_PAIR(adsZoomOutFrac, adsZoomOutFrac),
						FIELD_PAIR(adsSceneBlur, adsSceneBlurStrength),
						FIELD_PAIR(overlay.shader, overlay.shader),
						FIELD_PAIR(overlay.shaderLowRes, overlay.shaderLowRes),
						FIELD_PAIR(overlay.shaderEMP, overlay.shaderEMP),
						FIELD_PAIR(overlay.shaderEMPLowRes, overlay.shaderEMPLowRes),
						FIELD_PAIR(overlay.reticle, overlay.reticle),
						FIELD_PAIR(overlay.width, overlay.width),
						FIELD_PAIR(overlay.height, overlay.height),
						FIELD_PAIR(overlay.widthSplitscreen, overlay.widthSplitscreen),
						FIELD_PAIR(overlay.heightSplitscreen, overlay.heightSplitscreen),
						FIELD_PAIR(overlay, overlay),
						FIELD_PAIR(overlayInterface, overlayInterface),
						FIELD_PAIR(adsBobFactor, adsBobFactor),
						FIELD_PAIR(adsViewBobMult, adsViewBobMult),
						FIELD_PAIR(hipSpreadStandMin, hipSpreadStandMin),
						FIELD_PAIR(hipSpreadDuckedMin, hipSpreadDuckedMin),
						FIELD_PAIR(hipSpreadProneMin, hipSpreadProneMin),
						FIELD_PAIR(hipSpreadStandMax, hipSpreadStandMax),
						FIELD_PAIR(hipSpreadSprintMax, hipSpreadSprintMax),
						FIELD_PAIR(hipSpreadSlideMax, hipSpreadSlideMax),
						FIELD_PAIR(hipSpreadDuckedMax, hipSpreadDuckedMax),
						FIELD_PAIR(hipSpreadProneMax, hipSpreadProneMax),
						FIELD_PAIR(hipSpreadDecayRate, hipSpreadDecayRate),
						FIELD_PAIR(hipSpreadFireAdd, hipSpreadFireAdd),
						FIELD_PAIR(hipSpreadTurnAdd, hipSpreadTurnAdd),
						FIELD_PAIR(hipSpreadMoveAdd, hipSpreadMoveAdd),
						FIELD_PAIR(hipSpreadDuckedDecay, hipSpreadDuckedDecay),
						FIELD_PAIR(hipSpreadProneDecay, hipSpreadProneDecay),
						FIELD_PAIR(hipReticleSidePos, hipReticleSidePos),
						FIELD_PAIR(adsIdleAmount, adsIdleAmount),
						FIELD_PAIR(hipIdleAmount, hipIdleAmount),
						FIELD_PAIR(adsIdleSpeed, adsIdleSpeed),
						FIELD_PAIR(hipIdleSpeed, hipIdleSpeed),
						FIELD_PAIR(idleCrouchFactor, idleCrouchFactor),
						FIELD_PAIR(idleProneFactor, idleProneFactor),
						FIELD_PAIR(gunMaxPitch, gunMaxPitch),
						FIELD_PAIR(gunMaxYaw, gunMaxYaw),
						FIELD_PAIR(adsIdleLerpStartTime, adsIdleLerpStartTime),
						FIELD_PAIR(adsIdleLerpTime, adsIdleLerpTime),
						FIELD_PAIR(adsTransInTime, adsTransInTime),
						FIELD_PAIR(adsTransInFromSprintTime, adsTransInFromSprintTime),
						FIELD_PAIR(adsTransOutTime, adsTransOutTime),
						FIELD_PAIR(swayMaxAngleSteadyAim, swayMaxAngleSteadyAim),
						FIELD_PAIR(swayMaxAngle, swayMaxAngle),
						FIELD_PAIR(swayLerpSpeed, swayLerpSpeed),
						FIELD_PAIR(swayPitchScale, swayPitchScale),
						FIELD_PAIR(swayYawScale, swayYawScale),
						FIELD_PAIR(swayVertScale, swayVertScale),
						FIELD_PAIR(swayHorizScale, swayHorizScale),
						FIELD_PAIR(swayShellShockScale, swayShellShockScale),
						FIELD_PAIR(adsSwayMaxAngle, adsSwayMaxAngle),
						FIELD_PAIR(adsSwayLerpSpeed, adsSwayLerpSpeed),
						FIELD_PAIR(adsSwayPitchScale, adsSwayPitchScale),
						FIELD_PAIR(adsSwayYawScale, adsSwayYawScale),
						FIELD_PAIR(adsSwayHorizScale, adsSwayHorizScale),
						FIELD_PAIR(adsSwayVertScale, adsSwayVertScale),
						FIELD_PAIR(adsViewErrorMin, adsViewErrorMin),
						FIELD_PAIR(adsViewErrorMax, adsViewErrorMax),
						FIELD_PAIR(adsFireAnimFrac, adsFireAnimFrac),
						FIELD_PAIR(dualWieldViewModelOffset, dualWieldViewModelOffset),
						FIELD_PAIR(scopeDriftDelay, scopeDriftDelay),
						FIELD_PAIR(scopeDriftLerpInTime, scopeDriftLerpInTime),
						FIELD_PAIR(scopeDriftSteadyTime, scopeDriftSteadyTime),
						FIELD_PAIR(scopeDriftLerpOutTime, scopeDriftLerpOutTime),
						FIELD_PAIR(scopeDriftSteadyFactor, scopeDriftSteadyFactor),
						FIELD_PAIR(scopeDriftUnsteadyFactor, scopeDriftUnsteadyFactor),
						FIELD_PAIR(weaponBobVerticalFactor, bobVerticalFactor),
						FIELD_PAIR(weaponBobHorizontalFactor, bobHorizontalFactor),
						FIELD_PAIR(viewBobVerticalFactor, bobViewVerticalFactor),
						FIELD_PAIR(viewBobHorizontalFactor, bobViewHorizontalFactor),
						FIELD_PAIR(stationaryZoomFov, stationaryZoomFov),
						FIELD_PAIR(stationaryZoomDelayTime, stationaryZoomDelay),
						FIELD_PAIR(stationaryZoomLerpInTime, stationaryZoomLerpInTime),
						FIELD_PAIR(stationaryZoomLerpOutTime, stationaryZoomLerpOutTime),
						FIELD_PAIR(adsDofStart, adsDofStart),
						FIELD_PAIR(adsDofEnd, adsDofEnd),
						FIELD_PAIR(killIcon, killIcon),
						FIELD_PAIR(dpadIcon, dpadIcon),
						FIELD_PAIR(hudProximityWarningIcon, hudProximityWarningIcon),
						FIELD_PAIR(killIconRatio, killIconRatio),
						FIELD_PAIR(dpadIconRatio, dpadIconRatio),
						FIELD_PAIR(fireAnimLength, fireAnimLength),
						FIELD_PAIR(fireAnimLengthAkimbo, fireAnimLengthAkimbo),
						FIELD_PAIR(reloadAmmoAdd, reloadAmmoAdd),
						FIELD_PAIR(reloadStartAdd, reloadStartAdd),
						FIELD_PAIR(ammoDropStockMin, ammoDropStockMin),
						FIELD_PAIR(ammoDropStockMax, ammoDropStockMax),
						FIELD_PAIR(ammoDropClipPercentMin, ammoDropClipPercentMin),
						FIELD_PAIR(ammoDropClipPercentMax, ammoDropClipPercentMax),
						FIELD_PAIR(explosionRadius, explosionRadius),
						FIELD_PAIR(explosionRadiusMin, explosionRadiusMin),
						FIELD_PAIR(explosionInnerDamage, explosionInnerDamage),
						FIELD_PAIR(explosionOuterDamage, explosionOuterDamage),
						FIELD_PAIR(damageConeAngle, damageConeAngle),
						FIELD_PAIR(bulletExplDmgMult, bulletExplDmgMult),
						FIELD_PAIR(bulletExplRadiusMult, bulletExplRadiusMult),
						FIELD_PAIR(projectileSpeed, projectileSpeed),
						FIELD_PAIR(projectileSpeedUp, projectileSpeedUp),
						FIELD_PAIR(projectileSpeedForward, projectileSpeedForward),
						FIELD_PAIR(projectileActivateDist, projectileActivateDist),
						FIELD_PAIR(projLifetime, projLifetime),
						FIELD_PAIR(timeToAccelerate, timeToAccelerate),
						FIELD_PAIR(projectileCurvature, projectileCurvature),
						FIELD_PAIR(projectileName, projectileName),
						FIELD_PAIR(projectileModel, projectileModel),
						FIELD_PAIR(projExplosionEffect, projExplosionEffect),
						FIELD_PAIR(projDudEffect, projDudEffect),
						FIELD_PAIR(projExplosionSound, projExplosionSound),
						FIELD_PAIR(projDudSound, projDudSound),
						FIELD_PAIR(projExplosion, projExplosion),
						FIELD_PAIR(stickiness, stickiness),
						FIELD_PAIR(lowAmmoWarningThreshold, lowAmmoWarningThreshold),
						FIELD_PAIR(ricochetChance, ricochetChance),
						FIELD_PAIR(riotShieldHealth, riotShieldHealth),
						FIELD_PAIR(riotShieldDamageMult, riotShieldDamageMult),
						FIELD_PAIR(parallelBounce, parallelBounce),
						FIELD_PAIR(perpendicularBounce, perpendicularBounce),
						FIELD_PAIR(projTrailEffect, projTrailEffect),
						FIELD_PAIR(projBeaconEffect, projBeaconEffect),
						FIELD_PAIR(projectileColor[0], projectileColor[0]),
						FIELD_PAIR(projectileColor[1], projectileColor[1]),
						FIELD_PAIR(projectileColor[2], projectileColor[2]),
						FIELD_PAIR(guidedMissileType, guidedMissileType),
						FIELD_PAIR(maxSteeringAccel, maxSteeringAccel),
						FIELD_PAIR(projIgnitionDelay, projIgnitionDelay),
						FIELD_PAIR(projIgnitionEffect, projIgnitionEffect),
						FIELD_PAIR(projIgnitionSound, projIgnitionSound),
						FIELD_PAIR(adsAimPitch, adsAimPitch),
						FIELD_PAIR(adsCrosshairInFrac, adsCrosshairInFrac),
						FIELD_PAIR(adsCrosshairOutFrac, adsCrosshairOutFrac),
						FIELD_PAIR(adsGunKickReducedKickBullets, adsGunKickReducedKickBullets),
						FIELD_PAIR(adsGunKickReducedKickPercent, adsGunKickReducedKickPercent),
						FIELD_PAIR(adsGunKickPitchMin, adsGunKickPitchMin),
						FIELD_PAIR(adsGunKickPitchMax, adsGunKickPitchMax),
						FIELD_PAIR(adsGunKickYawMin, adsGunKickYawMin),
						FIELD_PAIR(adsGunKickYawMax, adsGunKickYawMax),
						FIELD_PAIR(adsGunKickMagMin, adsGunKickMagMin),
						FIELD_PAIR(adsGunKickAccel, adsGunKickAccel),
						FIELD_PAIR(adsGunKickSpeedMax, adsGunKickSpeedMax),
						FIELD_PAIR(adsGunKickSpeedDecay, adsGunKickSpeedDecay),
						FIELD_PAIR(adsGunKickStaticDecay, adsGunKickStaticDecay),
						FIELD_PAIR(adsViewKickPitchMin, adsViewKickPitchMin),
						FIELD_PAIR(adsViewKickPitchMax, adsViewKickPitchMax),
						FIELD_PAIR(adsViewKickYawMin, adsViewKickYawMin),
						FIELD_PAIR(adsViewKickYawMax, adsViewKickYawMax),
						FIELD_PAIR(adsViewKickMagMin, adsViewKickMagMin),
						FIELD_PAIR(adsViewKickCenterSpeed, adsViewKickCenterSpeed),
						FIELD_PAIR(adsViewScatterMin, adsViewScatterMin),
						FIELD_PAIR(adsViewScatterMax, adsViewScatterMax),
						FIELD_PAIR(adsSpread, adsSpread),
						FIELD_PAIR(hipGunKickReducedKickBullets, hipGunKickReducedKickBullets),
						FIELD_PAIR(hipGunKickReducedKickPercent, hipGunKickReducedKickPercent),
						FIELD_PAIR(hipGunKickPitchMin, hipGunKickPitchMin),
						FIELD_PAIR(hipGunKickPitchMax, hipGunKickPitchMax),
						FIELD_PAIR(hipGunKickYawMin, hipGunKickYawMin),
						FIELD_PAIR(hipGunKickYawMax, hipGunKickYawMax),
						FIELD_PAIR(hipGunKickMagMin, hipGunKickMagMin),
						FIELD_PAIR(hipGunKickAccel, hipGunKickAccel),
						FIELD_PAIR(hipGunKickSpeedMax, hipGunKickSpeedMax),
						FIELD_PAIR(hipGunKickSpeedDecay, hipGunKickSpeedDecay),
						FIELD_PAIR(hipGunKickStaticDecay, hipGunKickStaticDecay),
						FIELD_PAIR(hipViewKickPitchMin, hipViewKickPitchMin),
						FIELD_PAIR(hipViewKickPitchMax, hipViewKickPitchMax),
						FIELD_PAIR(hipViewKickYawMin, hipViewKickYawMin),
						FIELD_PAIR(hipViewKickYawMax, hipViewKickYawMax),
						FIELD_PAIR(hipViewKickMagMin, hipViewKickMagMin),
						FIELD_PAIR(hipViewKickCenterSpeed, hipViewKickCenterSpeed),
						FIELD_PAIR(hipViewScatterMin, hipViewScatterMin),
						FIELD_PAIR(hipViewScatterMax, hipViewScatterMax),
						FIELD_PAIR(viewKickScale, viewKickScale),
						FIELD_PAIR(positionReloadTransTime, positionReloadTransTime),
						FIELD_PAIR(fightDist, fightDist),
						FIELD_PAIR(maxDist, maxDist),
						FIELD_PAIR(accuracyGraphName[0], accuracyGraphName[0]),
						FIELD_PAIR(accuracyGraphName[1], accuracyGraphName[1]),
						FIELD_PAIR(accuracyGraphKnots[0], accuracyGraphKnots[0]),
						FIELD_PAIR(accuracyGraphKnots[1], accuracyGraphKnots[1]),
						FIELD_PAIR(originalAccuracyGraphKnots[0], originalAccuracyGraphKnots[0]),
						FIELD_PAIR(originalAccuracyGraphKnots[1], originalAccuracyGraphKnots[1]),
						FIELD_PAIR(accuracyGraphKnotCount[0], accuracyGraphKnotCount[0]),
						FIELD_PAIR(accuracyGraphKnotCount[1], accuracyGraphKnotCount[1]),
						FIELD_PAIR(leftArc, leftArc),
						FIELD_PAIR(rightArc, rightArc),
						FIELD_PAIR(topArc, topArc),
						FIELD_PAIR(bottomArc, bottomArc),
						FIELD_PAIR(accuracy, accuracy),
						FIELD_PAIR(aiSpread, aiSpread),
						FIELD_PAIR(playerSpread, playerSpread),
						FIELD_PAIR(minTurnSpeed[0], minTurnSpeed[0]),
						FIELD_PAIR(minTurnSpeed[1], minTurnSpeed[1]),
						FIELD_PAIR(maxTurnSpeed[0], maxTurnSpeed[0]),
						FIELD_PAIR(maxTurnSpeed[1], maxTurnSpeed[1]),
						FIELD_PAIR(pitchConvergenceTime, pitchConvergenceTime),
						FIELD_PAIR(yawConvergenceTime, yawConvergenceTime),
						FIELD_PAIR(suppressTime, suppressTime),
						FIELD_PAIR(maxRange, maxRange),
						FIELD_PAIR(animHorRotateInc, animHorRotateInc),
						FIELD_PAIR(playerPositionDist, playerPositionDist),
						FIELD_PAIR(useHintStringIndex, useHintStringIndex),
						FIELD_PAIR(dropHintStringIndex, dropHintStringIndex),
						FIELD_PAIR(horizViewJitter, horizViewJitter),
						FIELD_PAIR(vertViewJitter, vertViewJitter),
						FIELD_PAIR(scanSpeed, scanSpeed),
						FIELD_PAIR(scanAccel, scanAccel),
						FIELD_PAIR(scanPauseTime, scanPauseTime),
						FIELD_PAIR(szScript, szScript),
						FIELD_PAIR(minDamage, minDamage),
						FIELD_PAIR(midDamage, midDamage),
						FIELD_PAIR(minPlayerDamage, minPlayerDamage),
						FIELD_PAIR(midPlayerDamage, midPlayerDamage),
						FIELD_PAIR(maxDamageRange, maxDamageRange),
						FIELD_PAIR(minDamageRange, minDamageRange),
						FIELD_PAIR(signatureAmmoInClip, signatureAmmoInClip),
						FIELD_PAIR(signatureDamage, signatureDamage),
						FIELD_PAIR(signatureMidDamage, signatureMidDamage),
						FIELD_PAIR(signatureMinDamage, signatureMinDamage),
						FIELD_PAIR(signatureMaxDamageRange, signatureMaxDamageRange),
						FIELD_PAIR(signatureMinDamageRange, signatureMinDamageRange),
						FIELD_PAIR(destabilizationRateTime, destabilizationRateTime),
						FIELD_PAIR(destabilizationCurvatureMax, destabilizationCurvatureMax),
						FIELD_PAIR(destabilizeDistance, destabilizeDistance),
						FIELD_PAIR(turretADSTime, turretADSTime),
						FIELD_PAIR(turretFov, turretFov),
						FIELD_PAIR(turretFovADS, turretFovADS),
						FIELD_PAIR(turretScopeZoomRate, turretScopeZoomRate),
						FIELD_PAIR(turretScopeZoomMin, turretScopeZoomMin),
						FIELD_PAIR(turretScopeZoomMax, turretScopeZoomMax),
						FIELD_PAIR(overheatUpRate, overheatUpRate),
						FIELD_PAIR(overheatDownRate, overheatDownRate),
						FIELD_PAIR(overheatCooldownRate, overheatCooldownRate),
						FIELD_PAIR(overheatPenalty, overheatPenalty),
						FIELD_PAIR(turretBarrelSpinSpeed, turretBarrelSpinSpeed),
						FIELD_PAIR(turretBarrelSpinUpTime, turretBarrelSpinUpTime),
						FIELD_PAIR(turretBarrelSpinDownTime, turretBarrelSpinDownTime),
						FIELD_PAIR(missileConeSoundRadiusAtTop, missileConeSoundRadiusAtTop),
						FIELD_PAIR(missileConeSoundRadiusAtBase, missileConeSoundRadiusAtBase),
						FIELD_PAIR(missileConeSoundHeight, missileConeSoundHeight),
						FIELD_PAIR(missileConeSoundOriginOffset, missileConeSoundOriginOffset),
						FIELD_PAIR(missileConeSoundVolumescaleAtCore, missileConeSoundVolumescaleAtCore),
						FIELD_PAIR(missileConeSoundVolumescaleAtEdge, missileConeSoundVolumescaleAtEdge),
						FIELD_PAIR(missileConeSoundVolumescaleCoreSize, missileConeSoundVolumescaleCoreSize),
						FIELD_PAIR(missileConeSoundPitchAtTop, missileConeSoundPitchAtTop),
						FIELD_PAIR(missileConeSoundPitchAtBottom, missileConeSoundPitchAtBottom),
						FIELD_PAIR(missileConeSoundPitchTopSize, missileConeSoundPitchTopSize),
						FIELD_PAIR(missileConeSoundPitchBottomSize, missileConeSoundPitchBottomSize),
						FIELD_PAIR(missileConeSoundCrossfadeTopSize, missileConeSoundCrossfadeTopSize),
						FIELD_PAIR(missileConeSoundCrossfadeBottomSize, missileConeSoundCrossfadeBottomSize),
						FIELD_PAIR(aim_automelee_lerp, aim_automelee_lerp),
						FIELD_PAIR(aim_automelee_range, aim_automelee_range),
						FIELD_PAIR(aim_automelee_region_height, aim_automelee_region_height),
						FIELD_PAIR(aim_automelee_region_width, aim_automelee_region_width),
						FIELD_PAIR(player_meleeHeight, player_meleeHeight),
						FIELD_PAIR(player_meleeRange, player_meleeRange),
						FIELD_PAIR(player_meleeWidth, player_meleeWidth),
						FIELD_PAIR(changedFireTime, changedFireTime),
						FIELD_PAIR(changedFireTimeNumBullets, changedFireTimeNumBullets),
						FIELD_PAIR(fireTimeInterpolationType, fireTimeInterpolationType),
						FIELD_PAIR(generateAmmo, generateAmmo),
						FIELD_PAIR(ammoPerShot, ammoPerShot),
						FIELD_PAIR(explodeCount, explodeCount),
						FIELD_PAIR(batteryDischargeRate, batteryDischargeRate),
						FIELD_PAIR(extendedBattery, extendedBattery),
						FIELD_PAIR(stowTag, stowTag),
						FIELD_PAIR(rattleSoundType, rattleSoundType),
						FIELD_PAIR(adsShouldShowCrosshair, adsShouldShowCrosshair),
						FIELD_PAIR(adsCrosshairShouldScale, adsCrosshairShouldScale),
						FIELD_PAIR(turretADSEnabled, turretADSEnabled),
						FIELD_PAIR(knifeAlwaysAttached, knifeAlwaysAttached),
						FIELD_PAIR(meleeOverrideValues, meleeOverrideValues),
						FIELD_PAIR(riotShieldEnableDamage, riotShieldEnableDamage),
						FIELD_PAIR(allowPrimaryWeaponPickup, allowPrimaryWeaponPickup),
						FIELD_PAIR(sharedAmmo, sharedAmmo),
						FIELD_PAIR(lockonSupported, lockonSupported),
						FIELD_PAIR(requireLockonToFire, requireLockonToFire),
						FIELD_PAIR(isAirburstWeapon, isAirburstWeapon),
						FIELD_PAIR(bigExplosion, bigExplosion),
						FIELD_PAIR(noAdsWhenMagEmpty, noAdsWhenMagEmpty),
						FIELD_PAIR(avoidDropCleanup, avoidDropCleanup),
						FIELD_PAIR(inheritsPerks, inheritsPerks),
						FIELD_PAIR(crosshairColorChange, crosshairColorChange),
						FIELD_PAIR(rifleBullet, rifleBullet),
						FIELD_PAIR(armorPiercing, armorPiercing),
						FIELD_PAIR(boltAction, boltAction),
						FIELD_PAIR(aimDownSight, aimDownSight),
						FIELD_PAIR(canHoldBreath, canHoldBreath),
						FIELD_PAIR(meleeOnly, meleeOnly),
						FIELD_PAIR(altMelee, quickMelee),
						FIELD_PAIR(canVariableZoom, canVariableZoom),
						FIELD_PAIR(rechamberWhileAds, rechamberWhileAds),
						FIELD_PAIR(bulletExplosiveDamage, bulletExplosiveDamage),
						FIELD_PAIR(cookOffHold, cookOffHold),
						FIELD_PAIR(useBattery, useBattery),
						FIELD_PAIR(reticleSpin45, reticleSpin45),
						FIELD_PAIR(clipOnly, clipOnly),
						FIELD_PAIR(noAmmoPickup, noAmmoPickup),
						FIELD_PAIR(disableSwitchToWhenEmpty, disableSwitchToWhenEmpty),
						FIELD_PAIR(suppressAmmoReserveDisplay, suppressAmmoReserveDisplay),
						FIELD_PAIR(motionTracker, motionTracker),
						FIELD_PAIR(markableViewmodel, markableViewmodel),
						FIELD_PAIR(noDualWield, noDualWield),
						FIELD_PAIR(flipKillIcon, flipKillIcon),
						FIELD_PAIR(dpadIconShowsAmmo, actionSlotShowAmmo),
						FIELD_PAIR(noPartialReload, noPartialReload),
						FIELD_PAIR(segmentedReload, segmentedReload),
						FIELD_PAIR(multipleReload, multipleReload),
						FIELD_PAIR(blocksProne, blocksProne),
						FIELD_PAIR(silenced, silenced),
						FIELD_PAIR(isRollingGrenade, isRollingGrenade),
						FIELD_PAIR(projExplosionEffectForceNormalUp, projExplosionEffectForceNormalUp),
						FIELD_PAIR(projExplosionEffectInheritParentDirection, projExplosionEffectInheritParentDirection),
						FIELD_PAIR(projImpactExplode, projImpactExplode),
						FIELD_PAIR(projTrajectoryEvents, projTrajectoryEvents),
						FIELD_PAIR(projWhizByEnabled, projWhizByEnabled),
						FIELD_PAIR(stickToPlayers, stickToPlayers),
						FIELD_PAIR(stickToVehicles, stickToVehicles),
						FIELD_PAIR(stickToTurrets, stickToTurrets),
						FIELD_PAIR(thrownSideways, thrownSideways),
						FIELD_PAIR(detonatesOnEmptyThrow, hasDetonatorEmptyThrow),
						FIELD_PAIR(detonatesOnDoubleTap, hasDetonatorDoubleTap),
						FIELD_PAIR(disableFiring, disableFiring),
						FIELD_PAIR(timedDetonation, timedDetonation),
						FIELD_PAIR(noCrumpleMissile, noCrumpleMissile),
						FIELD_PAIR(fuseLitAfterImpact, fuseLitAfterImpact),
						FIELD_PAIR(rotate, rotate),
						FIELD_PAIR(holdButtonToThrow, holdButtonToThrow),
						FIELD_PAIR(freezeMovementWhenFiring, freezeMovementWhenFiring),
						FIELD_PAIR(thermalScope, thermalScope),
						FIELD_PAIR(thermalToggle, thermalToggle),
						FIELD_PAIR(outlineEnemies, outlineEnemies),
						FIELD_PAIR(altModeSameWeapon, altModeSameWeapon),
						FIELD_PAIR(turretBarrelSpinEnabled, turretBarrelSpinEnabled),
						FIELD_PAIR(missileConeSoundEnabled, missileConeSoundEnabled),
						FIELD_PAIR(missileConeSoundPitchshiftEnabled, missileConeSoundPitchshiftEnabled),
						FIELD_PAIR(missileConeSoundCrossfadeEnabled, missileConeSoundCrossfadeEnabled),
						FIELD_PAIR(offhandHoldIsCancelable, offhandHoldIsCancelable),
						FIELD_PAIR(doNotAllowAttachmentsToOverrideSpread, doNotAllowAttachmentsToOverrideSpread),
						FIELD_PAIR(useFastReloadAnims, useFastReloadAnims),
						FIELD_PAIR(useDualMagReloadAnims, dualMagReloadSupported),
						FIELD_PAIR(reloadStopsAlt, reloadStopsAlt),
						FIELD_PAIR(useScopeDrift, useScopeDrift),
						FIELD_PAIR(alwaysShatterGlassOnImpact, alwaysShatterGlassOnImpact),
						FIELD_PAIR(oldWeapon, oldWeapon),
						FIELD_PAIR(raiseToHold, raiseToHold),
						FIELD_PAIR(notifyOnPlayerImpact, notifyOnPlayerImpact),
						FIELD_PAIR(decreasingKick, decreasingKick),
						FIELD_PAIR(counterSilencer, counterSilencer),
						FIELD_PAIR(projSuppressedByEMP, projSuppressedByEMP),
						FIELD_PAIR(projDisabledByEMP, projDisabledByEMP),
						FIELD_PAIR(autosimDisableVariableRate, autosimDisableVariableRate),
						FIELD_PAIR(projPlayTrailEffectForOwnerOnly, projPlayTrailEffectForOwnerOnly),
						FIELD_PAIR(projPlayBeaconEffectForOwnerOnly, projPlayBeaconEffectForOwnerOnly),
						FIELD_PAIR(projKillTrailEffectOnDeath, projKillTrailEffectOnDeath),
						FIELD_PAIR(projKillBeaconEffectOnDeath, projKillBeaconEffectOnDeath),
						FIELD_PAIR(reticleDetonateHide, reticleDetonateHide),
						FIELD_PAIR(cloaked, cloaked),
						FIELD_PAIR(adsHideWeapon, adsHideWeapon),
						FIELD_PAIR(hasTransientModels, hasTransientModels),
						FIELD_PAIR(signatureAmmoAlternate, signatureAmmoAlternate),
						FIELD_PAIR(useScriptCallbackForHit, useScriptCallbackForHit),
						FIELD_PAIR(adsDofPhysicalFstop, adsDofPhysicalFstop),
						FIELD_PAIR(adsDofPhysicalFocusDistance, adsDofPhysicalFocusDistance),
						FIELD_PAIR(autosimSpeedScale, autosimSpeedScale),
						FIELD_PAIR(reactiveMotionRadiusScale, reactiveMotionRadiusScale),
						FIELD_PAIR(reactiveMotionFrequencyScale, reactiveMotionFrequencyScale),
						FIELD_PAIR(reactiveMotionAmplitudeScale, reactiveMotionAmplitudeScale),
						FIELD_PAIR(reactiveMotionFalloff, reactiveMotionFalloff),
						FIELD_PAIR(reactiveMotionLifetime, reactiveMotionLifetime),
					};

					return field_offsets;
				}

#undef FIELD_PAIR

				bool is_string_field(const unsigned char type)
				{
					return type == WAFIELD_TYPE_STRING ||
						type == WAFIELD_TYPE_FX ||
						type == WAFIELD_TYPE_MODEL ||
						type == WAFIELD_TYPE_ANIM ||
						type == WAFIELD_TYPE_MATERIAL ||
						type == WAFIELD_TYPE_SOUND ||
						type == WAFIELD_TYPE_TRACER;
				}

				unsigned char convert_field_code(const unsigned char code)
				{
					switch (code)
					{
					case FIELD_OP_STRING_SET:
						return zonetool::h1::FIELD_OP_STRING_SET;
					case FIELD_OP_STRING_REPLACE:
						return zonetool::h1::FIELD_OP_STRING_REPLACE;
					case FIELD_OP_STRING_APPEND:
						return zonetool::h1::FIELD_OP_STRING_APPEND;
					case FIELD_OP_NUMBER_SET:
						return zonetool::h1::FIELD_OP_NUMBER_SET;
					case FIELD_OP_NUMBER_MULTIPLY:
						return zonetool::h1::FIELD_OP_NUMBER_MULTIPLY;
					default:
						return zonetool::h1::FIELD_OP_COUNT;
					}
				}

				bool convert_field(WeaponAttachment* asset, const WAField& field, zonetool::h1::WAField& h1_field)
				{
					h1_field.index = field.index;
					h1_field.type = field.type;
					h1_field.code = convert_field_code(field.code);

					if (h1_field.code == zonetool::h1::FIELD_OP_COUNT)
					{
						ZONETOOL_WARNING("attachment \"%s\": field code %d does not exist in h1, dropping the field", asset->name, field.code);
						return false;
					}

					if (is_string_field(field.type))
					{
						h1_field.parm.string = field.parm.string;

						if (field.type == WAFIELD_TYPE_ANIM)
						{
							const auto anim = weapondef::convert_anim_index(static_cast<weapAnimFiles_t>(field.index));
							if (anim == zonetool::h1::WEAP_ANIM_INVALID)
							{
								ZONETOOL_WARNING("attachment \"%s\": anim index %d does not exist in h1, dropping the field", asset->name, field.index);
								return false;
							}

							h1_field.index = static_cast<unsigned char>(anim);
						}

						return true;
					}

					if (field.code == FIELD_OP_NUMBER_MULTIPLY)
					{
						h1_field.parm.p_float = field.parm.p_float;
						return true;
					}

					switch (field.type)
					{
					case WAFIELD_TYPE_INT:
						h1_field.parm.p_float = static_cast<float>(field.parm.p_int);
						return true;
					case WAFIELD_TYPE_FLOAT32:
						h1_field.parm.p_float = static_cast<float>(field.parm.p_int) / 1000.0f;
						return true;
					case WAFIELD_TYPE_BOOL:
						h1_field.parm.p_float = field.parm.p_bool ? 1.0f : 0.0f;
						return true;
					case WAFIELD_TYPE_FLOAT:
						h1_field.parm.p_float = field.parm.p_float;
						return true;
					default:
						ZONETOOL_WARNING("attachment \"%s\": field type %d is unknown, dropping the field", asset->name, field.type);
						return false;
					}
				}

				zonetool::h1::WAField make_number_field(const unsigned char type, const float value)
				{
					zonetool::h1::WAField field{};
					field.type = type;
					field.code = zonetool::h1::FIELD_OP_NUMBER_SET;
					field.parm.p_float = value;
					return field;
				}
			}

			const char* convert_name(const char* name, utils::memory::allocator& allocator)
			{
				return allocator.duplicate_string(name + "s1"s);
			}

			zonetool::h1::WeaponAttachment* convert(WeaponAttachment* asset, utils::memory::allocator& allocator)
			{
				auto* h1_asset = allocator.allocate<zonetool::h1::WeaponAttachment>();

				h1_asset->name = convert_name(asset->name, allocator);
				h1_asset->szDisplayName = asset->szDisplayName;
				h1_asset->type = static_cast<zonetool::h1::AttachmentType>(asset->type);
				h1_asset->weaponType = static_cast<zonetool::h1::weapType_t>(asset->weaponType);
				h1_asset->weapClass = static_cast<zonetool::h1::weapClass_t>(asset->weapClass);
				h1_asset->greebleType = static_cast<zonetool::h1::weapGreebleType_t>(asset->greebleType);
				h1_asset->worldModels = reinterpret_cast<zonetool::h1::XModel**>(asset->worldModels);
				h1_asset->viewModels = reinterpret_cast<zonetool::h1::XModel**>(asset->viewModels);
				// s1 has 32 reticle view models, h1 has 64
				h1_asset->reticleViewModels = allocator.allocate_array<zonetool::h1::XModel*>(64);
				for (auto i = 0; asset->reticleViewModels && i < 32; i++)
				{
					h1_asset->reticleViewModels[i] = reinterpret_cast<zonetool::h1::XModel*>(asset->reticleViewModels[i]);
				}
				h1_asset->chargeInfo = reinterpret_cast<zonetool::h1::AttChargeInfo*>(asset->chargeInfo);
				h1_asset->hybridSettings = reinterpret_cast<zonetool::h1::AttHybridSettings*>(asset->hybridSettings);
				h1_asset->loadIndex = asset->loadIndex;
				h1_asset->hideIronSightsWithThisAttachment = asset->hideIronSightsWithThisAttachment;
				h1_asset->showMasterRail = asset->showMasterRail;
				h1_asset->showSideRail = asset->showSideRail;
				h1_asset->shareAmmoWithAlt = asset->shareAmmoWithAlt;
				h1_asset->knifeAlwaysAttached = asset->knifeAlwaysAttached;
				h1_asset->riotShield = asset->riotShield;
				h1_asset->automaticAttachment = asset->automaticAttachment;

				if (asset->useDualFOV)
				{
					ZONETOOL_WARNING("attachment \"%s\": dual fov does not exist in h1, dropping it", asset->name);
				}

				const auto& field_offsets = get_field_offsets();
				std::vector<std::pair<unsigned short, zonetool::h1::WAField>> fields;

				for (auto i = 0; asset->fields && asset->fieldOffsets && i < asset->numFields; i++)
				{
					const auto offset = field_offsets.find(asset->fieldOffsets[i]);
					if (offset == field_offsets.end())
					{
						ZONETOOL_WARNING("attachment \"%s\": weapon field at offset %d does not exist in h1, dropping it", asset->name, asset->fieldOffsets[i]);
						continue;
					}

					zonetool::h1::WAField h1_field{};
					if (convert_field(asset, asset->fields[i], h1_field))
					{
						fields.emplace_back(offset->second, h1_field);
					}
				}

				if (asset->adsSceneBlur)
				{
					fields.emplace_back(static_cast<unsigned short>(offsetof(zonetool::h1::WeaponDef, adsSceneBlur)),
						make_number_field(zonetool::h1::WAFIELD_TYPE_BOOL, 1.0f));
					fields.emplace_back(static_cast<unsigned short>(offsetof(zonetool::h1::WeaponDef, adsSceneBlurStrength)),
						make_number_field(zonetool::h1::WAFIELD_TYPE_FLOAT, asset->adsSceneBlurStrength));
				}

				std::stable_sort(fields.begin(), fields.end(), [](const auto& a, const auto& b)
				{
					if (a.first == b.first)
					{
						return a.second.index < b.second.index;
					}

					return a.first < b.first;
				});

				h1_asset->numFields = static_cast<unsigned int>(fields.size());
				h1_asset->fields = allocator.allocate_array<zonetool::h1::WAField>(fields.size());
				h1_asset->fieldOffsets = allocator.allocate_array<unsigned short>(fields.size());
				for (auto i = 0u; i < fields.size(); i++)
				{
					h1_asset->fieldOffsets[i] = fields[i].first;
					h1_asset->fields[i] = fields[i].second;
				}

				return h1_asset;
			}

			void dump(WeaponAttachment* asset)
			{
				utils::memory::allocator allocator;
				auto* converted_asset = convert(asset, allocator);
				zonetool::h1::weapon_attachment::dump(converted_asset);
			}
		}
	}
}
