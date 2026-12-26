#include <std_include.hpp>
#include "weapon.hpp"
#include "weapon/attachment.hpp"
#include "weapon/camo.hpp"
#include "weapon/impact.hpp"
#include "weapon/parts.hpp"
#include "weapon/reticle.hpp"
#include "weapon/shell.hpp"
#include "weapon/sight_material.hpp"
#include "weapon/thermal.hpp"
#include "weapon/ui_sight.hpp"
#include "weapon/trail.hpp"

#include <h1/assets/weaponattachment.hpp>
#include <h1/assets/weapondef.hpp>
#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::weapon
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		std::vector<const WeaponVariantDef*> weapons;

		std::vector<xmodel::part> find_parts(XModel** models, const char** tags, const float (&offsets)[5][3], const float (&rotations)[5][3])
		{
			std::vector<xmodel::part> parts;
			for (auto i = 0; models && i < attachment::model_slots; i++)
			{
				if (models[i])
				{
					parts.push_back({models[i], tags && tags[i] ? tags[i] : "", {std::to_array(offsets[i]), std::to_array(rotations[i])}, attachment::find_state(models, i)});
				}
			}

			return parts;
		}

		const char* convert_fire_rumble(const char* name)
		{
			const std::string_view rumble = name;
			for (const auto* stock : {"assault_fire", "smg_fire", "sniper_fire", "heavygun_fire", "pistol_fire", "shotgun_fire"})
			{
				if (rumble == stock)
				{
					return stock;
				}
			}

			return rumble == "lmg_fire" ? "heavygun_fire" : rumble == "assault_fire_semi" ? "assault_fire" : "";
		}

		target::weapFireType_t convert_fire_type(const WeaponDef* def)
		{
			switch (def->fireType)
			{
			case WEAPON_FIRETYPE_FULLAUTO:
				return target::WEAPON_FIRETYPE_FULLAUTO;
			case WEAPON_FIRETYPE_SINGLESHOT:
				return target::WEAPON_FIRETYPE_SINGLESHOT;
			case WEAPON_FIRETYPE_AUTOBURSTFIRE:
				ZONETOOL_WARNING("Bursts as long as the trigger is held need the client: H1 fires one burst");
				[[fallthrough]];
			case WEAPON_FIRETYPE_BURSTFIRE:
				switch (def->burstCount)
				{
				case 2: return target::WEAPON_FIRETYPE_BURSTFIRE2;
				case 3: return target::WEAPON_FIRETYPE_BURSTFIRE3;
				case 4: return target::WEAPON_FIRETYPE_BURSTFIRE4;
				case 5: return target::WEAPON_FIRETYPE_BURSTFIRE5;
				case 6:
					ZONETOOL_WARNING("Bursts of 6 shots need the client: H1 fires 5");
					return target::WEAPON_FIRETYPE_BURSTFIRE5;
				default: throw std::runtime_error(std::format("H1 has no burst of {} shots", def->burstCount));
				}
			default:
				throw std::runtime_error(std::format("fire type {} is not supported", static_cast<int>(def->fireType)));
			}
		}

		target::ImpactType convert_impact_type(const ImpactType type)
		{
			switch (type)
			{
			case IMPACT_TYPE_BULLET_SMALL: return target::IMPACT_TYPE_BULLET_SMALL;
			case IMPACT_TYPE_BULLET_LARGE: return target::IMPACT_TYPE_BULLET_LARGE;
			case IMPACT_TYPE_BULLET_AP: return target::IMPACT_TYPE_BULLET_AP;
			case IMPACT_TYPE_BULLET_EXPLODE: return target::IMPACT_TYPE_BULLET_EXPLODE;
			case IMPACT_TYPE_SHOTGUN: return target::IMPACT_TYPE_SHOTGUN;
			case IMPACT_TYPE_GRENADE_BOUNCE: return target::IMPACT_TYPE_GRENADE_BOUNCE;
			case IMPACT_TYPE_GRENADE_EXPLODE:
			case IMPACT_TYPE_RIFLE_GRENADE: return target::IMPACT_TYPE_GRENADE_EXPLODE;
			case IMPACT_TYPE_ROCKET_EXPLODE:
			case IMPACT_TYPE_ROCKET_EXPLODE_XTREME: return target::IMPACT_TYPE_ROCKET_EXPLODE;
			case IMPACT_TYPE_PROJECTILE_DUD: return target::IMPACT_TYPE_PROJECTILE_DUD;
			default: return target::IMPACT_TYPE_NONE;
			}
		}

		void convert_timers(const WeaponVariantDef* asset, target::StateTimers& timers)
		{
			const auto* def = asset->weapDef;
#define COPY(__name__) timers.__name__ = def->__name__;
			COPY(fireDelay);
			COPY(detonateDelay);
			COPY(fireTime);
			COPY(rechamberTime);
			COPY(rechamberBoltTime);
			COPY(holdFireTime);
			COPY(detonateTime);
			COPY(meleeTime);
			COPY(meleeChargeTime);
			COPY(reloadShowRocketTime);
			COPY(reloadAddTime);
			COPY(reloadEmptyAddTime);
			COPY(reloadStartTime);
			COPY(reloadStartAddTime);
			COPY(reloadEndTime);
			COPY(dropTime);
			COPY(raiseTime);
			COPY(altDropTime);
			COPY(quickDropTime);
			COPY(quickRaiseTime);
			COPY(firstRaiseTime);
			COPY(emptyRaiseTime);
			COPY(emptyDropTime);
			COPY(sprintInTime);
			COPY(sprintLoopTime);
			COPY(sprintOutTime);
			COPY(fuseTime);
			COPY(aiFuseTime);
#undef COPY
			if (timers.fireDelay >= timers.fireTime)
			{
				ZONETOOL_WARNING("Weapon \"%s\" charges %d ms before the shot, H1 fires at once", asset->name, timers.fireDelay);
				timers.fireDelay = 0;
			}

			timers.reloadTime = asset->reloadTime;
			timers.reloadEmptyTime = asset->reloadEmptyTime;
			timers.altRaiseTime = asset->altRaiseTime;

			timers.meleeDelay = 130; // stock guns
			timers.meleeChargeDelay = 160;
			timers.rechamberTimeOneHanded = 100;
			timers.reloadTimeDualWield = 2000;
			timers.reloadEmptyDualMag = 2000;
			timers.speedReloadTime = 2000;
			timers.breachRaiseTime = 500;
			timers.stunnedTimeBegin = 500;
			timers.stunnedTimeLoop = 500;
			timers.stunnedTimeEnd = 500;
			timers.blastFrontTime = 1000;
			timers.blastRightTime = 1000;
			timers.blastBackTime = 1000;
			timers.blastLeftTime = 1000;
			timers.slideInTime = 300;
			timers.slideLoopTime = 500;
			timers.slideOutTime = 300;
			timers.highJumpInTime = 600;
			timers.highJumpDropInTime = 100;
			timers.highJumpDropLoopTime = 1000;
			timers.highJumpDropLandTime = 1000;
			timers.dodgeTime = 500;
			timers.landDipTime = 600;
			timers.heatCooldownInTime = 500;
			timers.heatCooldownOutTime = 500;
			timers.heatCooldownOutReadyTime = 500;
			timers.overheatOutTime = 500;
			timers.overheatOutReadyTime = 500;
		}

		void convert_sounds(const WeaponDef* def, const class_values& values, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			const auto gun_shot = find_shot_sounds(def);
			const auto shot = convert_shot_sounds(gun_shot, gun_shot, values);
			result->fireSound = make_sound(shot.world, allocator);
			result->fireSoundPlayer = make_sound(shot.player, allocator);
			const auto last_shot = convert_shot_sounds({def->lastShotSound ? def->lastShotSound : "", def->lastShotSoundPlayer ? def->lastShotSoundPlayer : ""}, gun_shot, values);
			result->fireLastSound = make_sound(last_shot.world, allocator);
			result->fireLastSoundPlayer = make_sound(last_shot.player, allocator);
			const auto decay = convert_shot_sounds({def->loopFireEndSound ? def->loopFireEndSound : "", def->loopFireEndSoundPlayer ? def->loopFireEndSoundPlayer : ""}, gun_shot, values);
			result->fireStopSound = make_sound(decay.world, allocator); // the client plays it, H1 only for beams (1.4 0x1400B0BA0)
			result->fireStopSoundPlayer = make_sound(decay.player, allocator);
			if (def->crackSoundRange > 0.0f)
			{
				result->missileConeSoundAlias = convert_sound(def->crackSound, allocator); // the client plays it in the cone of the shot
				result->missileConeSoundHeight = def->crackSoundRange;
				result->missileConeSoundRadiusAtBase = def->crackSoundRange * std::tan(def->crackSoundAngle * std::numbers::pi_v<float> / 180.0f);
			}
#define CONVERT_SOUND(__name__) result->__name__ = convert_sound(def->__name__, allocator);
			CONVERT_SOUND(emptyFireSound);
			CONVERT_SOUND(emptyFireSoundPlayer);
			CONVERT_SOUND(rechamberSound);
			CONVERT_SOUND(rechamberSoundPlayer);
			CONVERT_SOUND(reloadSound);
			CONVERT_SOUND(reloadSoundPlayer);
			CONVERT_SOUND(reloadEmptySound);
			CONVERT_SOUND(reloadEmptySoundPlayer);
			CONVERT_SOUND(reloadStartSound);
			CONVERT_SOUND(reloadStartSoundPlayer);
			CONVERT_SOUND(reloadEndSound);
			CONVERT_SOUND(reloadEndSoundPlayer);
#undef CONVERT_SOUND
			result->adsUpSound = convert_sound(def->adsZoomSound, allocator);
			result->adsDownSound = convert_sound(def->adsZoomOutSound, allocator);

			const auto stock = [&](const std::string& name) { return make_reference<target::snd_alias_list_t>("sound", name, allocator); };
			result->pickupSound = stock(std::format("wpn_{}_pickup", values.sound_size));
			result->pickupSoundPlayer = stock(std::format("wpn_{}_pickup_plr", values.sound_size));
			result->ammoPickupSound = stock("wpn_ammo_pickup");
			result->ammoPickupSoundPlayer = stock("wpn_ammo_pickup_plr");
			result->meleeSwipeSound = stock(values.melee_sound);
			result->meleeSwipeSoundPlayer = stock(values.melee_sound);
		}

		void convert_effects(const WeaponDef* def, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			result->viewFlashEffect = trail::convert_flash(def->viewFlashEffect, def->tracerType, allocator);
			result->worldFlashEffect = trail::convert_flash(def->worldFlashEffect, def->tracerType, allocator);
			result->viewShellEjectEffect = shell::convert(def->viewShellEjectEffect, def->shellCasingPlayer, allocator);
			result->worldShellEjectEffect = shell::convert(def->worldShellEjectEffect, def->shellCasing, allocator);
			result->viewLastShotEjectEffect = shell::convert(def->viewLastShotEjectEffect, def->shellCasingPlayer, allocator);
			result->worldLastShotEjectEffect = shell::convert(def->worldLastShotEjectEffect, def->shellCasing, allocator);
			result->tracerType = convert_tracer(def->tracerType, allocator);
			convert_tracer(def->enemyTracerType, allocator); // the client finds it by its name
		}

		target::weapProjExposion_t convert_explosion_type(const int type)
		{
			switch (type)
			{
			case 1: return target::WEAPPROJEXP_GRENADE;
			case 2: return target::WEAPPROJEXP_ROCKET;
			default: return target::WEAPPROJEXP_NONE;
			}
		}

		void convert_projectile(const WeaponDef* def, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			if (def->requireLockonToFire)
			{
				throw std::runtime_error("it fires at locked targets only");
			}

			const auto model = [&](const XModel* asset) { return asset ? convert_model(asset, allocator) : nullptr; };
			result->weapType = target::WEAPTYPE_PROJECTILE;
			result->projectileModel = model(def->projectileModel);
			result->rocketModel = model(def->rocketModel);
			result->projExplosion = convert_explosion_type(def->projExplosionType);
			result->explosionRadius = def->explosionRadius;
			result->explosionRadiusMin = def->explosionRadiusMin;
			result->explosionInnerDamage = def->explosionInnerDamage;
			result->explosionOuterDamage = def->explosionOuterDamage;
			result->projectileSpeed = def->projectileSpeed;
			result->projectileSpeedUp = def->projectileSpeedUp;
			result->projectileSpeedForward = def->projectileSpeedForward;
			result->projectileActivateDist = def->projectileActivateDist;
			result->projectileCurvature = def->projectileCurvature;
			result->projIgnitionDelay = def->projIgnitionDelay;
			result->projImpactExplode = def->projImpactExplode;
			result->projExplosionEffectForceNormalUp = def->projExplosionEffectForceNormalUp;
			result->projLifetime = 5.0f; // stock RPG
			result->explodeCount = 1;
			std::ranges::fill(result->projectileColor, 1.0f);
			result->projTrailEffect = convert_effect(def->projTrailEffect, allocator);
			result->projExplosionEffect = convert_effect(def->projExplosionEffect, allocator);
			result->projDudEffect = convert_effect(def->projDudEffect, allocator);
			result->projIgnitionEffect = convert_effect(def->projIgnitionEffect, allocator);
			result->projExplosionSound = convert_sound(def->projExplosionSound, allocator);
			result->projDudSound = convert_sound(def->projDudSound, allocator);
			result->projIgnitionSound = convert_sound(def->projIgnitionSound, allocator);
			result->projectileSound = convert_sound(def->projectileSound, allocator);
		}

		void convert_notetracks(const char* name, const std::vector<std::string>& sounds, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			constexpr auto max_sounds = 36u;
			constexpr auto max_rumbles = 16u;
			const auto fill = [](target::scr_string_t* keys, target::scr_string_t* values, const std::span<const std::string> source)
			{
				for (auto i = 0u; i < source.size(); i++)
				{
					keys[i] = values[i] = static_cast<target::scr_string_t>(SL_GetString(source[i].data()));
				}
			};

			if (sounds.size() > max_sounds)
			{
				ZONETOOL_WARNING("Weapon \"%s\": %zu anim sounds, H1 keeps %u", name, sounds.size(), max_sounds);
			}

			result->notetrackSoundMapKeys = allocator.allocate_array<target::scr_string_t>(max_sounds);
			result->notetrackSoundMapValues = allocator.allocate_array<target::scr_string_t>(max_sounds);
			fill(result->notetrackSoundMapKeys, result->notetrackSoundMapValues, std::span(sounds).first(std::min<std::size_t>(sounds.size(), max_sounds)));

			const std::string rumbles[]{"viewmodel_small", "viewmodel_medium", "viewmodel_large"};
			result->notetrackRumbleMapKeys = allocator.allocate_array<target::scr_string_t>(max_rumbles);
			result->notetrackRumbleMapValues = allocator.allocate_array<target::scr_string_t>(max_rumbles);
			fill(result->notetrackRumbleMapKeys, result->notetrackRumbleMapValues, rumbles);

			result->notetrackFXMapKeys = allocator.allocate_array<target::scr_string_t>(16);
			result->notetrackFXMapTagValues = allocator.allocate_array<target::scr_string_t>(16);
			result->notetrackFXMapValues = allocator.allocate_array<target::FxEffectDef*>(16);
		}

		void convert_damage(const WeaponDef* def, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			result->damage = def->damage[0];
			result->playerDamage = def->damage[0];
			result->minDamage = def->damage[5];
			result->midDamage = def->damage[5]; // damage at minDamageRange (0x1401FCD30)
			result->minPlayerDamage = def->damage[5];
			result->midPlayerDamage = def->damage[5];
			result->maxDamageRange = def->maxDamageRange[0];
			result->minDamageRange = def->maxDamageRange[5];
			result->meleeDamage = def->meleeDamage;
			result->damageType = def->damageType;

			constexpr auto source_locations = 21;
			constexpr auto torso_mid = 5; // H1 has no such location
			result->locationDamageMultipliers = allocator.allocate_array<float>(22);
			std::fill_n(result->locationDamageMultipliers, 22, 1.0f);
			if (def->locationDamageMultipliers)
			{
				const auto* multipliers = reinterpret_cast<const float*>(def->locationDamageMultipliers);
				for (auto i = 0; i < source_locations; i++)
				{
					if (i != torso_mid)
					{
						result->locationDamageMultipliers[i < torso_mid ? i : i - 1] = multipliers[i];
					}
				}
			}
		}

		void convert_values(const WeaponVariantDef* asset, target::WeaponDef* result)
		{
			const auto* def = asset->weapDef;
#define COPY(__name__) result->__name__ = def->__name__;
			COPY(reticleCenterSize);
			COPY(reticleSideSize);
			COPY(reticleMinOfs);
			COPY(posMoveRate);
			COPY(posProneMoveRate);
			COPY(standMoveMinSpeed);
			COPY(duckedMoveMinSpeed);
			COPY(proneMoveMinSpeed);
			COPY(posRotRate);
			COPY(posProneRotRate);
			COPY(shotCount);
			COPY(autoAimRange);
			COPY(aimAssistRange);
			COPY(aimPadding);
			COPY(enemyCrosshairRange);
			COPY(moveSpeedScale);
			COPY(adsMoveSpeedScale);
			COPY(sprintDurationScale);
			COPY(adsBobFactor);
			COPY(adsViewBobMult);
			COPY(hipSpreadStandMin);
			COPY(hipSpreadDuckedMin);
			COPY(hipSpreadProneMin);
			COPY(hipSpreadSlideMax);
			COPY(hipSpreadDuckedMax);
			COPY(hipSpreadProneMax);
			COPY(hipSpreadDecayRate);
			COPY(hipSpreadFireAdd);
			COPY(hipSpreadTurnAdd);
			COPY(hipSpreadMoveAdd);
			COPY(hipSpreadDuckedDecay);
			COPY(hipSpreadProneDecay);
			COPY(hipReticleSidePos);
			COPY(adsIdleAmount);
			COPY(hipIdleAmount);
			COPY(adsIdleSpeed);
			COPY(hipIdleSpeed);
			COPY(idleCrouchFactor);
			COPY(idleProneFactor);
			COPY(gunMaxPitch);
			COPY(gunMaxYaw);
			COPY(swayMaxAngle);
			COPY(swayLerpSpeed);
			COPY(swayPitchScale);
			COPY(swayYawScale);
			COPY(swayHorizScale);
			COPY(swayVertScale);
			COPY(swayShellShockScale);
			COPY(adsSwayMaxAngle);
			COPY(adsSwayLerpSpeed);
			COPY(adsSwayPitchScale);
			COPY(adsSwayYawScale);
			COPY(adsViewErrorMin);
			COPY(adsViewErrorMax);
			COPY(adsAimPitch);
			COPY(adsCrosshairInFrac);
			COPY(adsCrosshairOutFrac);
			COPY(adsGunKickReducedKickBullets);
			COPY(adsGunKickReducedKickPercent);
			COPY(adsGunKickPitchMin);
			COPY(adsGunKickPitchMax);
			COPY(adsGunKickYawMin);
			COPY(adsGunKickYawMax);
			COPY(adsGunKickAccel);
			COPY(adsGunKickSpeedMax);
			COPY(adsGunKickSpeedDecay);
			COPY(adsGunKickStaticDecay);
			COPY(adsViewKickPitchMin);
			COPY(adsViewKickPitchMax);
			COPY(adsViewKickYawMin);
			COPY(adsViewKickYawMax);
			COPY(adsSpread);
			COPY(hipGunKickReducedKickBullets);
			COPY(hipGunKickReducedKickPercent);
			COPY(hipGunKickPitchMin);
			COPY(hipGunKickPitchMax);
			COPY(hipGunKickYawMin);
			COPY(hipGunKickYawMax);
			COPY(hipGunKickAccel);
			COPY(hipGunKickSpeedMax);
			COPY(hipGunKickSpeedDecay);
			COPY(hipGunKickStaticDecay);
			COPY(hipViewKickPitchMin);
			COPY(hipViewKickPitchMax);
			COPY(hipViewKickYawMin);
			COPY(hipViewKickYawMax);
			COPY(adsDofStart);
			COPY(adsDofEnd);
			COPY(reloadAmmoAdd);
			COPY(reloadStartAdd);
			COPY(damageConeAngle);
			COPY(lowAmmoWarningThreshold);
			COPY(fightDist);
			COPY(maxDist);
			COPY(accuracy);
			COPY(crosshairColorChange);
			COPY(rifleBullet);
			COPY(armorPiercing);
			COPY(boltAction);
			COPY(aimDownSight);
			COPY(rechamberWhileAds);
			COPY(noAdsWhenMagEmpty);
			COPY(suppressAmmoReserveDisplay);
			COPY(noPartialReload);
			COPY(segmentedReload);
			COPY(blocksProne);
#undef COPY

#define COPY_ARRAY(__name__) std::ranges::copy(def->__name__, result->__name__);
			COPY_ARRAY(standMove);
			COPY_ARRAY(standRot);
			COPY_ARRAY(strafeMove);
			COPY_ARRAY(strafeRot);
			COPY_ARRAY(duckedOfs);
			COPY_ARRAY(duckedMove);
			COPY_ARRAY(duckedRot);
			COPY_ARRAY(proneOfs);
			COPY_ARRAY(proneMove);
			COPY_ARRAY(proneRot);
#undef COPY_ARRAY

			const auto clips = def->ammoCountClipRelative ? asset->clipSize : 1;
			result->clipSize = asset->clipSize;
			result->clipOnly = def->clipOnly && !(asset->szXAnims && asset->szXAnims[WEAP_ANIM_RELOAD]); // lmg_infinite prints its rounds in BO3
			result->startAmmo = def->startAmmo * clips;
			result->maxAmmo = def->maxAmmo * clips;
			result->ammoDropStockMin = def->dropAmmoMin * clips;
			result->ammoDropStockMax = def->dropAmmoMax * clips;
			result->hipSpreadStandMax = def->hipSpreadMax;
			result->adsViewKickMagMin = def->adsViewKickMinMagnitude;
			result->hipViewKickMagMin = def->hipViewKickMinMagnitude;
			result->canHoldBreath = def->holdBreathToSteady;
			result->aimAssistRangeAds = asset->aimAssistRangeAds;
			result->adsSwayHorizScale = asset->adsSwayHorizScale;
			result->adsSwayVertScale = asset->adsSwayVertScale;
			result->adsViewKickCenterSpeed = asset->adsViewKickCenterSpeed;
			result->hipViewKickCenterSpeed = asset->hipViewKickCenterSpeed;
			result->adsTransInTime = asset->adsTransInTime;
			result->adsTransOutTime = asset->adsTransOutTime;
			result->adsZoomFov = get_zoom_fov(asset->adsFocalLength1);
			result->adsZoomInFrac = asset->adsZoomInFrac;
			result->adsZoomOutFrac = asset->adsZoomOutFrac;
			result->silenced = asset->silenced;
		}

		void set_stock_values(const class_values& values, target::WeaponDef* result)
		{
			result->penetrateDepth = 1.0f;
			result->burstFireCooldown = 200.0f;
			result->ammoCounterClip = target::AMMO_COUNTER_CLIP_MAGAZINE;
			result->overlay.width = 220.0f;
			result->overlay.height = 220.0f;
			result->overlay.widthSplitscreen = 480.0f;
			result->overlay.heightSplitscreen = 480.0f;
			result->minAmmoReq = 1;
			result->ammoPerShot = 1;
			result->maxTags = 1;
			result->adsSceneBlurPhysicalScale = 1.0f;
			result->adsTransInFromSprintTime = 300;
			result->swayMaxAngleSteadyAim = 1.0f;
			result->adsFireAnimFrac = 0.75f;
			result->dualWieldViewModelOffset = 7.0f;
			result->scopeDriftDelay = 0.5f;
			result->scopeDriftLerpInTime = 1.5f;
			result->scopeDriftSteadyTime = 8.0f;
			result->scopeDriftLerpOutTime = 1.5f;
			result->scopeDriftSteadyFactor = 0.5f;
			result->scopeDriftUnsteadyFactor = 1.5f;
			result->bobVerticalFactor = 1.0f;
			result->bobHorizontalFactor = 1.0f;
			result->bobViewVerticalFactor = 1.0f;
			result->bobViewHorizontalFactor = 1.0f;
			result->stationaryZoomDelay = 1.0f;
			result->stationaryZoomLerpInTime = 2.0f;
			result->stationaryZoomLerpOutTime = 0.5f;
			result->ammoDropClipPercentMin = 30;
			result->ammoDropClipPercentMax = 100;
			result->bulletExplDmgMult = 1.0f;
			result->bulletExplRadiusMult = 1.0f;
			result->ricochetChance = 1.0f;
			result->riotShieldHealth = 500;
			result->riotShieldDamageMult = 0.5f;
			result->viewKickScale = 1.0f;
			result->positionReloadTransTime = values.position_reload_time;
			result->overheatPenalty = 1.0f;
			result->aim_automelee_lerp = 40.0f;
			result->aim_automelee_range = 128.0f;
			result->aim_automelee_region_height = 240.0f;
			result->aim_automelee_region_width = 320.0f;
			result->player_meleeHeight = 10.0f;
			result->player_meleeRange = 64.0f;
			result->player_meleeWidth = 10.0f;
			result->adsCrosshairShouldScale = true;
			result->inheritsPerks = true;
			result->actionSlotShowAmmo = true;
			result->adsDofPhysicalFstop = values.weap_class == target::WEAPCLASS_SNIPER ? 512.0f : 45.0f;
			result->adsDofPhysicalFocusDistance = 10.0f;
			result->autosimSpeedScale = 1.0f;
			result->signatureDamage = 30;
			result->signatureMidDamage = 30;
			result->signatureMinDamage = 30;
			result->signatureMaxDamageRange = 15000.0f;
			result->signatureMinDamageRange = 16000.0f;
			result->fU_3604[0] = 30.0f;
			result->fU_3604[2] = 0.59f;
		}

		anim_set find_anims(const WeaponVariantDef* asset)
		{
			const auto* ads_up = asset->szXAnims && asset->szXAnims[WEAP_ANIM_ADS_UP] ? stage::find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, asset->szXAnims[WEAP_ANIM_ADS_UP]) : nullptr;
			return {.hip = view_anim::find_hip(ads_up)};
		}

		const WeaponVariantDef* find_variant(const WeaponVariantDef* asset, const std::string_view part, const std::string_view new_part)
		{
			std::string name = asset->name;
			const auto place = name.rfind(part);
			if (place == std::string::npos)
			{
				return nullptr;
			}

			name.replace(place, part.size(), new_part);
			const auto* variant = stage::find_asset<WeaponVariantDef>(ASSET_TYPE_WEAPON, name.data());
			return variant && variant->weapDef && variant->szXAnims ? variant : nullptr;
		}

		void convert_dual_wield(const WeaponVariantDef* asset, const class_values& values, target::WeaponDef* result, anim_set& anims, utils::memory::allocator& allocator)
		{
			const auto* dual = find_dual_wield(asset);
			convert_timers(dual ? dual : asset, result->akimboStateTimers);
			result->noDualWield = !dual;
			if (!dual)
			{
				result->szXAnimsRightHanded = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
				result->szXAnimsLeftHanded = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
				return;
			}

			const auto* left = find_variant(dual, "_dw", "_lh");
			auto dual_anims = find_anims(dual);
			dual_anims.shown = view_anim::hands::right;
			result->szXAnimsRightHanded = convert_anims(dual->szXAnims, values, dual_anims, allocator);
			dual_anims.shown = view_anim::hands::left;
			result->szXAnimsLeftHanded = convert_anims(left ? left->szXAnims : dual->szXAnims, values, dual_anims, allocator);
			result->fireAnimLengthAkimbo = get_anim_length(dual->szXAnims[WEAP_ANIM_FIRE]);
			result->akimboStateTimers.reloadTimeDualWield = dual->reloadTime;
			for (const auto& sound : dual_anims.sounds)
			{
				if (std::ranges::find(anims.sounds, sound) == anims.sounds.end())
				{
					anims.sounds.emplace_back(sound);
				}
			}
		}

		target::WeaponDef* convert(const WeaponVariantDef* asset, const std::string& name, anim_set& anims, utils::memory::allocator& allocator)
		{
			const auto* def = asset->weapDef;
			const auto& values = get_class_values(def);
			auto* result = allocator.allocate<target::WeaponDef>();
			result->szInternalName = allocator.duplicate_string(name);
			result->szDisplayName = asset->displayName ? asset->displayName : "";
			for (auto* text : {&result->szAltWeaponName, &result->lobWorldModelName, &result->szAdsrBaseSetting, &result->szAmmoName, &result->szSharedAmmoCapName,
				&result->szUseHintString, &result->dropHintString, &result->szScript, &result->projectileName, &result->fireMedRumble, &result->fireHighRumble,
				&result->turretBarrelSpinRumble, &result->accuracyGraphName[0], &result->accuracyGraphName[1]})
			{
				*text = "";
			}

			const auto view_parts = find_parts(asset->attachViewModel, asset->attachViewModelTag, asset->attachViewModelOffset, asset->attachViewModelRotation);
			const auto world_parts = find_parts(asset->attachWorldModel, asset->attachWorldModelTag, asset->attachWorldModelOffset, asset->attachWorldModelRotation);
			const auto hidden_bones = attachment::find_hidden_bones(asset);
			const auto tag_groups = attachment::find_tag_groups(asset);
			result->gunModel = allocator.allocate_array<target::XModel*>(2);
			result->gunModel[0] = convert_model(name + "_view", def->gunModel, {.parts = view_parts, .hidden_bones = hidden_bones, .tag_groups = tag_groups}, def->camo, allocator);
			result->worldModel = allocator.allocate_array<target::XModel*>(2);
			result->worldModel[0] = convert_model(name + "_world", def->worldModel, {.parts = world_parts, .hidden_bones = hidden_bones, .tag_groups = tag_groups}, def->camo, allocator);
			if (!result->gunModel[0] || !result->worldModel[0])
			{
				throw std::runtime_error("its models are not converted");
			}

			result->handModel = make_reference<target::XModel>("xmodel", "viewmodel_base_viewhands", allocator);
			result->reticleSide = make_reference<target::Material>("material", "reticle_side_small", allocator);
			result->reticleViewModels = allocator.allocate_array<target::XModel*>(64);
			result->physPreset = make_reference<target::PhysPreset>("physpreset", values.phys_preset, allocator);
			if (xmodel::has_physics(result->worldModel[0]->name))
			{
				result->physCollmap = allocator.allocate<target::PhysCollmap>();
				result->physCollmap->name = result->worldModel[0]->name;
			}

			result->szXAnims = convert_anims(asset->szXAnims, values, anims, allocator);
			result->fireAnimLength = asset->szXAnims ? get_anim_length(asset->szXAnims[WEAP_ANIM_FIRE]) : 0;
			result->fireAnimLengthAkimbo = result->fireAnimLength;
			convert_timers(asset, result->stateTimers);
			convert_dual_wield(asset, values, result, anims, allocator);

			result->hideTags = allocator.allocate_array<target::scr_string_t>(32);
			for (auto i = 0; asset->hideTags && i < 32; i++)
			{
				result->hideTags[i] = static_cast<target::scr_string_t>(asset->hideTags[i]);
			}

			result->stowTag = static_cast<target::scr_string_t>(SL_GetString("tag_stowed_back"));
			result->playerAnimType = values.player_anim;
			result->weapType = target::WEAPTYPE_BULLET;
			result->weapClass = values.weap_class;
			result->penetrateType = static_cast<target::PenetrateType>(def->penetrateType);
			result->impactType = convert_impact_type(def->impactType);
			result->inventoryType = target::WEAPINVENTORY_PRIMARY;
			result->fireType = convert_fire_type(def);
			result->szClipName = result->szInternalName;
			result->fireRumble = "pistol_fire";
			result->meleeImpactRumble = "defaultweapon_melee";
			if (def->fireRumble && def->fireRumble->name)
			{
				result->fireRumble = convert_fire_rumble(def->fireRumble->name);
			}

			set_stock_values(values, result);
			convert_values(asset, result);
			if (def->burstFireDelay)
			{
				result->burstFireCooldown = static_cast<float>(def->burstFireDelay);
			}

			convert_damage(def, result, allocator);
			convert_sounds(def, values, result, allocator);
			convert_effects(def, result, allocator);
			if (def->weaponType == WEAPTYPE_PROJECTILE)
			{
				convert_projectile(def, result, allocator);
			}

			return result;
		}

		void dump(const WeaponVariantDef* asset)
		{
			if (asset->weapDef->weaponType != WEAPTYPE_BULLET && asset->weapDef->weaponType != WEAPTYPE_PROJECTILE)
			{
				throw std::runtime_error(std::format("weapon type {} is not supported", static_cast<int>(asset->weapDef->weaponType)));
			}

			ui_sight::set_widget(asset->weapDef->reticleWidget);
			utils::memory::allocator allocator;
			const auto name = get_name(asset);
			auto anims = find_anims(asset);
			auto* converted = convert(asset, name, anims, allocator);
			const auto attachments = attachment::convert(asset, converted, anims, allocator);
			converted->numAttachments = static_cast<unsigned char>(attachments.size());
			converted->attachments = allocator.allocate_array<target::WeaponAttachment*>(attachments.size());
			std::ranges::copy(attachments, converted->attachments);
			convert_notetracks(name.data(), anims.sounds, converted, allocator);
			target::weapon_def::dump(converted);
			add_csv_row("weapon", name);
		}

		void dump_strings(const std::string& zone) // before the weapons, which refer to them
		{
			std::set<std::string> names;
			for (const auto* asset : weapons)
			{
				names.emplace(asset->displayName ? asset->displayName : "");
				names.merge(attachment::find_display_names(asset));
			}

			std::map<std::string, std::string> strings;
			for (const auto& name : names)
			{
				const auto* entry = name.empty() ? nullptr : stage::find_asset<LocalizeEntry>(ASSET_TYPE_LOCALIZE_ENTRY, utils::string::to_upper(name).data());
				if (entry && entry->value)
				{
					strings.emplace(name, entry->value);
				}
			}

			if (strings.empty())
			{
				return;
			}

			const auto text = nlohmann::json(strings).dump(4);
			auto file = filesystem::file("localizedstrings/" + zone + ".json");
			file.open("wb");
			file.write(text.data(), text.size());
			file.close();
			add_csv_row("localize", zone);
		}
	}

	std::string get_name(const WeaponVariantDef* asset)
	{
		std::string gun = asset->name;
		gun.resize(gun.size() - (gun.ends_with("_mp") ? 3 : 0));
		std::erase(gun, '_');
		return std::format("h2_t7{}_mp", gun); // H1 takes attachments for its known prefixes only
	}

	const WeaponVariantDef* find_dual_wield(const WeaponVariantDef* asset)
	{
		constexpr std::string_view mode = "_mp";
		return std::string_view(asset->name).ends_with(mode) ? find_variant(asset, mode, "_dw_mp") : nullptr;
	}

	void add(const WeaponVariantDef* asset)
	{
		if (asset && asset->name && asset->name[0] != ',' && asset->weapDef)
		{
			weapons.emplace_back(asset);
		}
	}

	bool is_empty()
	{
		return weapons.empty();
	}

	void dump(const std::string& zone)
	{
		dump_strings(weapons.empty() ? zone : get_name(weapons.front())); // one file for each dumpasset
		auto converted = 0u;
		for (const auto* asset : weapons)
		{
			try
			{
				dump(asset);
				converted++;
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Weapon \"%s\" is not converted: %s", asset->name, e.what());
			}
		}

		ZONETOOL_INFO("Weapons: %u of %zu converted", converted, weapons.size());
		view_anim::finish();
		camo::finish();
		reticle::finish();
		thermal::finish();
		ui_sight::finish();
		sight_material::finish();
		impact::dump();
		weapons.clear();
	}
}
