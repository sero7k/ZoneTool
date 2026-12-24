#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"
#include "material.hpp"
#include "particle_system.hpp"
#include "sound.hpp"
#include "techset.hpp"
#include "weapon.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <h1/assets/tracerdef.hpp>
#include <h1/assets/weaponattachment.hpp>
#include <h1/assets/weapondef.hpp>

namespace zonetool::iw7::converter::h1::weapon
{
	namespace
	{
		namespace target = zonetool::h1;

		template <typename T>
		T* find_loaded(const XAssetType type, T* asset)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto loaded = static_cast<T*>(db_find_asset(type, asset->name));
			return loaded ? loaded : asset;
		}

		const char* string_or_empty(const char* value)
		{
			return value ? value : "";
		}

		std::optional<std::unordered_set<std::string>> h1_rumbles;

		const std::unordered_set<std::string>& get_h1_rumbles()
		{
			if (h1_rumbles)
			{
				return *h1_rumbles;
			}

			auto& rumbles = h1_rumbles.emplace();
			techset::read_h1_zone("common_mp", [&](const target::loaded_zone& zone)
			{
				for (const auto& asset : zone.assets)
				{
					if (asset.referenced)
					{
						continue;
					}

					if (asset.type == target::ASSET_TYPE_RAWFILE)
					{
						const std::string_view name = static_cast<const target::RawFile*>(asset.header)->name;
						if (name.starts_with("rumble/") && name.find('.') == std::string_view::npos)
						{
							rumbles.emplace(name.substr(7));
						}
					}
					else if (asset.type == target::ASSET_TYPE_WEAPON)
					{
						const auto* weapon = static_cast<const target::WeaponDef*>(asset.header);
						for (const auto* rumble : {weapon->fireRumble, weapon->fireMedRumble, weapon->fireHighRumble, weapon->meleeImpactRumble, weapon->turretBarrelSpinRumble})
						{
							if (rumble && *rumble)
							{
								rumbles.emplace(rumble);
							}
						}
					}
				}
			});

			return rumbles;
		}

		const char* convert_rumble(const RumbleInfo* rumble, const char* weapon)
		{
			if (!rumble || !rumble->name || !*rumble->name)
			{
				return "";
			}

			if (get_h1_rumbles().contains(rumble->name))
			{
				return rumble->name;
			}

			ZONETOOL_WARNING("Weapon \"%s\": rumble \"%s\" is not in H1 common_mp", weapon, rumble->name);
			return "";
		}

		target::XModel* convert_model(const XModel* asset, utils::memory::allocator& allocator, const xmodel::reticle_surface* reticle = nullptr)
		{
			if (!asset)
			{
				return nullptr;
			}

			xmodel::dump_used(asset->name, reticle);
			if (!xmodel::is_dumped(asset->name))
			{
				return nullptr;
			}

			const auto model = allocator.allocate<target::XModel>();
			model->name = asset->name;
			return model;
		}

		target::XModel* model_reference(const char* name, utils::memory::allocator& allocator)
		{
			add_csv_row("xmodel", name, true);
			const auto model = allocator.allocate<target::XModel>();
			model->name = name;
			return model;
		}

		target::snd_alias_list_t* convert_sound(const char* name, utils::memory::allocator& allocator, const sound::voice_limit* limit = nullptr)
		{
			if (!name || !*name || !sound::dump_used(name, limit))
			{
				return nullptr;
			}

			const auto list = allocator.allocate<target::snd_alias_list_t>();
			list->name = name;
			return list;
		}

		target::FxEffectDef* convert_effect(const FxCombinedDef& effect, const char* weapon, utils::memory::allocator& allocator)
		{
			if (!effect.u.data)
			{
				return nullptr;
			}

			if (effect.type != FX_COMBINED_VFX)
			{
				ZONETOOL_WARNING("Weapon \"%s\": legacy fx \"%s\" is not converted", weapon, effect.u.fx->name);
				return nullptr;
			}

			const auto* name = effect.u.vfx->name;
			if (!particle_system::dump_used(name))
			{
				return nullptr;
			}

			const auto fx = allocator.allocate<target::FxEffectDef>();
			fx->name = name;
			return fx;
		}

		target::TracerDef* convert_tracer(TracerDef* asset, const char* weapon, utils::memory::allocator& allocator)
		{
			asset = find_loaded(ASSET_TYPE_TRACER, asset);
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			if (asset->fadeOverTime)
			{
				ZONETOOL_WARNING("Weapon \"%s\": tracer \"%s\" fade is not converted", weapon, asset->name);
			}

			const auto tracer = allocator.allocate<target::TracerDef>();
			tracer->name = asset->name;
			if (asset->material && asset->material->name)
			{
				material::dump_used(asset->material->name);
				tracer->material = allocator.allocate<target::Material>();
				tracer->material->name = asset->material->name;
			}
			tracer->drawInterval = asset->drawInterval;
			tracer->speed = asset->speed;
			tracer->beamLength = asset->beamLength;
			tracer->beamWidth = asset->beamWidth;
			tracer->screwRadius = asset->screwRadius;
			tracer->screwDist = asset->screwDist;
			std::memcpy(tracer->colors, asset->colors, sizeof(tracer->colors));

			target::tracer_def::dump(tracer);
			add_csv_row("tracer", tracer->name, false);
			return tracer;
		}

		std::string strip_anim_prefix(std::string_view name)
		{
			if (name.starts_with("WEAP_ANIM_"))
			{
				name.remove_prefix(10);
			}

			return std::string(name);
		}

		std::optional<int> find_h1_anim(const int iw7_index)
		{
			const auto name = strip_anim_prefix(weapon_anim_package::anim_names[iw7_index]);
			for (auto i = 0; i < target::NUM_WEAP_ANIMS; i++)
			{
				if (name == target::anim_names[i])
				{
					return i;
				}
			}

			return {};
		}

		target::XAnimParts** convert_anims(const WeaponAnimPackage* package, const char* weapon, utils::memory::allocator& allocator)
		{
			const auto anims = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
			if (!package || !package->anims)
			{
				ZONETOOL_WARNING("Weapon \"%s\" has no anim package", weapon);
				return anims;
			}

			auto unmapped = 0;
			for (auto i = 0; i < NUM_WEAP_ANIMS; i++)
			{
				const auto* anim = package->anims[i];
				if (!anim || !anim->name)
				{
					continue;
				}

				if (i == WEAP_ANIM_ADDITIVE_WALK)
				{
					ZONETOOL_WARNING("Weapon \"%s\": walk anim \"%s\" is not converted, h1 plays one walk anim per bob cycle", weapon, anim->name); // sub_1B98D0
					continue;
				}

				const auto index = find_h1_anim(i);
				if (!index)
				{
					unmapped++;
					continue;
				}

				if (!xanim::dump_viewmodel(anim->name))
				{
					ZONETOOL_WARNING("Weapon \"%s\": xanim \"%s\" is not loaded", weapon, anim->name);
					continue;
				}

				anims[*index] = allocator.allocate<target::XAnimParts>();
				anims[*index]->name = anim->name;
			}

			if (unmapped)
			{
				ZONETOOL_WARNING("Weapon \"%s\": %d anims have no H1 anim slot", weapon, unmapped);
			}

			return anims;
		}

		struct suit_sprint_anim
		{
			weapAnimFiles_t suit_anim;
			weapAnimFiles_t weapon_anim;
			target::weapAnimFiles_t h1_anim;
			const char* suffix;
			float offset_start;
			float offset_end;
			int target::StateTimers::* time;
		};

		const suit_sprint_anim suit_sprint_anims[]
		{
			{WEAP_ANIM_ADDITIVE_SPRINT_IN, WEAP_ANIM_SPRINT_IN, target::WEAP_ANIM_SPRINT_IN, "sprint_in", 0.0f, 1.0f, &target::StateTimers::sprintInTime},
			{WEAP_ANIM_ADDITIVE_SPRINT_LOOP, WEAP_ANIM_SPRINT_LOOP, target::WEAP_ANIM_SPRINT_LOOP, "sprint_loop", 1.0f, 1.0f, &target::StateTimers::sprintLoopTime},
			{WEAP_ANIM_ADDITIVE_SPRINT_OUT, WEAP_ANIM_SPRINT_OUT, target::WEAP_ANIM_SPRINT_OUT, "sprint_out", 1.0f, 0.0f, &target::StateTimers::sprintOutTime},
		};

		const SuitAnimEntry* find_suit_anim(const SuitAnimPackage* package, const weapClass_t weap_class, const unsigned int anim_type) // sub_140066F00
		{
			for (auto i = static_cast<int>(std::size(package->animOverrides)) - 1; i >= 0; i--)
			{
				const auto& override = package->animOverrides[i];
				if (i && !(override.weapClasses & (1 << (weap_class + 1))))
				{
					continue;
				}

				for (auto entry = 0u; entry < override.numAnims; entry++)
				{
					if (override.anims[entry].animType == anim_type)
					{
						return &override.anims[entry];
					}
				}
			}

			return nullptr;
		}

		void convert_suit_sprint_anims(const WeaponDef* def, const WeaponAnimPackage* package, const char* weapon, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			if (!package || !package->anims || !package->name)
			{
				return;
			}

			const auto* suit = static_cast<SuitDef*>(db_find_asset(ASSET_TYPE_SUIT, "defaultsuit_mp"));
			const auto* suit_package = suit ? find_loaded(ASSET_TYPE_SUITANIMPACKAGE, suit->animPackage) : nullptr;
			if (!suit_package)
			{
				ZONETOOL_WARNING("Weapon \"%s\": suit anim package of \"defaultsuit_mp\" is not loaded, sprint anims are not converted", weapon);
				return;
			}

			auto* idle = find_loaded(ASSET_TYPE_XANIMPARTS, package->anims[WEAP_ANIM_IDLE]);
			auto* offset = find_loaded(ASSET_TYPE_XANIMPARTS, package->anims[WEAP_ANIM_ADDITIVE_SPRINT_OFFSET]);
			for (const auto& sprint : suit_sprint_anims)
			{
				if (package->anims[sprint.weapon_anim])
				{
					continue;
				}

				const auto* entry = find_suit_anim(suit_package, def->weapClass, sprint.suit_anim);
				if (!entry || !entry->anim || !idle)
				{
					continue;
				}

				if (entry->time)
				{
					result->stateTimers.*sprint.time = entry->time; // sub_140066130
					result->akimboStateTimers.*sprint.time = entry->time;
				}

				auto* motion = find_loaded(ASSET_TYPE_XANIMPARTS, entry->anim);
				const auto name = std::format("{}_{}", package->name, sprint.suffix);
				if (!xanim::dump_layered(name, {idle, motion, offset, sprint.offset_start, sprint.offset_end}))
				{
					ZONETOOL_WARNING("Weapon \"%s\": %s anim is not baked from \"%s\"", weapon, sprint.suffix, motion->name);
					continue;
				}

				result->szXAnims[sprint.h1_anim] = allocator.allocate<target::XAnimParts>();
				result->szXAnims[sprint.h1_anim]->name = allocator.duplicate_string(name);
			}
		}

		int get_fire_anim_length(const WeaponAnimPackage* package)
		{
			if (!package)
			{
				return 0;
			}

			if (package->fireAnimTimesMs[0])
			{
				return package->fireAnimTimesMs[0];
			}

			const auto* fire = package->anims ? package->anims[WEAP_ANIM_FIRE] : nullptr;
			if (!fire || fire->framerate <= 0.0f)
			{
				return 0;
			}

			return static_cast<int>(static_cast<float>(fire->numframes) / fire->framerate * 1000.0f);
		}

		int convert_time(const unsigned short value)
		{
			return value == 0xFFFF ? 0 : value;
		}

		void set_unset_sprint_times(const WeaponAnimPackageStateTimers* timers, const target::weapClass_t weap_class, target::StateTimers& result)
		{
			const auto grenade = weap_class == target::WEAPCLASS_GRENADE;
			if (!timers || timers->sprintInTime == 0xFFFF)
			{
				result.sprintInTime = grenade ? 500 : 300;
			}

			if (!timers || timers->sprintLoopTime == 0xFFFF)
			{
				result.sprintLoopTime = grenade ? 500 : 700;
			}

			if (!timers || timers->sprintOutTime == 0xFFFF)
			{
				result.sprintOutTime = grenade ? 500 : 300;
			}
		}

		void convert_state_timers(const WeaponDef* def, const WeaponAnimPackageStateTimers* timers, target::StateTimers& result, const bool akimbo)
		{
			result.fireTime = akimbo ? def->iFireTimeAkimbo : def->iFireTime;
			result.fireDelay = akimbo ? def->iFireDelayAkimbo : def->iFireDelay;
			result.fuseTime = def->fuseTime;
			result.aiFuseTime = def->aiFuseTime;

			if (!timers)
			{
				return;
			}

			result.meleeDelay = convert_time(timers->iMeleeDelay);
			result.meleeChargeDelay = convert_time(timers->meleeChargeDelay);
			result.detonateDelay = convert_time(timers->iDetonateDelay);
			result.rechamberTime = convert_time(timers->iRechamberTime);
			result.rechamberTimeOneHanded = convert_time(timers->rechamberTimeOneHanded);
			result.rechamberBoltTime = convert_time(timers->iRechamberBoltTime);
			result.holdFireTime = convert_time(timers->iHoldFireTime);
			result.detonateTime = convert_time(timers->iDetonateTime);
			result.meleeTime = convert_time(timers->iMeleeTime);
			result.meleeChargeTime = convert_time(timers->meleeChargeTime);
			result.reloadTime = convert_time(timers->iReloadTime);
			result.reloadShowRocketTime = convert_time(timers->reloadShowRocketTime);
			result.reloadEmptyTime = convert_time(timers->iReloadEmptyTime);
			result.reloadAddTime = convert_time(timers->iReloadAddTime);
			result.reloadEmptyAddTime = convert_time(timers->iReloadEmptyAddTime);
			result.reloadStartTime = convert_time(timers->iReloadStartTime);
			result.reloadStartAddTime = convert_time(timers->iReloadStartAddTime);
			result.reloadEndTime = convert_time(timers->iReloadEndTime);
			result.dropTime = convert_time(timers->iDropTime);
			result.raiseTime = convert_time(timers->iRaiseTime);
			result.altDropTime = convert_time(timers->iAltDropTime);
			result.altRaiseTime = convert_time(timers->iAltRaiseTime);
			result.quickDropTime = convert_time(timers->quickDropTime);
			result.quickRaiseTime = convert_time(timers->quickRaiseTime);
			result.firstRaiseTime = convert_time(timers->iFirstRaiseTime);
			result.breachRaiseTime = convert_time(timers->iBreachRaiseTime);
			result.emptyRaiseTime = convert_time(timers->iEmptyRaiseTime);
			result.emptyDropTime = convert_time(timers->iEmptyDropTime);
			result.sprintInTime = convert_time(timers->sprintInTime);
			result.sprintLoopTime = convert_time(timers->sprintLoopTime);
			result.sprintOutTime = convert_time(timers->sprintOutTime);
			result.stunnedTimeBegin = convert_time(timers->stunnedTimeBegin);
			result.stunnedTimeLoop = convert_time(timers->stunnedTimeLoop);
			result.stunnedTimeEnd = convert_time(timers->stunnedTimeEnd);
			result.nightVisionWearTime = convert_time(timers->nightVisionWearTime);
			result.nightVisionWearTimeFadeOutEnd = convert_time(timers->nightVisionWearTimeFadeOutEnd);
			result.nightVisionWearTimePowerUp = convert_time(timers->nightVisionWearTimePowerUp);
			result.nightVisionRemoveTime = convert_time(timers->nightVisionRemoveTime);
			result.nightVisionRemoveTimePowerDown = convert_time(timers->nightVisionRemoveTimePowerDown);
			result.nightVisionRemoveTimeFadeInStart = convert_time(timers->nightVisionRemoveTimeFadeInStart);
			result.primeTime = convert_time(timers->primeTime);
			result.bHoldFullPrime = timers->bHoldFullPrime;
			result.blastFrontTime = convert_time(timers->blastFrontTime);
			result.blastRightTime = convert_time(timers->blastRightTime);
			result.blastBackTime = convert_time(timers->blastBackTime);
			result.blastLeftTime = convert_time(timers->blastLeftTime);
			result.slideInTime = convert_time(timers->slideInTime);
			result.slideLoopTime = convert_time(timers->slideLoopTime);
			result.slideOutTime = convert_time(timers->slideOutTime);
			result.dodgeTime = convert_time(timers->dodgeTime);
		}

		target::weapType_t convert_weap_type(const weapType_t type, const char* weapon)
		{
			switch (type)
			{
			case WEAPTYPE_BULLET: return target::WEAPTYPE_BULLET;
			case WEAPTYPE_GRENADE: return target::WEAPTYPE_GRENADE;
			case WEAPTYPE_PROJECTILE: return target::WEAPTYPE_PROJECTILE;
			case WEAPTYPE_RIOTSHIELD: return target::WEAPTYPE_RIOTSHIELD;
			case WEAPTYPE_NONE: return target::WEAPTYPE_NONE;
			default:
				ZONETOOL_WARNING("Weapon \"%s\" has IW7 weapon type %d, which has no H1 equivalent", weapon, type);
				return target::WEAPTYPE_NONE;
			}
		}

		target::weapClass_t convert_weap_class(const weapClass_t type)
		{
			switch (type)
			{
			case WEAPCLASS_SNIPER: return target::WEAPCLASS_SNIPER;
			case WEAPCLASS_MG: return target::WEAPCLASS_MG;
			case WEAPCLASS_SMG: return target::WEAPCLASS_SMG;
			case WEAPCLASS_SPREAD: return target::WEAPCLASS_SPREAD;
			case WEAPCLASS_PISTOL: return target::WEAPCLASS_PISTOL;
			case WEAPCLASS_GRENADE: return target::WEAPCLASS_GRENADE;
			case WEAPCLASS_ROCKETLAUNCHER: return target::WEAPCLASS_ROCKETLAUNCHER;
			case WEAPCLASS_TURRET: return target::WEAPCLASS_TURRET;
			case WEAPCLASS_THROWINGKNIFE: return target::WEAPCLASS_THROWINGKNIFE;
			case WEAPCLASS_NON_PLAYER: return target::WEAPCLASS_NON_PLAYER;
			case WEAPCLASS_ITEM: return target::WEAPCLASS_ITEM;
			case WEAPCLASS_BEAM: return target::WEAPCLASS_BEAM;
			case WEAPCLASS_BALL: return target::WEAPCLASS_BALL;
			default: return target::WEAPCLASS_RIFLE;
			}
		}

		target::playerAnimType_t convert_player_anim_type(const playerAnimType_t type, const weapClass_t weap_class)
		{
			switch (type)
			{
			case PLAYERANIMTYPE_NONE: return target::PLAYERANIMTYPE_NONE;
			case PLAYERANIMTYPE_OTHER: return target::PLAYERANIMTYPE_OTHER;
			case PLAYERANIMTYPE_PISTOL: return target::PLAYERANIMTYPE_PISTOL;
			case PLAYERANIMTYPE_SMG: return target::PLAYERANIMTYPE_SMG;
			case PLAYERANIMTYPE_AUTORIFLE: return target::PLAYERANIMTYPE_AUTORIFLE;
			case PLAYERANIMTYPE_SNIPER: return target::PLAYERANIMTYPE_SNIPER;
			case PLAYERANIMTYPE_ROCKETLAUNCHER: return target::PLAYERANIMTYPE_ROCKET_LAUNCHER;
			case PLAYERANIMTYPE_GRENADE: return target::PLAYERANIMTYPE_GRENADE;
			case PLAYERANIMTYPE_M203: return target::PLAYERANIMTYPE_M203;
			case PLAYERANIMTYPE_HOLD: return target::PLAYERANIMTYPE_HOLD;
			case PLAYERANIMTYPE_BRIEFCASE: return target::PLAYERANIMTYPE_BRIEFCASE;
			case PLAYERANIMTYPE_RIOTSHIELD: return target::PLAYERANIMTYPE_RIOTSHIELD;
			case PLAYERANIMTYPE_LAPTOP: return target::PLAYERANIMTYPE_LAPTOP;
			case PLAYERANIMTYPE_THROWINGKNIFE: return target::PLAYERANIMTYPE_THROWINGKNIFE;
			case PLAYERANIMTYPE_MINIGUN: return target::PLAYERANIMTYPE_MINIGUN;
			case PLAYERANIMTYPE_KILLSTREAKTRIGGER: return target::PLAYERANIMTYPE_KILLSTREAKTRIGGER;
			case PLAYERANIMTYPE_TROPHYSYSTEM: return target::PLAYERANIMTYPE_TROPHYSYSTEM;
			default:
				break;
			}

			switch (weap_class)
			{
			case WEAPCLASS_SMG: return target::PLAYERANIMTYPE_SMG;
			case WEAPCLASS_SNIPER: return target::PLAYERANIMTYPE_SNIPER;
			case WEAPCLASS_PISTOL: return target::PLAYERANIMTYPE_PISTOL;
			case WEAPCLASS_ROCKETLAUNCHER: return target::PLAYERANIMTYPE_ROCKET_LAUNCHER;
			case WEAPCLASS_GRENADE: return target::PLAYERANIMTYPE_GRENADE;
			case WEAPCLASS_THROWINGKNIFE: return target::PLAYERANIMTYPE_THROWINGKNIFE;
			default: return target::PLAYERANIMTYPE_AUTORIFLE;
			}
		}

		target::PenetrateType convert_penetrate_type(const PenetrateType type)
		{
			switch (type)
			{
			case PENETRATE_TYPE_SMALL: return target::PENETRATE_TYPE_SMALL;
			case PENETRATE_TYPE_MEDIUM: return target::PENETRATE_TYPE_MEDIUM;
			case PENETRATE_TYPE_LARGE:
			case PENETRATE_TYPE_MAXIMUM: return target::PENETRATE_TYPE_LARGE;
			default: return target::PENETRATE_TYPE_NONE;
			}
		}

		target::ImpactType convert_impact_type(const ImpactType type, const char* weapon)
		{
			switch (type)
			{
			case IMPACT_TYPE_NONE: return target::IMPACT_TYPE_NONE;
			case IMPACT_TYPE_BULLET_SMALL:
			case IMPACT_TYPE_BULLET_SMALL_ENERGY: return target::IMPACT_TYPE_BULLET_SMALL;
			case IMPACT_TYPE_BULLET_LARGE:
			case IMPACT_TYPE_BULLET_LARGE_ENERGY: return target::IMPACT_TYPE_BULLET_LARGE;
			case IMPACT_TYPE_SHOTGUN:
			case IMPACT_TYPE_SHOTGUN_SONIC: return target::IMPACT_TYPE_SHOTGUN;
			case IMPACT_TYPE_SHOTGUN_ENERGY: return target::IMPACT_TYPE_SHOTGUN_ENERGY;
			default:
				ZONETOOL_WARNING("Weapon \"%s\" has IW7 impact type %d, which has no H1 equivalent", weapon, type);
				return target::IMPACT_TYPE_BULLET_SMALL;
			}
		}

		target::weapInventoryType_t convert_inventory_type(const weapInventoryType_t type)
		{
			switch (type)
			{
			case WEAPINVENTORY_OFFHAND: return target::WEAPINVENTORY_OFFHAND;
			case WEAPINVENTORY_ITEM: return target::WEAPINVENTORY_ITEM;
			case WEAPINVENTORY_ALTMODE: return target::WEAPINVENTORY_ALTMODE;
			case WEAPINVENTORY_EXCLUSIVE: return target::WEAPINVENTORY_EXCLUSIVE;
			case WEAPINVENTORY_SCAVENGER: return target::WEAPINVENTORY_SCAVENGER;
			default: return target::WEAPINVENTORY_PRIMARY;
			}
		}

		target::weapFireType_t convert_fire_type(const weapFireType_t type, const int burst_count)
		{
			switch (type)
			{
			case WEAPON_FIRETYPE_SINGLESHOT: return target::WEAPON_FIRETYPE_SINGLESHOT;
			case WEAPON_FIRETYPE_DOUBLEBARREL: return target::WEAPON_FIRETYPE_DOUBLEBARREL;
			case WEAPON_FIRETYPE_BURST:
				switch (burst_count)
				{
				case 2: return target::WEAPON_FIRETYPE_BURSTFIRE2;
				case 4: return target::WEAPON_FIRETYPE_BURSTFIRE4;
				case 5: return target::WEAPON_FIRETYPE_BURSTFIRE5;
				default: return target::WEAPON_FIRETYPE_BURSTFIRE3;
				}
			default: return target::WEAPON_FIRETYPE_FULLAUTO;
			}
		}

		target::OffhandClass convert_offhand_class(const OffhandClass type)
		{
			switch (type)
			{
			case OFFHAND_CLASS_FRAG_GRENADE: return target::OFFHAND_CLASS_FRAG_GRENADE;
			case OFFHAND_CLASS_SMOKE_GRENADE: return target::OFFHAND_CLASS_SMOKE_GRENADE;
			case OFFHAND_CLASS_FLASH_GRENADE: return target::OFFHAND_CLASS_FLASH_GRENADE;
			case OFFHAND_CLASS_THROWINGKNIFE: return target::OFFHAND_CLASS_THROWINGKNIFE;
			case OFFHAND_CLASS_SHIELD:
			case OFFHAND_CLASS_OTHER: return target::OFFHAND_CLASS_OTHER;
			default: return target::OFFHAND_CLASS_NONE;
			}
		}

		target::WeapStickinessType convert_stickiness(const WeapStickinessType type)
		{
			switch (type)
			{
			case WEAPSTICKINESS_ALL: return target::WEAPSTICKINESS_ALL;
			case WEAPSTICKINESS_ALL_ORIENT: return target::WEAPSTICKINESS_ALL_ORIENT;
			case WEAPSTICKINESS_GROUND:
			case WEAPSTICKINESS_GROUND_ORIENT: return target::WEAPSTICKINESS_GROUND;
			case WEAPSTICKINESS_GROUND_WITH_YAW: return target::WEAPSTICKINESS_GROUND_WITH_YAW;
			case WEAPSTICKINESS_KNIFE: return target::WEAPSTICKINESS_KNIFE;
			default: return target::WEAPSTICKINESS_NONE;
			}
		}

		target::guidedMissileType_t convert_guided_missile_type(const guidedMissileType_t type)
		{
			switch (type)
			{
			case MISSILE_GUIDANCE_SIDEWINDER: return target::MISSILE_GUIDANCE_SIDEWINDER;
			case MISSILE_GUIDANCE_HELLFIRE: return target::MISSILE_GUIDANCE_HELLFIRE;
			case MISSILE_GUIDANCE_JAVELIN: return target::MISSILE_GUIDANCE_JAVELIN;
			default: return target::MISSILE_GUIDANCE_NONE;
			}
		}

		float* convert_bounce(const float* values, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<float>(target::SURF_TYPE_COUNT);
			if (!values)
			{
				return result;
			}

			std::array<bool, target::SURF_TYPE_COUNT> written{};
			for (auto i = 0u; i < SURFACE_TYPE_COUNT; i++)
			{
				const auto index = convert_surface_type(i);
				if (index < target::SURF_TYPE_COUNT && !written[index])
				{
					result[index] = values[i];
					written[index] = true;
				}
			}

			return result;
		}

		target::scr_string_t* copy_script_strings(const scr_string_t* values, const std::uint32_t count, const std::uint32_t size,
			utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::scr_string_t>(size);
			for (auto i = 0u; values && i < std::min(count, size); i++)
			{
				result[i] = static_cast<target::scr_string_t>(values[i]);
			}

			return result;
		}

		void convert_notetrack_sound_map(const WeaponCompleteDef* asset, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			result->notetrackSoundMapKeys = allocator.allocate_array<target::scr_string_t>(36);
			result->notetrackSoundMapValues = allocator.allocate_array<target::scr_string_t>(36);
			if (!asset->notetrackSoundMapKeys || !asset->notetrackSoundMapValues)
			{
				return;
			}

			auto count = 0u;
			for (auto i = 0u; i < asset->numNotetrackSoundMappings; i++)
			{
				const auto* alias = SL_ConvertToString(asset->notetrackSoundMapValues[i]);
				if (!alias || !sound::dump_used(alias))
				{
					continue;
				}

				if (count == 36)
				{
					ZONETOOL_WARNING("Weapon \"%s\" has more than 36 notetrack sound mappings, H1 keeps 36", asset->szInternalName);
					break;
				}

				result->notetrackSoundMapKeys[count] = static_cast<target::scr_string_t>(asset->notetrackSoundMapKeys[i]);
				result->notetrackSoundMapValues[count] = static_cast<target::scr_string_t>(asset->notetrackSoundMapValues[i]);
				count++;
			}
		}

		void convert_notetrack_fx_map(const WeaponDef* def, const char* weapon, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			result->notetrackFXMapKeys = copy_script_strings(def->notetrackFXMapKeys, 16, 16, allocator);
			result->notetrackFXMapTagValues = copy_script_strings(def->notetrackFXMapTagValues, 16, 16, allocator);
			result->notetrackFXMapValues = allocator.allocate_array<target::FxEffectDef*>(16);
			for (auto i = 0; def->notetrackFXMapValues && i < 16; i++)
			{
				result->notetrackFXMapValues[i] = convert_effect(def->notetrackFXMapValues[i], weapon, allocator);
			}
		}

		void convert_sounds(const WeaponSFXPackage* package, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			if (!package || !package->sounds)
			{
				return;
			}

			const auto* sounds = package->sounds;
			const sound::voice_limit fire_limit{1, 2, 2, 7, 6}; // stock fireSound chains
			const sound::voice_limit fire_limit_player{1, 174, 0, 8, 8}; // stock fireSoundPlayer chains
			result->fireSound = convert_sound(sounds->fireSound, allocator, &fire_limit);
			result->fireSoundPlayer = convert_sound(sounds->fireSoundPlayer, allocator, &fire_limit_player);
			result->fireSoundPlayerAkimbo = convert_sound(sounds->fireSoundPlayerAkimbo, allocator, &fire_limit_player);
			result->fireFirstSound = convert_sound(sounds->fireStartSound, allocator, &fire_limit);
			result->fireFirstSoundPlayer = convert_sound(sounds->fireStartSoundPlayer, allocator, &fire_limit_player);
#define CONVERT_SOUND(__h1__, __iw7__) result->__h1__ = convert_sound(sounds->__iw7__, allocator);
			CONVERT_SOUND(pickupSound, pickupSound);
			CONVERT_SOUND(pickupSoundPlayer, pickupSoundPlayer);
			CONVERT_SOUND(ammoPickupSound, ammoPickupSound);
			CONVERT_SOUND(ammoPickupSoundPlayer, ammoPickupSoundPlayer);
			CONVERT_SOUND(projectileSound, projectileSound);
			CONVERT_SOUND(pullbackSound, pullbackSound);
			CONVERT_SOUND(pullbackSoundPlayer, pullbackSoundPlayer);
			CONVERT_SOUND(pullbackSoundQuick, pullbackSoundQuick);
			CONVERT_SOUND(pullbackSoundQuickPlayer, pullbackSoundQuickPlayer);
			CONVERT_SOUND(fireLoopSound, fireLoopSound);
			CONVERT_SOUND(fireLoopSoundPlayer, fireLoopSoundPlayer);
			CONVERT_SOUND(fireStopSound, fireStopSound);
			CONVERT_SOUND(fireStopSoundPlayer, fireStopSoundPlayer);
			CONVERT_SOUND(fireLastSound, fireLastSound);
			CONVERT_SOUND(fireLastSoundPlayer, fireLastSoundPlayer);
			CONVERT_SOUND(emptyFireSound, emptyFireSound);
			CONVERT_SOUND(emptyFireSoundPlayer, emptyFireSoundPlayer);
			CONVERT_SOUND(rechamberSound, rechamberSound);
			CONVERT_SOUND(rechamberSoundPlayer, rechamberSoundPlayer);
			CONVERT_SOUND(reloadSound, reloadSound);
			CONVERT_SOUND(reloadSoundPlayer, reloadSoundPlayer);
			CONVERT_SOUND(reloadEmptySound, reloadEmptySound);
			CONVERT_SOUND(reloadEmptySoundPlayer, reloadEmptySoundPlayer);
			CONVERT_SOUND(reloadStartSound, reloadStartSound);
			CONVERT_SOUND(reloadStartSoundPlayer, reloadStartSoundPlayer);
			CONVERT_SOUND(reloadEndSound, reloadEndSound);
			CONVERT_SOUND(reloadEndSoundPlayer, reloadEndSoundPlayer);
			CONVERT_SOUND(detonateSound, detonateSound);
			CONVERT_SOUND(detonateSoundPlayer, detonateSoundPlayer);
			CONVERT_SOUND(nightVisionWearSound, nightVisionWearSound);
			CONVERT_SOUND(nightVisionWearSoundPlayer, nightVisionWearSoundPlayer);
			CONVERT_SOUND(nightVisionRemoveSound, nightVisionRemoveSound);
			CONVERT_SOUND(nightVisionRemoveSoundPlayer, nightVisionRemoveSoundPlayer);
			CONVERT_SOUND(altSwitchSound, altSwitchSound);
			CONVERT_SOUND(altSwitchSoundPlayer, altSwitchSoundPlayer);
			CONVERT_SOUND(raiseSound, raiseSound);
			CONVERT_SOUND(raiseSoundPlayer, raiseSoundPlayer);
			CONVERT_SOUND(firstRaiseSound, firstRaiseSound);
			CONVERT_SOUND(firstRaiseSoundPlayer, firstRaiseSoundPlayer);
			CONVERT_SOUND(putawaySound, putawaySound);
			CONVERT_SOUND(putawaySoundPlayer, putawaySoundPlayer);
			CONVERT_SOUND(adsUpSound, enterAdsSoundPlayer);
			CONVERT_SOUND(adsDownSound, leaveAdsSoundPlayer);
			CONVERT_SOUND(projExplosionSound, projExplosionSound);
			CONVERT_SOUND(projDudSound, projDudSound);
			CONVERT_SOUND(projIgnitionSound, projIgnitionSound);
#undef CONVERT_SOUND
		}

		void convert_effects(const WeaponVFXPackage* package, const char* weapon, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			if (!package || !package->vfx)
			{
				return;
			}

			const auto* vfx = package->vfx;
#define CONVERT_EFFECT(__name__) result->__name__ = convert_effect(vfx->__name__, weapon, allocator);
			CONVERT_EFFECT(viewFlashEffect);
			CONVERT_EFFECT(worldFlashEffect);
			CONVERT_EFFECT(viewFlashADSEffect);
			CONVERT_EFFECT(viewShellEjectEffect);
			CONVERT_EFFECT(worldShellEjectEffect);
			CONVERT_EFFECT(viewLastShotEjectEffect);
			CONVERT_EFFECT(worldLastShotEjectEffect);
			CONVERT_EFFECT(viewMagEjectEffect);
#undef CONVERT_EFFECT
		}

		void convert_damage(const WeaponDef* def, target::WeaponDef* result)
		{
			result->damage = def->damage;
			result->playerDamage = def->playerDamage;
			result->meleeDamage = def->meleeDamage;
			result->damageType = def->iDamageType;
			result->minDamage = def->minDamage;
			result->minPlayerDamage = def->minPlayerDamage;
			result->midDamage = def->mid1Damage ? def->mid1Damage : def->minDamage;
			result->midPlayerDamage = def->mid1PlayerDamage ? def->mid1PlayerDamage : def->minPlayerDamage;
			result->maxDamageRange = def->maxDamageRange;
			result->minDamageRange = def->minDamageRange > 0.0f ? def->minDamageRange : def->mid1DamageRange;
		}

		void convert_accuracy_graph(const WeaponDef* def, target::WeaponDef* result, utils::memory::allocator& allocator)
		{
			for (auto i = 0; i < 2; i++)
			{
				result->accuracyGraphName[i] = string_or_empty(def->accuracyGraphName[i]);
				const auto count = def->originalAccuracyGraphKnots[i] ? def->originalAccuracyGraphKnotCount[i] : 0;
				if (!count)
				{
					continue;
				}

				const auto knots = allocator.allocate_array<vec2_t>(count);
				std::memcpy(knots, def->originalAccuracyGraphKnots[i], sizeof(vec2_t) * count);
				result->accuracyGraphKnots[i] = knots;
				result->originalAccuracyGraphKnots[i] = knots;
				result->accuracyGraphKnotCount[i] = static_cast<short>(count);
				result->originalAccuracyGraphKnotCount[i] = static_cast<short>(count);
			}
		}

		const reticle_layer crosshair_layers[] // ReticleCrosshair StaticOff, spacer 3
		{
			{{-1.5f, -2.0f, 6.5f, 1.0f}, "hud_reticle_box_glow", 0.75f},
			{{-7.5f, -2.0f, 0.5f, 1.0f}, "hud_reticle_box_glow", 0.75f},
			{{-2.0f, -1.5f, 1.0f, 6.5f}, "hud_reticle_box_glow", 0.75f},
			{{-2.0f, -7.5f, 1.0f, 0.5f}, "hud_reticle_box_glow", 0.75f},
		};

		const reticle_layer green_crosshair_layers[] // ReticleGreenCrosshair ZoomIn
		{
			{{-4.0f, -4.0f, 4.0f, 4.0f}, "hud_reticle_faded_dot", 0.6f}, // Glow
			{{-1.875f, -1.875f, 1.875f, 1.875f}, "hud_reticle_faded_dot", 0.85f * 0.4f}, // GreenDot DotShadow
			{{-1.5f, -1.5f, 1.5f, 1.5f}, "hud_reticle_circle_fill", 0.85f}, // GreenDot Dot
			{{-0.675f, -0.675f, 0.675f, 0.675f}, "hud_reticle_circle_fill", 0.85f * 0.6f}, // GreenDot DotHighlight
		};

		std::span<const reticle_layer> get_reticle_layers(const std::string_view widget)
		{
			if (widget == "ReticleGreenCrosshair")
			{
				return green_crosshair_layers;
			}

			if (widget.starts_with("ReticleCrosshair"))
			{
				return crosshair_layers;
			}

			return {};
		}

		std::string convert_attachment_name(std::string name)
		{
			if (name.ends_with("_camo"))
			{
				name.resize(name.size() - 5);
			}

			std::erase(name, '_');
			return name;
		}

		std::optional<int> find_bone(const XModel* model, const std::string_view name)
		{
			for (auto i = 0; i < model->numBones + model->numClientBones; i++)
			{
				if (SL_ConvertToString(model->boneNames[i]) == name)
				{
					return i;
				}
			}

			return {};
		}

		std::optional<float> get_reticle_window_size(const XModel* model, const std::string_view center_bone_name, const std::string_view window_bone_name)
		{
			const auto center_bone = find_bone(model, center_bone_name);
			const auto stencil_bone = find_bone(model, window_bone_name);
			const auto* surfs = model->lodInfo[0].modelSurfs;
			if (!center_bone || !stencil_bone || !model->baseMat || !surfs || !surfs->surfs)
			{
				return {};
			}

			const auto* center = model->baseMat[*center_bone].trans;
			auto half_size = 0.0f;
			for (auto s = 0; s < surfs->numsurfs; s++)
			{
				const auto& surface = surfs->surfs[s];
				auto first_vert = 0;
				for (auto l = 0; surface.rigidVertLists && l < surface.rigidVertListCount; l++)
				{
					const auto& list = surface.rigidVertLists[l];
					for (auto v = first_vert; list.boneOffsetIndex == *stencil_bone && v < first_vert + list.vertCount; v++)
					{
						const auto* xyz = (surface.flags & SURF_FLAG_REACTIVE_MOTION) ? surface.verts0.packedMotionVerts0[v].xyz : surface.verts0.packedVerts0[v].xyz;
						half_size = std::max({half_size, std::abs(xyz[1] - center[1]), std::abs(xyz[2] - center[2])});
					}

					first_vert += list.vertCount;
				}
			}

			return half_size > 0.0f ? std::optional(half_size) : std::nullopt;
		}

		std::optional<std::string> dump_reticle_image(const std::string& name, const std::span<const reticle_layer> layers, const float units_per_pixel)
		{
			std::unordered_map<std::string_view, DirectX::ScratchImage> layer_pixels;
			for (const auto& layer : layers)
			{
				if (layer_pixels.contains(layer.material))
				{
					continue;
				}

				const auto* material = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, layer.material));
				if (!material || !material->textureCount || !material->textureTable[0].image)
				{
					ZONETOOL_WARNING("Reticle \"%s\": material \"%s\" is not loaded", name.data(), layer.material);
					return {};
				}

				auto pixels = gfximage::read_rgba(material->textureTable[0].image);
				if (!pixels)
				{
					return {};
				}

				layer_pixels.emplace(layer.material, std::move(*pixels));
			}

			const auto sample_layer = [&](const reticle_layer& layer, const float u, const float v)
			{
				const auto* image = layer_pixels.at(layer.material).GetImage(0, 0, 0);
				const auto* texels = reinterpret_cast<const float*>(image->pixels);
				const auto x = std::min(static_cast<std::size_t>(u * image->width), image->width - 1);
				const auto y = std::min(static_cast<std::size_t>(v * image->height), image->height - 1);
				const auto* texel = &texels[(y * image->width + x) * 4];
				return layer.alpha * texel[3] * (texel[0] + texel[1] + texel[2]) / 3.0f;
			};

			const auto size = 256u;
			const auto samples = 4u;
			std::vector<float> texels(size * size * 4);
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					auto intensity = 0.0f;
					for (auto sy = 0u; sy < samples; sy++)
					{
						for (auto sx = 0u; sx < samples; sx++)
						{
							const auto px = (x + (sx + 0.5f) / samples - size * 0.5f) * units_per_pixel;
							const auto py = (y + (sy + 0.5f) / samples - size * 0.5f) * units_per_pixel;
							auto value = 0.0f;
							for (const auto& layer : layers)
							{
								const auto& [left, top, right, bottom] = layer.rect;
								if (px >= left && px < right && py >= top && py < bottom)
								{
									value += sample_layer(layer, (px - left) / (right - left), (py - top) / (bottom - top)); // addWithAlpha
								}
							}

							intensity += std::min(value, 1.0f);
						}
					}

					intensity /= samples * samples;
					auto* texel = &texels[(y * size + x) * 4];
					texel[0] = texel[1] = texel[2] = intensity;
					texel[3] = 1.0f;
				}
			}

			return gfximage::dump_rgba(name, size, size, texels, DXGI_FORMAT_BC6H_UF16, target::TS_COLOR_MAP, false);
		}

		std::optional<std::string> dump_white_image(const std::string& name)
		{
			const auto size = 16u;
			const std::vector<float> texels(size * size * 4, 1.0f);
			return gfximage::dump_rgba(name, size, size, texels, DXGI_FORMAT_BC2_UNORM, target::TS_COLOR_MAP, false);
		}

		const ReticleDef* get_reticle(const WeaponAttachment* attachment)
		{
			const auto* reticle = attachment->numReticles && attachment->reticles ? attachment->reticles[0] : nullptr;
			if (!reticle || !reticle->widgetName)
			{
				return nullptr;
			}

			if (get_reticle_layers(reticle->widgetName).empty())
			{
				ZONETOOL_WARNING("Attachment \"%s\": reticle widget \"%s\" is not converted", attachment->szInternalName, reticle->widgetName);
				return nullptr;
			}

			if (reticle->lockReticleToTag || reticle->scaleWithFOV)
			{
				ZONETOOL_WARNING("Attachment \"%s\": reticle \"%s\" tag lock and fov scale are not converted", attachment->szInternalName, reticle->name);
			}

			return reticle;
		}

		std::optional<std::string> dump_reticle_material(const ReticleDef* reticle, const float ads_zoom_fov)
		{
			const auto detail_scale = 20.0f;
			const auto image_size = 256.0f;
			const auto radians_per_unit = std::tan(ads_zoom_fov * 0.5f * std::numbers::pi_v<float> / 180.0f) * 0.75f / 540.0f;
			const auto units_per_pixel = 1.0f / (detail_scale * image_size * radians_per_unit);

			const std::string reticle_name = reticle->name;
			const auto image_name = dump_reticle_image("ret_" + reticle_name + "_col", get_reticle_layers(reticle->widgetName), units_per_pixel);
			const auto mask_name = dump_white_image("ret_" + reticle_name + "_mask_col");
			if (!image_name || !mask_name)
			{
				ZONETOOL_WARNING("Reticle \"%s\": images are not converted", reticle->name);
				return {};
			}

			const auto material_name = "m/mtl_ret_" + reticle_name;
			material::dump_custom(material_name, "m_reflexsight_hss", [=](target::Material* material, utils::memory::allocator& material_allocator)
			{
				const auto* textures = material->textureTable;
				material->textureTable = material_allocator.allocate_array<target::MaterialTextureDef>(material->textureCount);
				for (auto i = 0; i < material->textureCount; i++)
				{
					material->textureTable[i] = textures[i];
					material->textureTable[i].u.image = material_allocator.allocate<target::GfxImage>();
					material->textureTable[i].u.image->name = material_allocator.duplicate_string(textures[i].nameHash == 2695565377u ? *image_name : *mask_name); // colorMap
				}

				const auto* constants = material->constantTable;
				material->constantTable = material_allocator.allocate_array<target::MaterialConstantDef>(material->constantCount);
				for (auto i = 0; i < material->constantCount; i++)
				{
					material->constantTable[i] = constants[i];
					if (constants[i].nameHash == 148072969u) // detailScale
					{
						material->constantTable[i].literal[0] = detail_scale;
						material->constantTable[i].literal[1] = detail_scale;
					}
				}
			});

			return material_name;
		}

		float get_ads_zoom_fov(const WeaponCompleteDef* weapon, const WeaponAttachment* attachment)
		{
			return attachment->adsSettings && attachment->adsSettings->adsZoomFov > 0.0f ? attachment->adsSettings->adsZoomFov : weapon->fAdsZoomFov;
		}

		target::XModel* convert_reticle(const WeaponCompleteDef* weapon, const WeaponAttachment* attachment, utils::memory::allocator& allocator)
		{
			const auto* reticle = get_reticle(attachment);
			if (!reticle)
			{
				return nullptr;
			}

			const auto* view_model = find_loaded(ASSET_TYPE_XMODEL, attachment->viewModelCamo);
			const auto window_size = view_model ? get_reticle_window_size(view_model, "tag_scope_stencil", "tag_scope_stencil") : std::nullopt;
			if (!window_size)
			{
				ZONETOOL_WARNING("Attachment \"%s\": view model has no tag_scope_stencil window, reticle is not converted", attachment->szInternalName);
				return nullptr;
			}

			const auto material_name = dump_reticle_material(reticle, get_ads_zoom_fov(weapon, attachment));
			if (!material_name)
			{
				return nullptr;
			}

			const auto model_name = "reticle_"s + reticle->name;
			xmodel::dump_reticle(model_name, SL_GetString("tag_reticle_attach"), *material_name, *window_size, view_model->lodInfo[0].dist);
			return model_reference(allocator.duplicate_string(model_name), allocator);
		}

		const char* get_gun_sight_bone(const WeaponAttachment* attachment)
		{
			const auto* view_model = find_loaded(ASSET_TYPE_XMODEL, attachment->viewModelCamo);
			if (attachment->type != ATTACHMENT_SCOPE || !view_model || !view_model->numBones || find_bone(view_model, "tag_scope_stencil"))
			{
				return nullptr;
			}

			return SL_ConvertToString(view_model->boneNames[0]);
		}

		std::optional<xmodel::reticle_surface> convert_gun_reticle(const WeaponCompleteDef* weapon, const XModel* gun)
		{
			for (auto i = 0u; gun && weapon->attachments2 && i < weapon->numAttachments2; i++)
			{
				const auto* attachment = find_loaded(ASSET_TYPE_ATTACHMENT, weapon->attachments2[i]);
				const auto* bone = attachment ? get_gun_sight_bone(attachment) : nullptr;
				const auto* widget = attachment && attachment->numReticles && attachment->reticles && attachment->reticles[0] ? attachment->reticles[0]->widgetName : nullptr;
				if (!bone || !find_bone(gun, bone) || !widget || get_reticle_layers(widget).empty())
				{
					continue;
				}

				const auto* reticle = get_reticle(attachment);
				const auto window_size = get_reticle_window_size(gun, bone, "tag_glass_hip");
				if (!window_size)
				{
					ZONETOOL_WARNING("Attachment \"%s\": gun \"%s\" has no tag_glass_hip window, reticle is not converted", attachment->szInternalName, gun->name);
					continue;
				}

				const auto material_name = dump_reticle_material(reticle, get_ads_zoom_fov(weapon, attachment));
				if (material_name)
				{
					return xmodel::reticle_surface{bone, *material_name, *window_size};
				}
			}

			return {};
		}

		void convert_attachment_anims(const WeaponCompleteDef* weapon, const WeaponAttachment* attachment, const target::WeaponDef* result,
			std::vector<target::WAField>& fields, utils::memory::allocator& allocator)
		{
			for (const auto& anim_override : weapon->weapDef->animOverrides)
			{
				if (!anim_override.attachment1 || anim_override.attachment2 || anim_override.attachment1 != attachment->internalName)
				{
					continue;
				}

				if (anim_override.overridesAlt)
				{
					ZONETOOL_WARNING("Attachment \"%s\": alt anim package \"%s\" is not converted", attachment->szInternalName, anim_override.overridesAlt->name);
				}

				const auto* package = find_loaded(ASSET_TYPE_ANIM_PACKAGE, anim_override.overrides);
				if (!package)
				{
					continue;
				}

				const auto* anims = convert_anims(package, attachment->szInternalName, allocator);
				for (auto i = 0; i < target::NUM_WEAP_ANIMS; i++)
				{
					const auto* base = result->szXAnims ? result->szXAnims[i] : nullptr;
					if (!anims[i] || (base && std::string_view(base->name) == anims[i]->name))
					{
						continue;
					}

					auto& field = fields.emplace_back();
					field.index = static_cast<unsigned char>(i);
					field.type = target::WAFIELD_TYPE_ANIM;
					field.code = target::FIELD_OP_STRING_SET;
					field.parm.string = anims[i]->name;
				}
			}
		}

		target::WeaponAttachment* convert_attachment(const WeaponCompleteDef* weapon, const WeaponAttachment* attachment, const target::WeaponDef* result,
			const xmodel::reticle_surface* gun_reticle, utils::memory::allocator& allocator)
		{
			const auto reticle = convert_reticle(weapon, attachment, allocator);
			if (!reticle)
			{
				return nullptr;
			}

			const auto name = convert_attachment_name(attachment->szInternalName);
			const auto converted = allocator.allocate<target::WeaponAttachment>();
			converted->szInternalName = allocator.duplicate_string(name);
			converted->szDisplayName = attachment->szDisplayName;
			converted->type = attachment->type == ATTACHMENT_UNDERBARREL ? target::ATTACHMENT_UNDERBARREL
				: attachment->type == ATTACHMENT_OTHER ? target::ATTACHMENT_OTHER : target::ATTACHMENT_SCOPE;
			converted->worldModels = allocator.allocate_array<target::XModel*>(2);
			converted->worldModels[0] = convert_model(find_loaded(ASSET_TYPE_XMODEL, attachment->worldModelCamo), allocator);
			converted->viewModels = allocator.allocate_array<target::XModel*>(2);
			converted->viewModels[0] = convert_model(find_loaded(ASSET_TYPE_XMODEL, attachment->viewModelCamo), allocator);
			converted->reticleViewModels = allocator.allocate_array<target::XModel*>(64);
			converted->reticleViewModels[0] = reticle;
			converted->hideTags = allocator.allocate_array<target::scr_string_t>(4);
			converted->showTags = allocator.allocate_array<target::scr_string_t>(4);
			if (gun_reticle && converted->type == target::ATTACHMENT_SCOPE)
			{
				converted->hideTags[0] = static_cast<target::scr_string_t>(SL_GetString(gun_reticle->bone.data()));
			}

			converted->hideIronSightsWithThisAttachment = attachment->hideIronSightsWithThisAttachment;
			converted->shareAmmoWithAlt = attachment->shareAmmoWithAlt;

			std::vector<target::WAField> fields;
			convert_attachment_anims(weapon, attachment, result, fields, allocator);
			converted->numFields = static_cast<unsigned int>(fields.size());
			converted->fields = allocator.allocate_array<target::WAField>(fields.size());
			converted->fieldOffsets = allocator.allocate_array<unsigned short>(fields.size());
			for (auto i = 0u; i < fields.size(); i++)
			{
				converted->fields[i] = fields[i];
				converted->fieldOffsets[i] = static_cast<unsigned short>(offsetof(target::WeaponDef, szXAnims));
			}

			if (attachment->adsSettings)
			{
				ZONETOOL_WARNING("Attachment \"%s\": ADS settings are not converted", attachment->szInternalName);
			}

			return converted;
		}

		std::vector<target::WeaponAttachment*> convert_attachments(const WeaponCompleteDef* weapon, const target::WeaponDef* result,
			const xmodel::reticle_surface* gun_reticle, utils::memory::allocator& allocator)
		{
			std::vector<target::WeaponAttachment*> converted;
			for (auto i = 0u; weapon->attachments2 && i < weapon->numAttachments2; i++)
			{
				const auto* attachment = find_loaded(ASSET_TYPE_ATTACHMENT, weapon->attachments2[i]);
				if (!attachment || !attachment->szInternalName)
				{
					continue;
				}

				const auto* gun_sight_bone = get_gun_sight_bone(attachment);
				if (gun_reticle && gun_sight_bone && gun_reticle->bone == gun_sight_bone)
				{
					continue;
				}

				if (const auto converted_attachment = convert_attachment(weapon, attachment, result, gun_reticle, allocator))
				{
					converted.emplace_back(converted_attachment);
				}
				else
				{
					ZONETOOL_WARNING("Weapon \"%s\": attachment \"%s\" is not converted", weapon->szInternalName, attachment->szInternalName);
				}
			}

			if (weapon->numAttachments || weapon->numAttachments3 || weapon->numAttachments4 || weapon->numAttachments5 || weapon->numAttachments6)
			{
				ZONETOOL_WARNING("Weapon \"%s\": only sight attachments are converted", weapon->szInternalName);
			}

			return converted;
		}

		target::WeaponDef* convert(WeaponCompleteDef* asset, const xmodel::reticle_surface* gun_reticle, utils::memory::allocator& allocator)
		{
			const auto* def = asset->weapDef;
			const auto* name = asset->szInternalName;
			const auto result = allocator.allocate<target::WeaponDef>();

			result->szInternalName = name;
			result->szDisplayName = asset->szDisplayName;
			if (asset->szAltWeaponName && *asset->szAltWeaponName)
			{
				ZONETOOL_WARNING("Weapon \"%s\": alt weapon \"%s\" is not converted", name, asset->szAltWeaponName);
			}

			result->gunModel = allocator.allocate_array<target::XModel*>(2);
			result->gunModel[0] = convert_model(find_loaded(ASSET_TYPE_XMODEL, def->gunXModel), allocator, gun_reticle);
			result->worldModel = allocator.allocate_array<target::XModel*>(2);
			result->worldModel[0] = convert_model(find_loaded(ASSET_TYPE_XMODEL, def->worldModel), allocator);
			result->handModel = model_reference("viewmodel_base_viewhands", allocator);
			result->knifeModel = convert_model(find_loaded(ASSET_TYPE_XMODEL, def->knifeModel), allocator);
			result->worldKnifeModel = convert_model(find_loaded(ASSET_TYPE_XMODEL, def->worldKnifeModel), allocator);
			result->projectileModel = convert_model(find_loaded(ASSET_TYPE_XMODEL, def->projectileModel), allocator);

			const auto* package = find_loaded(ASSET_TYPE_ANIM_PACKAGE, def->szXAnims);
			result->szXAnims = convert_anims(package, name, allocator);
			result->szXAnimsRightHanded = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
			result->szXAnimsLeftHanded = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
			result->fireAnimLength = get_fire_anim_length(package);
			result->fireAnimLengthAkimbo = result->fireAnimLength;
			convert_state_timers(def, package ? package->timers : nullptr, result->stateTimers, false);
			convert_state_timers(def, package ? package->timers : nullptr, result->akimboStateTimers, true);

			convert_sounds(find_loaded(ASSET_TYPE_SFX_PACKAGE, def->sfxPackage), result, allocator);
			convert_effects(find_loaded(ASSET_TYPE_VFX_PACKAGE, def->vfxPackage), name, result, allocator);
			result->projExplosionEffect = convert_effect(def->projExplosionEffect, name, allocator);
			result->projDudEffect = convert_effect(def->projDudEffect, name, allocator);
			result->projTrailEffect = convert_effect(def->projTrailEffect, name, allocator);
			result->projBeaconEffect = convert_effect(def->projBeaconEffect, name, allocator);
			result->projIgnitionEffect = convert_effect(def->projIgnitionEffect, name, allocator);
			result->tracerType = convert_tracer(def->tracerType, name, allocator);
			if (def->overchargeTracerType)
			{
				ZONETOOL_WARNING("Weapon \"%s\": overcharge tracer \"%s\" has no H1 field", name, def->overchargeTracerType->name);
			}

			result->hideTags = copy_script_strings(asset->hideTags, 32, 32, allocator);
			convert_notetrack_sound_map(asset, result, allocator);
			result->notetrackRumbleMapKeys = copy_script_strings(def->notetrackRumbleMapKeys, 16, 16, allocator);
			result->notetrackRumbleMapValues = copy_script_strings(def->notetrackRumbleMapValues, 16, 16, allocator);
			convert_notetrack_fx_map(def, name, result, allocator);
			result->stowTag = static_cast<target::scr_string_t>(def->stowTag);

			result->playerAnimType = convert_player_anim_type(def->playerAnimType, def->weapClass);
			result->weapType = convert_weap_type(def->weapType, name);
			result->weapClass = convert_weap_class(def->weapClass);
			set_unset_sprint_times(package ? package->timers : nullptr, result->weapClass, result->stateTimers);
			set_unset_sprint_times(package ? package->timers : nullptr, result->weapClass, result->akimboStateTimers);
			convert_suit_sprint_anims(def, package, name, result, allocator);
			result->penetrateType = convert_penetrate_type(def->penetrateType);
			result->penetrateDepth = asset->penetrateMultiplier;
			result->impactType = convert_impact_type(asset->vfxImpactType, name);
			result->inventoryType = convert_inventory_type(def->inventoryType);
			result->fireType = convert_fire_type(def->fireType, def->burstCount);
			result->offhandClass = convert_offhand_class(def->offhandClass);
			result->stance = static_cast<target::weapStance_t>(def->stance);
			result->activeReticleType = static_cast<target::activeReticleType_t>(def->activeReticleType);
			result->ammoCounterClip = static_cast<target::ammoCounterClipType_t>(def->ammoCounterClip);
			result->killIconRatio = static_cast<target::weaponIconRatioType_t>(def->killIconRatio);
			result->projExplosion = static_cast<target::weapProjExposion_t>(def->projExplosion);
			result->stickiness = convert_stickiness(def->stickiness);
			result->guidedMissileType = convert_guided_missile_type(def->guidedMissileType);
			result->overlayInterface = static_cast<target::WeapOverlayInteface_t>(def->overlayInterface);
			result->overlay.reticle = static_cast<target::weapOverlayReticle_t>(def->overlay.reticle);
			result->overlay.width = def->overlay.width;
			result->overlay.height = def->overlay.height;
			result->overlay.widthSplitscreen = def->overlay.widthSplitscreen;
			result->overlay.heightSplitscreen = def->overlay.heightSplitscreen;

			result->szAltWeaponName = "";
			result->lobWorldModelName = "";
			result->szAdsrBaseSetting = "";
			result->projectileName = "";
			result->fireRumble = convert_rumble(def->fireRumble, name);
			result->fireMedRumble = "";
			result->fireHighRumble = "";
			result->meleeImpactRumble = convert_rumble(def->meleeImpactRumble, name);
			result->turretBarrelSpinRumble = convert_rumble(def->turretBarrelSpinRumble, name);
			result->szAmmoName = string_or_empty(def->szAmmoName);
			result->szClipName = name;
			result->szSharedAmmoCapName = string_or_empty(def->szSharedAmmoCapName);
			result->szUseHintString = string_or_empty(def->szUseHintString);
			result->dropHintString = string_or_empty(def->dropHintString);
			result->szScript = string_or_empty(def->szScript);
			result->clipSize = asset->iClipSize;
			result->ammoPerShot = std::max(def->iAmmoUsedPerShot, 1);
			result->minAmmoReq = result->ammoPerShot;
			result->adsZoomFov = asset->fAdsZoomFov;
			result->adsTransInTime = asset->iAdsTransInTime;
			result->adsTransInFromSprintTime = asset->iAdsTransInTime;
			result->adsTransOutTime = asset->iAdsTransOutTime;
			result->adsViewKickCenterSpeed = asset->fAdsViewKickCenterSpeed;
			result->hipViewKickCenterSpeed = asset->fHipViewKickCenterSpeed;
			result->ammoDropStockMax = asset->ammoDropStockMax;
			result->adsDofStart = asset->adsDofStart;
			result->adsDofEnd = asset->adsDofEnd;
			result->motionTracker = asset->motionTracker;
			result->hipSpreadSlideMax = def->slideSpreadMax;
			result->player_meleeRange = def->playerMeleeRangeStanding;
			result->rifleBullet = def->bRifleBullet;
			result->boltAction = def->bBoltAction;
			result->rechamberWhileAds = def->bRechamberWhileAds;
			result->bulletExplosiveDamage = def->bBulletExplosiveDamage;
			result->cookOffHold = def->bCookOffHold;
			result->clipOnly = def->bClipOnly;
			result->noPartialReload = def->bNoPartialReload;
			result->segmentedReload = def->bSegmentedReload;
			result->projImpactExplode = def->bProjImpactExplode;
			result->projTrajectoryEvents = def->bProjTrajectoryEvents;
			result->projWhizByEnabled = def->bProjWhizByEnabled;
			result->bobVerticalFactor = 1.0f;
			result->bobHorizontalFactor = 1.0f;
			result->bobViewVerticalFactor = 1.0f;
			result->bobViewHorizontalFactor = 1.0f;
			result->viewKickScale = 1.0f;
			result->posProneMoveRate = def->fPosProneMoveRate > 0.0f ? def->fPosProneMoveRate : result->weapClass == target::WEAPCLASS_GRENADE ? 10.0f : 5.0f;
			result->posProneRotRate = def->fPosProneRotRate > 0.0f ? def->fPosProneRotRate : result->weapClass == target::WEAPCLASS_GRENADE ? 10.0f : 6.0f;
			result->aim_automelee_range = 128.0f;
			result->adsDofPhysicalFstop = result->weapClass == target::WEAPCLASS_SNIPER ? 512.0f : 45.0f;
			result->adsDofPhysicalFocusDistance = 10.0f;

			result->parallelBounce = convert_bounce(def->parallelBounce, allocator);
			result->perpendicularBounce = convert_bounce(def->perpendicularBounce, allocator);
			result->locationDamageMultipliers = allocator.allocate_array<float>(22);
			if (def->locationDamageMultipliers)
			{
				std::memcpy(result->locationDamageMultipliers, def->locationDamageMultipliers, sizeof(float) * 22);
			}

			convert_damage(def, result);
			convert_accuracy_graph(def, result, allocator);

#define COPY(__h1__, __iw7__) result->__h1__ = def->__iw7__;
			COPY(burstFireCooldown, burstFireCooldown);
			COPY(reticleCenterSize, iReticleCenterSize);
			COPY(reticleSideSize, iReticleSideSize);
			COPY(reticleMinOfs, iReticleMinOfs);
			COPY(posMoveRate, fPosMoveRate);
			COPY(standMoveMinSpeed, fStandMoveMinSpeed);
			COPY(duckedMoveMinSpeed, fDuckedMoveMinSpeed);
			COPY(proneMoveMinSpeed, fProneMoveMinSpeed);
			COPY(posRotRate, fPosRotRate);
			COPY(startAmmo, iStartAmmo);
			COPY(maxAmmo, iMaxAmmo);
			COPY(shotCount, shotCount);
			COPY(sharedAmmoCap, iSharedAmmoCap);
			COPY(autoAimRange, autoAimRange);
			COPY(aimAssistRange, aimAssistRange);
			COPY(aimAssistRangeAds, aimAssistRangeAds);
			COPY(aimPadding, aimPadding);
			COPY(enemyCrosshairRange, enemyCrosshairRange);
			COPY(moveSpeedScale, moveSpeedScale);
			COPY(adsMoveSpeedScale, adsMoveSpeedScale);
			COPY(sprintDurationScale, sprintDurationScale);
			COPY(adsZoomInFrac, fAdsZoomInFrac);
			COPY(adsZoomOutFrac, fAdsZoomOutFrac);
			COPY(adsBobFactor, fAdsBobFactor);
			COPY(adsViewBobMult, fAdsViewBobMult);
			COPY(hipSpreadStandMin, fHipSpreadStandMin);
			COPY(hipSpreadDuckedMin, fHipSpreadDuckedMin);
			COPY(hipSpreadProneMin, fHipSpreadProneMin);
			COPY(hipSpreadStandMax, hipSpreadStandMax);
			COPY(hipSpreadSprintMax, hipSpreadSprintMax);
			COPY(hipSpreadDuckedMax, hipSpreadDuckedMax);
			COPY(hipSpreadProneMax, hipSpreadProneMax);
			COPY(hipSpreadDecayRate, fHipSpreadDecayRate);
			COPY(hipSpreadFireAdd, fHipSpreadFireAdd);
			COPY(hipSpreadTurnAdd, fHipSpreadTurnAdd);
			COPY(hipSpreadMoveAdd, fHipSpreadMoveAdd);
			COPY(hipSpreadDuckedDecay, fHipSpreadDuckedDecay);
			COPY(hipSpreadProneDecay, fHipSpreadProneDecay);
			COPY(hipReticleSidePos, fHipReticleSidePos);
			COPY(adsIdleAmount, fAdsIdleAmount);
			COPY(hipIdleAmount, fHipIdleAmount);
			COPY(adsIdleSpeed, adsIdleSpeed);
			COPY(hipIdleSpeed, hipIdleSpeed);
			COPY(idleCrouchFactor, fIdleCrouchFactor);
			COPY(idleProneFactor, fIdleProneFactor);
			COPY(gunMaxPitch, fGunMaxPitch);
			COPY(gunMaxYaw, fGunMaxYaw);
			COPY(adsIdleLerpStartTime, adsIdleLerpStartTime);
			COPY(adsIdleLerpTime, adsIdleLerpTime);
			COPY(swayMaxAngleSteadyAim, swayMaxAngleSteadyAim);
			COPY(swayMaxAngle, swayMaxAngle);
			COPY(swayLerpSpeed, swayLerpSpeed);
			COPY(swayPitchScale, swayPitchScale);
			COPY(swayYawScale, swayYawScale);
			COPY(swayHorizScale, swayHorizScale);
			COPY(swayVertScale, swayVertScale);
			COPY(swayShellShockScale, swayShellShockScale);
			COPY(adsSwayMaxAngle, adsSwayMaxAngle);
			COPY(adsSwayLerpSpeed, adsSwayLerpSpeed);
			COPY(adsSwayPitchScale, adsSwayPitchScale);
			COPY(adsSwayYawScale, adsSwayYawScale);
			COPY(adsSwayHorizScale, adsSwayHorizScale);
			COPY(adsSwayVertScale, adsSwayVertScale);
			COPY(adsFireAnimFrac, adsFireAnimFrac);
			COPY(dualWieldViewModelOffset, dualWieldViewModelOffset);
			COPY(scopeDriftDelay, fScopeDriftDelay);
			COPY(scopeDriftLerpInTime, fScopeDriftLerpInTime);
			COPY(scopeDriftSteadyTime, fScopeDriftSteadyTime);
			COPY(scopeDriftLerpOutTime, fScopeDriftLerpOutTime);
			COPY(scopeDriftSteadyFactor, fScopeDriftSteadyFactor);
			COPY(scopeDriftUnsteadyFactor, fScopeDriftUnsteadyFactor);
			COPY(reloadAmmoAdd, iReloadAmmoAdd);
			COPY(reloadStartAdd, iReloadStartAdd);
			COPY(ammoDropStockMin, ammoDropStockMin);
			COPY(ammoDropClipPercentMin, ammoDropClipPercentMin);
			COPY(ammoDropClipPercentMax, ammoDropClipPercentMax);
			COPY(explosionRadius, iExplosionRadius);
			COPY(explosionRadiusMin, iExplosionRadiusMin);
			COPY(explosionInnerDamage, iExplosionInnerDamage);
			COPY(explosionOuterDamage, iExplosionOuterDamage);
			COPY(damageConeAngle, damageConeAngle);
			COPY(bulletExplDmgMult, bulletExplDmgMult);
			COPY(bulletExplRadiusMult, bulletExplRadiusMult);
			COPY(projectileSpeed, iProjectileSpeed);
			COPY(projectileSpeedUp, iProjectileSpeedUp);
			COPY(projectileSpeedForward, iProjectileSpeedForward);
			COPY(projectileActivateDist, iProjectileActivateDist);
			COPY(projLifetime, projLifetime);
			COPY(timeToAccelerate, timeToAccelerate);
			COPY(projectileCurvature, projectileCurvature);
			COPY(lowAmmoWarningThreshold, lowAmmoWarningThreshold);
			COPY(ricochetChance, ricochetChance);
			COPY(riotShieldHealth, riotShieldHealth);
			COPY(riotShieldDamageMult, riotShieldDamageMult);
			COPY(maxSteeringAccel, maxSteeringAccel);
			COPY(projIgnitionDelay, projIgnitionDelay);
			COPY(adsAimPitch, fAdsAimPitch);
			COPY(adsCrosshairInFrac, fAdsCrosshairInFrac);
			COPY(adsCrosshairOutFrac, fAdsCrosshairOutFrac);
			COPY(adsShouldShowCrosshair, adsShouldShowCrosshair);
			COPY(adsGunKickReducedKickBullets, adsGunKickReducedKickBullets);
			COPY(adsGunKickReducedKickPercent, adsGunKickReducedKickPercent);
			COPY(adsGunKickPitchMin, fAdsGunKickPitchMin);
			COPY(adsGunKickPitchMax, fAdsGunKickPitchMax);
			COPY(adsGunKickYawMin, fAdsGunKickYawMin);
			COPY(adsGunKickYawMax, fAdsGunKickYawMax);
			COPY(adsGunKickMagMin, fAdsGunKickMagMin);
			COPY(adsGunKickAccel, fAdsGunKickAccel);
			COPY(adsGunKickSpeedMax, fAdsGunKickSpeedMax);
			COPY(adsGunKickSpeedDecay, fAdsGunKickSpeedDecay);
			COPY(adsGunKickStaticDecay, fAdsGunKickStaticDecay);
			COPY(adsViewKickPitchMin, fAdsViewKickPitchMin);
			COPY(adsViewKickPitchMax, fAdsViewKickPitchMax);
			COPY(adsViewKickYawMin, fAdsViewKickYawMin);
			COPY(adsViewKickYawMax, fAdsViewKickYawMax);
			COPY(adsViewKickMagMin, fAdsViewKickMagMin);
			COPY(adsViewScatterMin, fAdsViewScatterMin);
			COPY(adsViewScatterMax, fAdsViewScatterMax);
			COPY(adsSpread, fAdsSpread);
			COPY(hipGunKickReducedKickBullets, hipGunKickReducedKickBullets);
			COPY(hipGunKickReducedKickPercent, hipGunKickReducedKickPercent);
			COPY(hipGunKickPitchMin, fHipGunKickPitchMin);
			COPY(hipGunKickPitchMax, fHipGunKickPitchMax);
			COPY(hipGunKickYawMin, fHipGunKickYawMin);
			COPY(hipGunKickYawMax, fHipGunKickYawMax);
			COPY(hipGunKickMagMin, fHipGunKickMagMin);
			COPY(hipGunKickAccel, fHipGunKickAccel);
			COPY(hipGunKickSpeedMax, fHipGunKickSpeedMax);
			COPY(hipGunKickSpeedDecay, fHipGunKickSpeedDecay);
			COPY(hipGunKickStaticDecay, fHipGunKickStaticDecay);
			COPY(hipViewKickPitchMin, fHipViewKickPitchMin);
			COPY(hipViewKickPitchMax, fHipViewKickPitchMax);
			COPY(hipViewKickYawMin, fHipViewKickYawMin);
			COPY(hipViewKickYawMax, fHipViewKickYawMax);
			COPY(hipViewKickMagMin, fHipViewKickMagMin);
			COPY(hipViewScatterMin, fHipViewScatterMin);
			COPY(hipViewScatterMax, fHipViewScatterMax);
			COPY(positionReloadTransTime, iPositionReloadTransTime);
			COPY(fightDist, fightDist);
			COPY(maxDist, maxDist);
			COPY(leftArc, leftArc);
			COPY(rightArc, rightArc);
			COPY(topArc, topArc);
			COPY(bottomArc, bottomArc);
			COPY(accuracy, accuracy);
			COPY(aiSpread, aiSpread);
			COPY(playerSpread, playerSpread);
			COPY(pitchConvergenceTime, pitchConvergenceTime);
			COPY(yawConvergenceTime, yawConvergenceTime);
			COPY(suppressTime, suppressTime);
			COPY(maxRange, maxRange);
			COPY(animHorRotateInc, fAnimHorRotateInc);
			COPY(playerPositionDist, fPlayerPositionDist);
			COPY(horizViewJitter, horizViewJitter);
			COPY(vertViewJitter, vertViewJitter);
			COPY(scanSpeed, scanSpeed);
			COPY(scanAccel, scanAccel);
			COPY(scanPauseTime, scanPauseTime);
			COPY(destabilizationRateTime, destabilizationRateTime);
			COPY(destabilizationCurvatureMax, destabilizationCurvatureMax);
			COPY(destabilizeDistance, destabilizeDistance);
			COPY(turretADSTime, turretADSTime);
			COPY(turretFov, turretFov);
			COPY(turretFovADS, turretFovADS);
			COPY(turretScopeZoomRate, turretScopeZoomRate);
			COPY(turretScopeZoomMin, turretScopeZoomMin);
			COPY(turretScopeZoomMax, turretScopeZoomMax);
			COPY(overheatUpRate, turretOverheatUpRate);
			COPY(overheatDownRate, turretOverheatDownRate);
			COPY(overheatPenalty, turretOverheatPenalty);
			COPY(turretBarrelSpinSpeed, turretBarrelSpinSpeed);
			COPY(turretBarrelSpinUpTime, turretBarrelSpinUpTime);
			COPY(turretBarrelSpinDownTime, turretBarrelSpinDownTime);
			COPY(aim_automelee_lerp, aim_automelee_lerp);
			COPY(aim_automelee_region_height, aim_automelee_region_height);
			COPY(aim_automelee_region_width, aim_automelee_region_width);
			COPY(player_meleeHeight, player_meleeHeight);
			COPY(player_meleeWidth, player_meleeWidth);
			COPY(changedFireTime, changedFireTime);
			COPY(changedFireTimeNumBullets, changedFireTimeNumBullets);
			COPY(turretADSEnabled, turretADSEnabled);
			COPY(knifeAlwaysAttached, knifeAlwaysAttached);
			COPY(meleeOverrideValues, meleeOverrideValues);
			COPY(riotShieldEnableDamage, riotShieldEnableDamage);
			COPY(sharedAmmo, sharedAmmo);
			COPY(lockonSupported, lockonSupported);
			COPY(requireLockonToFire, requireLockonToFire);
			COPY(isAirburstWeapon, isAirburstWeapon);
			COPY(bigExplosion, bigExplosion);
			COPY(noAdsWhenMagEmpty, noAdsWhenMagEmpty);
			COPY(avoidDropCleanup, avoidDropCleanup);
			COPY(inheritsPerks, inheritsPerks);
			COPY(crosshairColorChange, crosshairColorChange);
			COPY(armorPiercing, armorPiercing);
			COPY(aimDownSight, aimDownSight);
			COPY(canHoldBreath, canHoldBreath);
			COPY(meleeOnly, meleeOnly);
			COPY(canVariableZoom, canVariableZoom);
			COPY(reticleSpin45, reticleSpin45);
			COPY(noAmmoPickup, noAmmoPickup);
			COPY(disableSwitchToWhenEmpty, disableSwitchToWhenEmpty);
			COPY(suppressAmmoReserveDisplay, suppressAmmoReserveDisplay);
			COPY(markableViewmodel, markableViewmodel);
			COPY(flipKillIcon, flipKillIcon);
			COPY(blocksProne, blocksProne);
			COPY(silenced, silenced);
			COPY(isRollingGrenade, isRollingGrenade);
			COPY(projExplosionEffectForceNormalUp, projExplosionEffectForceNormalUp);
			COPY(projExplosionEffectInheritParentDirection, projExplosionEffectInheritParentDirection);
			COPY(stickToPlayers, stickToPlayers);
			COPY(stickToVehicles, stickToVehicles);
			COPY(stickToTurrets, stickToTurrets);
			COPY(thrownSideways, thrownSideways);
			COPY(disableFiring, disableFiring);
			COPY(timedDetonation, timedDetonation);
			COPY(holdButtonToThrow, holdButtonToThrow);
			COPY(freezeMovementWhenFiring, freezeMovementWhenFiring);
			COPY(thermalScope, thermalScope);
			COPY(thermalToggle, thermalToggle);
			COPY(outlineEnemies, outlineEnemies);
			COPY(altModeSameWeapon, altModeSameWeapon);
			COPY(turretBarrelSpinEnabled, turretBarrelSpinEnabled);
			COPY(missileConeSoundEnabled, missileConeSoundEnabled);
			COPY(missileConeSoundPitchshiftEnabled, missileConeSoundPitchshiftEnabled);
			COPY(missileConeSoundCrossfadeEnabled, missileConeSoundCrossfadeEnabled);
			COPY(offhandHoldIsCancelable, offhandHoldIsCancelable);
			COPY(doNotAllowAttachmentsToOverrideSpread, doNotAllowAttachmentsToOverrideSpread);
			COPY(useScopeDrift, useScopeDrift);
			COPY(alwaysShatterGlassOnImpact, alwaysShatterGlassOnImpact);
			COPY(oldWeapon, oldWeapon);
			COPY(reactiveMotionRadiusScale, reactiveMotionRadiusScale);
			COPY(reactiveMotionFrequencyScale, reactiveMotionFrequencyScale);
			COPY(reactiveMotionAmplitudeScale, reactiveMotionAmplitudeScale);
			COPY(reactiveMotionFalloff, reactiveMotionFalloff);
			COPY(reactiveMotionLifetime, reactiveMotionLifetime);
#undef COPY

#define COPY_ARRAY(__h1__, __iw7__) std::memcpy(result->__h1__, def->__iw7__, sizeof(result->__h1__));
			COPY_ARRAY(standMove, vStandMove);
			COPY_ARRAY(standRot, vStandRot);
			COPY_ARRAY(strafeMove, strafeMove);
			COPY_ARRAY(strafeRot, strafeRot);
			COPY_ARRAY(duckedOfs, vDuckedOfs);
			COPY_ARRAY(duckedMove, vDuckedMove);
			COPY_ARRAY(duckedRot, vDuckedRot);
			COPY_ARRAY(proneOfs, vProneOfs);
			COPY_ARRAY(proneMove, vProneMove);
			COPY_ARRAY(proneRot, vProneRot);
			COPY_ARRAY(projectileColor, vProjectileColor);
			COPY_ARRAY(minTurnSpeed, minTurnSpeed);
			COPY_ARRAY(maxTurnSpeed, maxTurnSpeed);
#undef COPY_ARRAY

			return result;
		}
	}

	void dump(WeaponCompleteDef* asset)
	{
		if (!asset || !asset->weapDef)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto gun_reticle = convert_gun_reticle(asset, find_loaded(ASSET_TYPE_XMODEL, asset->weapDef->gunXModel));
		const auto converted = convert(asset, gun_reticle ? &*gun_reticle : nullptr, allocator);
		const auto attachments = convert_attachments(asset, converted, gun_reticle ? &*gun_reticle : nullptr, allocator);
		converted->numAttachments = static_cast<unsigned char>(attachments.size());
		converted->attachments = allocator.allocate_array<target::WeaponAttachment*>(attachments.size());
		for (auto i = 0u; i < attachments.size(); i++)
		{
			zonetool::h1::weapon_attachment::dump(attachments[i]);
			add_csv_row("attachment", attachments[i]->szInternalName);
			converted->attachments[i] = allocator.allocate<target::WeaponAttachment>();
			converted->attachments[i]->szInternalName = attachments[i]->szInternalName;
		}

		zonetool::h1::weapon_def::dump(converted);
		add_csv_row("weapon", asset->szInternalName);
	}
}
