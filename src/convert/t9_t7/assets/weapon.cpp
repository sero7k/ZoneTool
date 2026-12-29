#include <std_include.hpp>
#include "attachment.hpp"
#include "bone_names.hpp"
#include "fx.hpp"
#include "image.hpp"
#include "material.hpp"
#include "script.hpp"
#include "sound.hpp"
#include "weapon.hpp"
#include "weapon_anim.hpp"
#include "weapon_camo.hpp"
#include "weapon_fields.hpp"
#include "weapon_recoil.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <formats/csv.hpp>
#include <t9/zone/loader.hpp>

#include <utils/string.hpp>

#include <utils/flags.hpp>

namespace zonetool::t9::converter::t7::weapon
{
	namespace
	{
		namespace target = zonetool::t7;

		using stock_weapons = std::vector<const target::WeaponVariantDef*>;

		constexpr auto source_anim_count = 404u;
		constexpr auto attachment_count = 64u;
		constexpr auto attachment_unique_count = 128u;
		constexpr auto attached_model_count = 5u;
		constexpr auto scope_focal_length = 40.0f; // stock: snipers 42 to 60, all others up to 26
		constexpr auto source_hide_tag_count = 64u;
		constexpr auto target_hide_tag_count = 32u;

		constexpr auto inspect_anim = 315u;
		constexpr std::uint32_t raise_anims[] = {50, 51, 57};

		constexpr std::uint32_t stock_move_anims[] = {72, 73, 74, 183}; // sprint, walk

		constexpr anim_slot anim_slots[] =
		{
			{169, 1}, // idle
			{180, 4}, // fire
			{186, 7}, {187, 6}, {191, 9}, // hold, quick toss, cancel
			{197, 10}, // last shot
			{198, 11}, // rechamber
			{199, 12}, {203, 13}, {204, 14}, {205, 15}, // melee, miss, empty, power
			{216, 20}, {217, 21}, {219, 23}, {220, 24}, {221, 25}, // melee charge, fatal, hit, miss, from above
			{236, 40}, {238, 41}, {240, 42}, {242, 43}, {244, 44}, // reload, empty, start, end, quick
			{252, 50}, {256, 51}, {258, 52}, {264, 57}, {265, 58}, // raise, first raise, drop, quick raise, quick drop
			{287, 84}, {288, 85}, {289, 86}, {290, 87}, {291, 88}, {292, 89}, // crawl
			{300, 104}, {305, 106}, {310, 108}, // aimed fire, last shot, rechamber
			{330, 109}, {331, 110}, {332, 111}, {333, 112}, // slide in, in from the air, loop, out
			{385, 173}, {386, 174}, // aim up, down
			{43, 177}, {45, 179}, {49, 181}, // jump, land, fall
		};

		template <typename F>
		stock_weapons find_stock_weapons(const WeaponTunables& source, const F& is_match)
		{
			const auto slot = source.offhandSlot == 5 ? 2 : source.offhandSlot; // slot 5 is the specialist in BO3
			stock_weapons result;
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_WEAPON))
			{
				const auto* weapon = static_cast<const target::WeaponVariantDef*>(header);
				const auto* def = weapon->weapDef;
				if (def && std::string_view(weapon->name).ends_with("_mp") && is_match(*def) && def->inventoryType == source.inventoryType
					&& (slot || def->weaponType == target::WEAPTYPE_MELEE || def->aimDownSight) // no rockets of killstreaks
					&& (!def->DualWieldWeapon || !*def->DualWieldWeapon) && def->offhandSlot == slot
					&& (weapon->adsZoom1_focalLength > scope_focal_length) == (source.adsZoom1FocalLength > scope_focal_length)
					&& weapon->attachments && weapon->attachmentUniques)
				{
					result.push_back(weapon);
				}
			}

			const auto has_attachments = [](const target::WeaponVariantDef* weapon) { return weapon->attachmentUniques[0] != nullptr; };
			if (std::ranges::any_of(result, has_attachments))
			{
				std::erase_if(result, std::not_fn(has_attachments));
			}
			else
			{
				std::erase_if(result, [](const target::WeaponVariantDef* weapon) { return weapon->weapDef->nonStowedWeapon; }); // bare hands
			}

			std::ranges::stable_partition(result, [&](const target::WeaponVariantDef* weapon) { return weapon->weapDef->fireType == source.fireType; });
			return result;
		}

		stock_weapons find_type(const WeaponTunables& source) // bullet weapons and equipment take all from their class
		{
			const auto has_type = source.weaponType == target::WEAPTYPE_PROJECTILE || source.weaponType == target::WEAPTYPE_MELEE;
			return has_type ? find_stock_weapons(source, [&](const target::WeaponDef& def) { return def.weaponType == source.weaponType; }) : stock_weapons{};
		}

		constexpr std::pair<std::string_view, const char*> equipment_twins[] =
		{
			{"frag_grenade", "frag_grenade_mp"},
			{"eq_sticky_grenade", "sticky_grenade_mp"},
			{"eq_molotov", "incendiary_grenade_mp"},
			{"molotov_fire", "incendiary_fire_mp"},
			{"molotov_fire_small", "incendiary_fire_mp"},
			{"molotov_fire_tall", "incendiary_fire_mp"},
			{"molotov_fire_wall", "incendiary_fire_mp"},
			{"molotov_steam", "incendiary_fire_mp"},
			{"satchel_charge", "satchel_charge_mp"},
			{"hatchet", "hatchet_mp"},
			{"eq_slow_grenade", "concussion_grenade_mp"},
			{"eq_flash_grenade", "flash_grenade_mp"},
			{"willy_pete", "willy_pete_mp"},
			{"nightingale", "willy_pete_mp"},
			{"land_mine", "bouncingbetty_mp"},
			{"tear_gas", "bouncingbetty_mp"},
			{"listening_device", "trophy_system_mp"},
			{"trophy_system", "trophy_system_mp"},
			{"gadget_jammer", "trophy_system_mp"},
			{"gadget_supplypod", "trophy_system_mp"},
			{"missile_turret", "trophy_system_mp"},
		};

		const target::WeaponVariantDef* find_equipment_twin(const XHash& name) // the stock scripts know the behavior of the twin
		{
			const auto twin = std::ranges::find(equipment_twins, xhash_name(name), &std::pair<std::string_view, const char*>::first);
			return twin != std::end(equipment_twins)
				? material::find_stock_asset<target::WeaponVariantDef>(target::ASSET_TYPE_WEAPON, xhash(twin->second)) : nullptr;
		}

		stock_weapons find_class(const WeaponTunables& source)
		{
			auto result = find_stock_weapons(source, [&](const target::WeaponDef& def) { return def.weaponClass == source.weapClass; });
			return result.empty() ? find_type(source) : result;
		}

		template <typename T>
		T get_median(std::vector<T> values)
		{
			const auto middle = values.begin() + values.size() / 2;
			std::ranges::nth_element(values, middle);
			return *middle;
		}

		template <typename T, typename Fields, typename F>
		void fill_medians(const stock_weapons& stock, T& output, const Fields& fields, const F& get_source)
		{
			for (const auto field : fields)
			{
				using value_type = std::remove_cvref_t<decltype(output.*field)>;
				std::vector<std::conditional_t<std::is_same_v<value_type, bool>, std::uint8_t, value_type>> values;
				for (const auto* weapon : stock)
				{
					values.push_back(get_source(weapon).*field);
				}

				output.*field = static_cast<value_type>(get_median(values));
			}
		}

		void fill_from_class(const stock_weapons& stock, target::WeaponVariantDef& converted)
		{
			const auto get_def = [](const target::WeaponVariantDef* weapon) -> const target::WeaponDef& { return *weapon->weapDef; };
			const auto get_variant = [](const target::WeaponVariantDef* weapon) -> const target::WeaponVariantDef& { return *weapon; };
			fill_medians(stock, *converted.weapDef, weapon_fields::def_ints, get_def);
			fill_medians(stock, *converted.weapDef, weapon_fields::def_floats, get_def);
			fill_medians(stock, *converted.weapDef, weapon_fields::def_bools, get_def);
			if (stock[0]->weapDef->offhandSlot)
			{
				fill_medians(stock, *converted.weapDef, weapon_fields::equipment_ints, get_def);
				fill_medians(stock, *converted.weapDef, weapon_fields::equipment_floats, get_def);
				fill_medians(stock, *converted.weapDef, weapon_fields::equipment_bools, get_def);
			}

			fill_medians(stock, converted, weapon_fields::variant_ints, get_variant);
			fill_medians(stock, converted, weapon_fields::variant_floats, get_variant);
			fill_medians(stock, converted, weapon_fields::variant_bools, get_variant);
		}

		void fill_from_type(const stock_weapons& stock, target::WeaponDef& def)
		{
			const auto get_def = [](const target::WeaponVariantDef* weapon) -> const target::WeaponDef& { return *weapon->weapDef; };
			def.weaponType = stock[0]->weapDef->weaponType;
			if (def.weaponType == target::WEAPTYPE_PROJECTILE)
			{
				fill_medians(stock, def, weapon_fields::projectile_ints, get_def);
				fill_medians(stock, def, weapon_fields::projectile_floats, get_def);
				fill_medians(stock, def, weapon_fields::projectile_bools, get_def);
			}
			else if (def.weaponType == target::WEAPTYPE_MELEE)
			{
				fill_medians(stock, def, weapon_fields::melee_ints, get_def);
				fill_medians(stock, def, weapon_fields::melee_bools, get_def);
			}
		}

		void convert_numbers(const WeaponTunables& source, const WeaponStyleSettings& style, target::WeaponVariantDef& converted)
		{
			auto& def = *converted.weapDef;
			def.weaponClass = source.weapClass;
			def.fireType = source.fireType;
			def.inventoryType = source.inventoryType;

			def.damage = style.damage[0];
			def.damage2 = style.damage[1];
			def.damage3 = style.damage[2];
			def.damage4 = style.damage[3];
			def.damage5 = style.damage[4];
			def.minDamage = style.damage[5];
			def.maxDamageRange = style.damageRange[0];
			def.damageRange2 = style.damageRange[1];
			def.damageRange3 = style.damageRange[2];
			def.damageRange4 = style.damageRange[3];
			def.damageRange5 = style.damageRange[4];
			def.minDamageRange = style.damageRange[5];
			def.shotCount = style.shotCount;
			def.playerDamage = style.playerDamage;
			def.multishotBaseDamage1 = style.multishotBaseDamage[0];
			def.multishotBaseDamage2 = style.multishotBaseDamage[1];
			def.multishotBaseDamage3 = style.multishotBaseDamage[2];
			def.multishotBaseDamage4 = style.multishotBaseDamage[3];
			def.multishotBaseDamage5 = style.multishotBaseDamage[4];
			def.multishotBaseDamage6 = style.multishotBaseDamage[5];
			def.multishotBaseDamageRange1 = style.multishotBaseDamageRange[0];
			def.multishotBaseDamageRange2 = style.multishotBaseDamageRange[1];
			def.multishotBaseDamageRange3 = style.multishotBaseDamageRange[2];
			def.multishotBaseDamageRange4 = style.multishotBaseDamageRange[3];
			def.multishotBaseDamageRange5 = style.multishotBaseDamageRange[4];
			def.multishotBaseDamageRange6 = style.multishotBaseDamageRange[5];
			def.meleeDamage = style.meleeDamage;
			def.meleeFromBehindDamage = style.meleeFromBehindDamage;
			def.meleePowerDamage = style.meleePowerDamage;
			def.meleePowerDamageLeft = style.meleePowerDamageLeft;
			def.aimAssistRange = style.aimAssistRange;
			converted.aimAssistRangeAds = style.aimAssistRangeAds;
			def.startAmmo = style.startAmmo;
			def.maxAmmo = style.maxAmmo;
			def.ammoCountClipRelative = style.ammoCountClipRelative;
			converted.clipSize = style.clipSize;

			def.moveSpeedScale = source.moveSpeedScale;
			def.adsMoveSpeedScale = source.adsMoveSpeedScale;
			def.firingSpeedScale = source.firingSpeedScale;
			def.boltAction = source.boltAction;
			converted.silenced = source.silenced;

			def.fireTime = source.fireTime;
			def.burstCount = source.burstCount;
			def.burstFireDelay = source.burstFireDelay;
			def.rechamberTime = source.rechamberTime;
			def.rechamberBoltTime = source.rechamberBoltTime;
			def.raiseTime = source.raiseTime;
			def.dropTime = source.dropTime;
			def.firstRaiseTime = source.firstRaiseTime;
			def.emptyRaiseTime = source.emptyRaiseTime;
			def.emptyDropTime = source.emptyDropTime;
			def.lastFireTime = source.lastFireTime;
			def.meleeTime = source.meleeTime;
			if (source.weaponType != target::WEAPTYPE_MELEE) // one swing for all, stock guns have equal times too
			{
				def.meleeChargeTime = source.meleeTime;
				def.meleeChargeTimeAbove = source.meleeTime;
			}

			def.adsFire = source.adsFire;
			def.sprintInTime = source.superSprintInTime ? source.superSprintInTime : source.sprintInTime;
			def.sprintLoopTime = source.sprintLoopTime;
			def.sprintOutTime = source.sprintOutTime;
			def.slideInTime = source.slideInTime;
			def.slideLoopTime = source.slideLoopTime;
			def.slideOutTime = source.slideOutTime;
			def.reloadAddTime = source.reloadAddTime;
			def.reloadEmptyAddTime = source.reloadEmptyAddTime;
			def.reloadQuickAddTime = source.reloadQuickAddTime;
			def.reloadQuickEmptyAddTime = source.reloadQuickEmptyAddTime;
			def.reloadStartTime = source.reloadStartTime;
			def.reloadStartAddTime = source.reloadStartAddTime;
			def.reloadEndTime = source.reloadEndTime;
			converted.reloadTime = source.reloadTime;
			converted.reloadEmptyTime = source.reloadEmptyTime;
			converted.reloadQuickTime = source.reloadQuickTime;
			converted.reloadQuickEmptyTime = source.reloadQuickEmptyTime;
			converted.adsTransInTime = source.adsTransInTime;
			converted.adsTransOutTime = source.adsTransOutTime;
			const auto get_rate = [](const std::int32_t time) { return time > 0 ? 1.0f / static_cast<float>(time) : 1.0f / 300.0f; }; // stock value without a time
			converted.adsTransInRate = get_rate(source.adsTransInTime);
			converted.adsTransOutRate = get_rate(source.adsTransOutTime);

			converted.adsZoom1_focalLength = source.adsZoom1FocalLength;
			converted.adsZoom1_fStop = source.adsZoom1FStop;
			converted.adsZoom2_focalLength = source.adsZoom2FocalLength;
			converted.adsZoom2_fStop = source.adsZoom2FStop;
			converted.adsZoom3_focalLength = source.adsZoom3FocalLength;
			converted.adsZoom3_fStop = source.adsZoom3FStop;
			converted.adsZoomInFrac = source.adsZoomInFrac;
			converted.adsZoomOutFrac = source.adsZoomOutFrac;

			def.hipSpreadStandMin = source.hipSpreadStandMin;
			def.hipSpreadDuckedMin = source.hipSpreadDuckedMin;
			def.hipSpreadProneMin = source.hipSpreadProneMin;
			def.hipSpreadSlideMin = source.hipSpreadSlideMin;
			def.hipSpreadMax = source.hipSpreadMax;
			def.hipSpreadDuckedMax = source.hipSpreadDuckedMax;
			def.hipSpreadProneMax = source.hipSpreadProneMax;
			def.hipSpreadSlideMax = source.hipSpreadSlideMax;
			def.hipSpreadDecayRate = source.hipSpreadDecayRate;
			def.hipSpreadDuckedDecay = source.hipSpreadDuckedDecay;
			def.hipSpreadProneDecay = source.hipSpreadProneDecay;
			def.fHipSpreadSlideDecay = source.hipSpreadSlideDecay;
			def.hipSpreadFireAdd = source.hipSpreadFireAdd;
			def.hipSpreadTurnAdd = source.hipSpreadTurnAdd;
			def.hipSpreadMoveAdd = source.hipSpreadMoveAdd;
			def.hipSpreadSprintAdd = source.hipSpreadSprintAdd;
		}

		std::int32_t limit_to_anim(const std::int32_t time, const XAnim* anim)
		{
			return anim && anim->framerate ? std::min(time, static_cast<std::int32_t>(1000.0f * anim->numframes / anim->framerate)) : time;
		}

		void convert_equipment_numbers(const WeaponTunables& source, const target::WeaponDef& stock_def, const std::vector<const XAnim*>& anims, target::WeaponDef& def)
		{
			const auto get_anim = [&](const std::uint32_t slot) -> const XAnim*
			{
				const auto entry = std::ranges::find_if(anim_slots, [&](const auto& value) { return value.target == slot; });
				return entry != std::end(anim_slots) ? anims[entry->source] : nullptr;
			};

			def.weaponClass = stock_def.weaponClass;
			def.inventoryType = stock_def.inventoryType;
			def.explodeOnGround = source.explodeOnGround;
			def.fireDelay = source.fireDelay;
			def.detonateDelay = source.detonateDelay;
			def.detonateTime = source.detonateTime;
			def.quickTossTime = source.quickTossTime;
			def.fireTime = limit_to_anim(source.fireTime, get_anim(4)); // the arms are free after the throw
			def.holdFireTime = limit_to_anim(source.holdFireTime, get_anim(7));
		}

		void make_gadget(const WeaponTunables& source, target::WeaponDef& def) // specialist key, the engine charges it
		{
			def.inventoryType = 6;
			def.offhandClass = 6;
			def.offhandSlot = 5;
			def.gadget_type = 9; // grenade
			def.activate_mode = 0; // hold
			def.weapon_hold_mode = 2; // throw
			def.power_use_type = 2;
			def.power_consume_on_ammo_use = true;
			def.power_init_empty = true;
			def.power_recharge_delay = 0;
			def.power_recharge_delay_max = 0;
			def.power_recharge_rate = source.powerRechargeRate;
			def.power_usable_threshold = 100;
			def.power_usage_rate = 100.0f;
			def.power_flicker_chance = 0.0f;
			def.power_reset_on_team_change = true;
		}

		void convert_projectile(const Weapon& source, const target::WeaponDef& stock_def, target::WeaponDef& def, utils::memory::allocator& allocator)
		{
			const auto& tunables = *source.tunables;
			const auto& style = *source.styles[0].settings;
			def.projExplosionType = tunables.projExplosionType;
			def.projectileSpeed = tunables.projectileSpeed;
			def.projectileSpeedForward = tunables.projectileSpeedForward;
			def.projectileSpeedRelativeUp = tunables.projectileSpeedRelativeUp;
			def.projectileSpeedUp = tunables.projectileSpeedUp;
			def.projectileLifetime = tunables.projectileLifetime;
			def.projImpactExplode = tunables.projImpactExplode;
			def.projImpactExplodeNoSentients = tunables.projImpactExplodeNoSentients;
			def.fuseTime = tunables.fuseTime;
			def.aifuseTime = tunables.aifuseTime;
			def.explosionRadiusMin = style.explosionRadiusMin;
			def.explosionInnerHeight = style.explosionInnerHeight;
			def.explosionInnerDamage = style.explosionInnerDamage;
			def.explosionRadius = style.explosionRadius;
			def.explosionOuterHeight = style.explosionOuterHeight;
			def.explosionOuterDamage = style.explosionOuterDamage;
			def.guidedMissileType = tunables.lockonType ? stock_def.guidedMissileType : 0;
			def.lockonType = tunables.lockonType ? stock_def.lockonType : 0;

			def.projectileModel = convert_model(source.models4[0], allocator);
			def.rocketModel = convert_model(source.models3[4], allocator);
			def.projExplosionEffect = convert_effect(source.effects3[0], allocator);
			def.projTrailEffect = convert_effect(source.effects4[0], allocator);
			for (auto i = 0u; i < std::size(def.underwaterExplosionSurfaceFX0); i++)
			{
				def.underwaterExplosionSurfaceFX0[i] = convert_effect(source.effects5[i + 2], allocator);
			}

			const auto convert = [&](const XHash alias) { return allocator.duplicate_string(sound::add_alias(alias)); };
			def.projectileSound = convert(source.projectileSound);
			def.projectileFireSound = convert(source.projectileFireSound);
			def.whizbySound = convert(source.whizbySound);
			def.projExplosionSound = convert(source.projExplosionSound);
			def.projExplosionSoundPlayer = convert(source.projExplosionSoundPlayer);
			def.projDudSound = convert(source.projDudSound);
			def.projtileRepulsedSound = convert(source.projRepulsedSound);
			if (stock_def.reticleWidget && source.reticleWidget.value && xhash(stock_def.reticleWidget).value == (source.reticleWidget.value & 0x7FFFFFFFFFFFFFFFull))
			{
				def.reticleWidget = stock_def.reticleWidget;
			}
		}

		void convert_recoil(const WeaponTunables& source, target::WeaponVariantDef& converted)
		{
			auto& def = *converted.weapDef;
			def.adsGunKickPitchMin = source.adsGunKickPitchMin;
			def.adsGunKickPitchMax = source.adsGunKickPitchMax;
			def.adsGunKickYawMin = source.adsGunKickYawMin;
			def.adsGunKickYawMax = source.adsGunKickYawMax;
			def.hipGunKickPitchMin = source.hipGunKickPitchMin;
			def.hipGunKickPitchMax = source.hipGunKickPitchMax;
			def.hipGunKickYawMin = source.hipGunKickYawMin;
			def.hipGunKickYawMax = source.hipGunKickYawMax;
			def.gunMaxPitch = source.adsGunMaxPitch; // one limit in BO3; the T9 springs would swing on without rest
			def.gunMaxYaw = source.adsGunMaxYaw;
			def.adsViewKickPitchMin = source.adsViewKickPitchMin;
			def.adsViewKickPitchMax = source.adsViewKickPitchMax;
			def.adsViewKickYawMin = source.adsViewKickYawMin;
			def.adsViewKickYawMax = source.adsViewKickYawMax;
			def.adsViewKickMinMagnitude = source.adsViewKickMinMagnitude;
			def.hipViewKickPitchMin = source.hipViewKickPitchMin;
			def.hipViewKickPitchMax = source.hipViewKickPitchMax;
			def.hipViewKickYawMin = source.hipViewKickYawMin;
			def.hipViewKickYawMax = source.hipViewKickYawMax;
			def.hipViewKickMinMagnitude = source.hipViewKickMinMagnitude;
			converted.adsViewKickCenterSpeed = source.adsViewKickCenterSpeed;
			converted.hipViewKickCenterSpeed = source.hipViewKickCenterSpeed;
			if (const auto kick = weapon_recoil::convert(source, source.adsViewKickCenterSpeed, 1.0f, true))
			{
				def.adsViewKickPitchMin = kick->pitch_min;
				def.adsViewKickPitchMax = kick->pitch_max;
				def.adsViewKickYawMin = kick->yaw_min;
				def.adsViewKickYawMax = kick->yaw_max;
				def.adsViewKickMinMagnitude = 0.0f;
				def.adsRecoilReductionRate = kick->reduced.rate;
				def.adsRecoilReductionLimit = kick->reduced.limit;
				def.adsRecoilReturnRate = 10.0f; // a new burst starts at the full kick
			}

			if (const auto kick = weapon_recoil::convert(source, source.hipViewKickCenterSpeed, std::max(source.hipKickScale, 1.0f), false))
			{
				def.hipViewKickPitchMin = kick->pitch_min;
				def.hipViewKickPitchMax = kick->pitch_max;
				def.hipViewKickYawMin = kick->yaw_min;
				def.hipViewKickYawMax = kick->yaw_max;
				def.hipViewKickMinMagnitude = 0.0f;
			}
		}

		target::TracerDef* convert_tracer(const Tracer* const* source, utils::memory::allocator& allocator)
		{
			const auto* tracer = source ? *source : nullptr;
			if (!tracer)
			{
				return nullptr;
			}

			const auto name = xhash_name(tracer->name);
			const auto* loaded = static_cast<const Tracer*>(db_find_asset(ASSET_TYPE_TRACER, name));
			if (!loaded || !loaded->material)
			{
				ZONETOOL_WARNING("tracer \"%s\" has no material", name.data());
				return nullptr;
			}

			auto* converted = allocator.allocate<target::TracerDef>();
			converted->name = allocator.duplicate_string(name);
			converted->type = static_cast<std::int32_t>(loaded->type);
			converted->drawInterval = loaded->drawInterval;
			converted->speed = loaded->speed;
			converted->beamLength = loaded->beamLength;
			converted->beamWidth = loaded->beamWidth;
			converted->screwRadius = loaded->screwRadius;
			converted->screwDist = loaded->screwDist;
			converted->fadeTime = loaded->fadeTime;
			converted->fadeScale = loaded->fadeScale;
			converted->texRepeatRate = loaded->texRepeatRate;
			converted->curvePoints = 2; // all stock tracers
			converted->curveRadius = 6.0f; // all stock tracers
			std::memcpy(converted->colors, loaded->colors, sizeof(converted->colors));
			converted->material = allocator.allocate<target::Material>();
			converted->material->info.name = allocator.duplicate_string(material::dump_effect(loaded->material, {{1.0f, 1.0f, 1.0f}, 1.0f, material::effect_shape::tracer}));
			if (mark_written(target::ASSET_TYPE_TRACER, name))
			{
				write_asset(target::ASSET_TYPE_TRACER, converted, name);
			}

			return converted;
		}

		void convert_models_and_effects(const Weapon& source, target::WeaponDef& def, utils::memory::allocator& allocator)
		{
			def.gunModel = convert_model(source.models0[0], allocator);
			def.worldModel = convert_model(source.models3[0], allocator);
			def.stowedModel = convert_model(source.models3[2], allocator);
			def.worldClipModel = convert_model(source.models3[3], allocator);
			def.viewFlashEffect = convert_flash({source.effects0[WEAPON_EFFECT_VIEW_GAS], find_third_flash(source, WEAPON_EFFECT_VIEW_UNKNOWN2), source.effects0[WEAPON_EFFECT_VIEW_SMOKE]}, allocator);
			def.worldFlashEffect = convert_flash({source.effects0[WEAPON_EFFECT_WORLD_GAS], find_third_flash(source, WEAPON_EFFECT_WORLD_UNKNOWN5), source.effects0[WEAPON_EFFECT_WORLD_SMOKE]}, allocator);
			def.viewShellEjectEffect = convert_effect(source.effects2[0], allocator);
			def.worldShellEjectEffect = convert_effect(source.effects2[1], allocator);
			def.viewLastShotEjectEffect = convert_effect(source.effects2[2], allocator);
			def.worldLastShotEjectEffect = convert_effect(source.effects2[3], allocator);
			def.tracerType = convert_tracer(source.tracers0, allocator);
			def.enemyTracerType = convert_tracer(source.tracers1, allocator);
		}

		void convert_icons(const Weapon& source, target::WeaponDef& def, utils::memory::allocator& allocator)
		{
			const auto convert = [&](const GfxImage* image) -> target::GfxImage*
			{
				if (!image)
				{
					return nullptr;
				}

				if (!image::dump(image, target::IMG_SEMANTIC_2D))
				{
					ZONETOOL_WARNING("weapon \"%s\": the picture \"%s\" is in no loaded zone", xhash_name(source.name).data(), xhash_name(image->name).data());
					return nullptr;
				}

				auto* reference = allocator.allocate<target::GfxImage>();
				reference->name = allocator.duplicate_string(xhash_name(image->name));
				return reference;
			};

			def.hudIcon = convert(source.images0[0]);
			def.ammoCounterIcon = convert(source.images0[1]); // equipment without it ends the game (0x14275aef4)
		}

		void find_shell_casing(const Weapon& source, const target::WeaponDef& stock_def, target::WeaponDef& def)
		{
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_WEAPON))
			{
				const auto* stock = static_cast<const target::WeaponVariantDef*>(header)->weapDef;
				if (stock && stock->shellCasing && source.shellCasing.value && xhash(stock->shellCasing).value == (source.shellCasing.value & 0x7FFFFFFFFFFFFFFFull))
				{
					def.shellCasing = stock->shellCasing;
					def.shellCasingPlayer = stock->shellCasingPlayer;
					return;
				}
			}

			def.shellCasing = source.shellCasing.value && stock_def.shellCasing ? stock_def.shellCasing : "";
			def.shellCasingPlayer = source.shellCasing.value && stock_def.shellCasingPlayer ? stock_def.shellCasingPlayer : "";
		}

		void convert_sounds(const Weapon& source, const target::WeaponDef& stock_def, target::WeaponDef& def, utils::memory::allocator& allocator)
		{
			for (const auto field : weapon_fields::def_strings)
			{
				def.*field = "";
			}

			const auto convert = [&](const XHash alias) { return allocator.duplicate_string(sound::add_alias(alias)); };
			def.fireSound = convert(source.fireSound);
			def.fireSoundPlayer = convert(source.fireSoundPlayer);
			def.fireBurstSound = convert(source.fireBurstSound);
			def.fireBurstSoundPlayer = convert(source.fireBurstSoundPlayer);
			def.loopFireSound = convert(source.loopFireSound);
			def.loopFireSoundPlayer = convert(source.loopFireSoundPlayer);
			def.loopFireEndSound = convert(source.loopFireEndSound);
			def.loopFireEndSoundPlayer = convert(source.loopFireEndSoundPlayer);
			if (source.loopFireSound.value || source.fireBurstSound.value)
			{
				def.killcamStartFireSound = convert(source.killcamStartFireSound);
				def.killcamStartFireSoundPlayer = convert(source.killcamStartFireSoundPlayer);
			}

			def.emptyFireSound = convert(source.emptyFireSound);
			def.emptyFireSoundPlayer = convert(source.emptyFireSoundPlayer);
			find_shell_casing(source, stock_def, def);
		}

		void fill_fire_type(const stock_weapons& stock, target::WeaponDef& def)
		{
			const auto same = std::ranges::find_if(stock, [&](const target::WeaponVariantDef* weapon)
			{
				return weapon->weapDef->fireType == def.fireType && weapon->weapDef->boltAction == def.boltAction;
			});

			const auto& stock_def = *(same != stock.end() ? *same : stock[0])->weapDef;
			def.fireTypeIcon = stock_def.fireTypeIcon;
			def.fireTypeString = stock_def.fireTypeString;
		}

		void fill_references(const target::WeaponVariantDef& stock, target::WeaponVariantDef& converted, utils::memory::allocator& allocator)
		{
			auto& def = *converted.weapDef;
			const auto& stock_def = *stock.weapDef;
			def.viewmodelTag = stock_def.viewmodelTag;
			def.stowedModelTag = stock_def.stowedModelTag;
			def.worldModelTagRight = stock_def.worldModelTagRight;
			def.worldModelTagLeft = stock_def.worldModelTagLeft;
			def.reticleSide = stock_def.reticleSide;
			def.underwaterTracerType = stock_def.underwaterTracerType;
			def.aiVsAiAccuracyGraph = stock_def.aiVsAiAccuracyGraph;
			def.aiVsPlayerAccuracyGraph = stock_def.aiVsPlayerAccuracyGraph;
			def.unknown1300Count = stock_def.unknown1300Count;
			def.unknown1304Count = stock_def.unknown1304Count;
			def.unknown12E0 = stock_def.unknown12E0;
			def.unknown12E8 = stock_def.unknown12E8;
			def.unknown12F0 = stock_def.unknown12F0;
			def.unknown12F8 = stock_def.unknown12F8;
			def.unknown1198 = stock_def.unknown1198;
			def.unknown11A0 = stock_def.unknown11A0;
			def.unknown13B0 = stock_def.unknown13B0;
			converted.unknown264 = stock.unknown264;
			converted.unknown268 = stock.unknown268;

			converted.attachments = allocator.allocate_array<target::WeaponAttachment*>(attachment_count);
			converted.attachments[0] = stock.attachments[0];
			converted.attachmentUniques = allocator.allocate_array<target::WeaponAttachmentUnique*>(attachment_unique_count);
			converted.attachmentUniques[0] = stock.attachmentUniques[0]; // neutral values
		}

		void convert_attached_models(const Weapon& source, target::WeaponVariantDef& converted, utils::memory::allocator& allocator)
		{
			converted.attachViewModels = allocator.allocate_array<target::XModel*>(attached_model_count);
			converted.attachWorldModels = allocator.allocate_array<target::XModel*>(attached_model_count);
			converted.attachViewModelTags = allocator.allocate_array<const char*>(attached_model_count);
			converted.attachWorldModelTags = allocator.allocate_array<const char*>(attached_model_count);
			std::fill_n(converted.attachViewModelTags, attached_model_count, "");
			std::fill_n(converted.attachWorldModelTags, attached_model_count, "");
			const auto convert_tag = [&](const scr_string_t tag) { return tag ? allocator.duplicate_string(xanim::get_bone_name(tag)) : ""; };
			for (auto i = 0u; i < std::size(source.models1); i++)
			{
				const auto slot = attached_model_slots[i];
				converted.attachViewModels[slot] = convert_model(source.models1[i], allocator);
				converted.attachWorldModels[slot] = convert_model(source.models2[i], allocator);
				converted.attachViewModelTags[slot] = convert_tag(source.modelTags1[i]);
				converted.attachWorldModelTags[slot] = convert_tag(source.modelTags2[i]);
				std::ranges::copy(source.modelOrigins1[i], converted.attachViewModelOrigins[slot]);
				std::ranges::copy(source.modelAngles1[i], converted.attachViewModelAngles[slot]);
				std::ranges::copy(source.modelOrigins2[i], converted.attachWorldModelOrigins[slot]);
				std::ranges::copy(source.modelAngles2[i], converted.attachWorldModelAngles[slot]);
			}
		}

		void find_shared_assets(const Weapon& source, target::WeaponDef& def) // the same names in both games
		{
			const auto find = [&](auto*& field, const target::XAssetType type, const auto* asset)
			{
				field = asset ? material::find_stock_asset<std::remove_reference_t<decltype(*field)>>(type, asset->name) : nullptr;
				if (asset && !field)
				{
					ZONETOOL_WARNING("weapon \"%s\": BO3 has no %s \"%s\"", xhash_name(source.name).data(), target::type_to_string(type), xhash_name(asset->name).data());
				}
			};

			find(def.normalImpactsFXTable, target::ASSET_TYPE_IMPACT_FX, source.impactTables[0]);
			find(def.exitImpactsFxTable, target::ASSET_TYPE_IMPACT_FX, source.impactTables[1]);
			find(def.bounceImpactsFXTable, target::ASSET_TYPE_IMPACT_FX, source.impactTables[2]);
			find(def.dudImpactsFXTable, target::ASSET_TYPE_IMPACT_FX, source.impactTables[3]);
			find(def.normalImpactsSoundsTable, target::ASSET_TYPE_IMPACT_SOUND, source.impactSoundsTables[0]);
			find(def.exitImpactsSoundsTable, target::ASSET_TYPE_IMPACT_SOUND, source.impactSoundsTables[1]);
			find(def.bounceImpactsSoundsTable, target::ASSET_TYPE_IMPACT_SOUND, source.impactSoundsTables[2]);
			find(def.dudImpactsSoundsTable, target::ASSET_TYPE_IMPACT_SOUND, source.impactSoundsTables[3]);
			find(def.explosionRumble, target::ASSET_TYPE_RUMBLE, source.rumbles[6]);
			find(def.fireRumble, target::ASSET_TYPE_RUMBLE, source.rumbles[0]);
			find(def.sharedWeaponSounds, target::ASSET_TYPE_SHAREDWEAPONSOUNDS, source.sounds[0]);
		}

		std::set<scr_string_t> find_bones(const std::vector<const XModel*>& models)
		{
			std::set<scr_string_t> bones;
			for (const auto* model : models)
			{
				const auto* skeleton = model ? xmodel::find_skeleton(xmodel::find_loaded_model(model)) : nullptr;
				const auto count = xmodel::count_bones(skeleton);
				for (auto i = 0u; i < count; i++)
				{
					bones.emplace(static_cast<scr_string_t>(skeleton->boneNames[i]));
				}
			}

			return bones;
		}

		std::string find_known_name(const std::string& name) // weapon_names.csv of the work folder
		{
			if (!std::filesystem::exists("weapon_names.csv"))
			{
				return {};
			}

			csv::parser parser("weapon_names.csv", ',');
			const auto rows = parser.valid() ? parser.get_rows() : nullptr;
			for (auto i = 0; rows && i < parser.get_num_rows(); i++)
			{
				if (rows[i] && rows[i]->num_fields >= 2 && rows[i]->fields[0] == name)
				{
					return rows[i]->fields[1];
				}
			}

			return {};
		}

		std::string get_free_name(const std::string& name) // BO3 keeps its own knife and grenades
		{
			return material::find_stock_asset<target::WeaponVariantDef>(target::ASSET_TYPE_WEAPON, xhash(name + "_mp")) ? name + "_t9" : name;
		}

		const char* convert_display_name(const Weapon& source, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto key = "WEAPON_" + utils::string::to_upper(name);
			const auto* text = static_cast<const LocalizeEntry*>(db_find_asset(ASSET_TYPE_LOCALIZEENTRY, xhash_name(source.displayName)));
			const std::string_view value = text && text->value ? text->value : "";
			const auto is_plain = !value.empty() && std::ranges::all_of(value, [](const unsigned char c) { return c >= ' ' && c < 0x7F; });
			const auto known = find_known_name(name); // the T9 text is encrypted
			target::LocalizeEntry entry{};
			entry.name = allocator.duplicate_string(key);
			entry.value = allocator.duplicate_string(is_plain ? std::string(value) : known.empty() ? name : known);
			write_asset(target::ASSET_TYPE_LOCALIZE_ENTRY, &entry, key);
			return entry.name;
		}
	}

	target::XModel* convert_model(const XModel* source, utils::memory::allocator& allocator)
	{
		if (!source)
		{
			return nullptr;
		}

		const auto name = xhash_name(source->name);
		if (!xmodel::dump_weapon(source, name))
		{
			ZONETOOL_WARNING("weapon model \"%s\" is not converted", name.data());
			return nullptr;
		}

		auto* reference = allocator.allocate<target::XModel>();
		reference->name = allocator.duplicate_string(name);
		return reference;
	}

	target::FxEffectDef* convert_effect(const FxEffectDef* source, utils::memory::allocator& allocator)
	{
		const auto* loaded = source ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(source->name))) : nullptr;
		const auto name = loaded ? fx::dump_weapon(loaded) : std::string{};
		if (name.empty())
		{
			return nullptr;
		}

		auto* reference = allocator.allocate<target::FxEffectDef>();
		reference->name = allocator.duplicate_string(name);
		return reference;
	}

	const FxEffectDef* find_third_flash(const Weapon& weapon, const std::uint32_t slot)
	{
		return weapon.tunables && weapon.tunables->hasThirdFlash ? weapon.effects0[slot] : nullptr;
	}

	target::FxEffectDef* convert_flash(const std::vector<const FxEffectDef*>& sources, utils::memory::allocator& allocator)
	{
		const auto name = fx::dump_combined(sources);
		if (name.empty())
		{
			return nullptr;
		}

		auto* reference = allocator.allocate<target::FxEffectDef>();
		reference->name = allocator.duplicate_string(name);
		return reference;
	}

	target::scr_string_t* convert_hide_tags(const scr_string_t* source, utils::memory::allocator& allocator)
	{
		auto* tags = allocator.allocate_array<target::scr_string_t>(target_hide_tag_count);
		std::fill_n(tags, target_hide_tag_count, zonetool::SL_GetString(""));
		for (auto i = 0u, count = 0u; source && i < source_hide_tag_count && count < target_hide_tag_count; i++)
		{
			if (source[i])
			{
				tags[count++] = zonetool::SL_GetString(xanim::get_bone_name(source[i]).data());
			}
		}

		return tags;
	}

	std::vector<const XAnim*> find_anims(const XAnim* const* source)
	{
		std::vector<const XAnim*> anims(source_anim_count);
		for (auto i = 0u; source && i < source_anim_count; i++)
		{
			const auto* anim = source[i];
			anims[i] = anim ? static_cast<const XAnim*>(db_find_asset(ASSET_TYPE_XANIM, xhash_name(anim->name))) : nullptr;
		}

		return anims;
	}

	const char** convert_anims(const std::vector<const XAnim*>& anims, const weapon_anim::view_rigs& rigs, const bool inspect, utils::memory::allocator& allocator)
	{
		auto** names = allocator.allocate_array<const char*>(target_anim_count);
		std::fill_n(names, target_anim_count, "");
		for (const auto& slot : anim_slots)
		{
			const auto* anim = anims[slot.source];
			if (anim && weapon_anim::dump(anim, rigs, slot.is_sway))
			{
				names[slot.target] = allocator.duplicate_string(xhash_name(anim->name));
			}
		}

		if (inspect)
		{
			const auto* anim = anims[inspect_anim];
			const auto* name = anim && weapon_anim::dump(anim, rigs) ? allocator.duplicate_string(xhash_name(anim->name)) : "";
			for (const auto slot : raise_anims)
			{
				names[slot] = name;
			}
		}

		return names;
	}

	namespace
	{
		std::int32_t get_inspect_time(const std::vector<const XAnim*>& anims)
		{
			const auto* anim = anims[inspect_anim];
			return utils::flags::has_flag("inspect") && anim && anim->framerate ? static_cast<std::int32_t>(1000.0f * anim->numframes / anim->framerate) : 0;
		}

		void set_low_ready(const std::vector<const XAnim*>& anims, const weapon_anim::view_rigs& rigs, target::WeaponVariantDef& converted, utils::memory::allocator& allocator)
		{
			const auto time = get_inspect_time(anims);
			if (!time || !weapon_anim::dump(anims[inspect_anim], rigs))
			{
				return;
			}

			converted.anims[78] = allocator.duplicate_string(xhash_name(anims[inspect_anim]->name));
			converted.anims[79] = converted.anims[1];
			converted.anims[80] = converted.anims[1];
			converted.weapDef->lowReadyInTime = time;
			converted.weapDef->lowReadyOutTime = 150;
		}

		void dump_inspect(const Weapon& source, const target::WeaponVariantDef& gun, const std::vector<const XAnim*>& anims, const std::vector<attachment::used_attachment>& attachments,
			const weapon_anim::view_rigs& rigs, target::WeaponAttachmentUnique* neutral, utils::memory::allocator& allocator)
		{
			const auto time = get_inspect_time(anims);
			if (!time)
			{
				return;
			}

			const auto name = std::string(gun.baseName) + "_inspect";
			auto def = *gun.weapDef;
			def.raiseTime = time;
			def.firstRaiseTime = time;
			def.quickRaiseTime = time;

			auto converted = gun;
			converted.name = allocator.duplicate_string(name + "_mp");
			converted.baseName = allocator.duplicate_string(name);
			converted.weapDef = &def;
			converted.anims = convert_anims(anims, rigs, true, allocator);
			for (const auto slot : stock_move_anims)
			{
				converted.anims[slot] = gun.anims[slot];
			}

			converted.attachmentUniques = allocator.allocate_array<target::WeaponAttachmentUnique*>(attachment_unique_count);
			converted.attachmentUniques[0] = neutral;
			attachment::convert(source, attachments, rigs, true, converted, allocator);
			write_asset(target::ASSET_TYPE_WEAPON, &converted, converted.name);
			add_run_time_asset(target::BGCACHE_WEAPON, converted.name);
			ZONETOOL_INFO("weapon \"%s\": inspect %d ms", converted.name, time);
		}
	}

	std::string dump(const Weapon* asset)
	{
		const auto name = get_free_name(xhash_name(asset->name));
		const auto* tunables = asset->tunables;
		const auto* style = asset->styles[0].settings;
		if (!tunables || !style)
		{
			ZONETOOL_WARNING("weapon \"%s\" has no numbers", name.data());
			return {};
		}

		const auto* twin = find_equipment_twin(asset->name);
		const auto stock = twin ? stock_weapons{twin} : find_class(*tunables);
		if (stock.empty())
		{
			ZONETOOL_WARNING("weapon \"%s\": BO3 has no weapon of class %d, slot %d", name.data(), tunables->weapClass, tunables->offhandSlot);
			return {};
		}

		utils::memory::allocator allocator;
		const auto anims = find_anims(asset->anims0);
		const auto attachments = attachment::find_used(*asset);
		auto models = attachment::find_view_models(attachments);
		models.insert(models.end(), {asset->models0[0], asset->models1[0], asset->models1[1], asset->models1[2]});
		const auto gun_bones = find_bones(models);
		auto bones = gun_bones;
		auto used_anims = anims;
		for (const auto& attachment : attachments)
		{
			const auto own_anims = find_anims(attachment.unique->anims0);
			used_anims.insert(used_anims.end(), own_anims.begin(), own_anims.end());
		}

		for (const auto* anim : used_anims)
		{
			for (auto i = 0u; anim && i < anim->boneNameCount; i++)
			{
				bones.emplace(static_cast<scr_string_t>(anim->boneNames[i]));
			}
		}

		const auto* arms = anims[anim_slots[0].source] ? weapon_anim::find_source_arms(anims[anim_slots[0].source]) : nullptr;
		if (!arms && !twin)
		{
			ZONETOOL_WARNING("weapon \"%s\" has no idle animation or no view arms", name.data());
			return {};
		}

		for (auto i = 0u; arms && i < xmodel::count_bones(arms); i++)
		{
			bones.emplace(static_cast<scr_string_t>(arms->boneNames[i]));
		}

		bone_names::resolve(bones);
		auto rigs = arms ? weapon_anim::find_rigs(arms) : std::make_optional<weapon_anim::view_rigs>();
		if (!rigs)
		{
			return {};
		}

		for (const auto bone : gun_bones)
		{
			rigs->gun_bones.emplace(xanim::get_bone_name(bone));
		}

		const auto target_name = name + "_mp";
		auto* converted = allocator.allocate<target::WeaponVariantDef>();
		auto* def = allocator.allocate<target::WeaponDef>();
		if (twin)
		{
			*converted = *twin;
			*def = *twin->weapDef;
		}

		converted->name = allocator.duplicate_string(target_name);
		converted->baseName = allocator.duplicate_string(name);
		converted->sessionMode = stock[0]->sessionMode;
		converted->weapDef = def;
		def->name = "";
		fill_from_class(stock, *converted);
		const auto type_stock = find_type(*tunables);
		if (!type_stock.empty())
		{
			fill_from_type(type_stock, *def);
		}

		convert_numbers(*tunables, *style, *converted);
		if (twin)
		{
			convert_equipment_numbers(*tunables, *twin->weapDef, anims, *def);
			if (tunables->offhandSlot == 6 && name != "trophy_system_t9")
			{
				make_gadget(*tunables, *def);
			}
		}

		convert_recoil(*tunables, *converted);
		convert_sounds(*asset, *stock[0]->weapDef, *def, allocator);
		fill_references(*stock[0], *converted, allocator);
		fill_fire_type(stock, *def);
		find_shared_assets(*asset, *def);
		convert_models_and_effects(*asset, *def, allocator);
		if (twin)
		{
			convert_projectile(*asset, *twin->weapDef, *def, allocator);
			def->projExplosionType = twin->weapDef->projExplosionType;
			def->projectileModel = def->projectileModel ? def->projectileModel : def->worldModel;
		}
		else if (tunables->weaponType == target::WEAPTYPE_PROJECTILE && !type_stock.empty())
		{
			convert_projectile(*asset, *type_stock[0]->weapDef, *def, allocator);
		}

		convert_icons(*asset, *def, allocator);
		convert_attached_models(*asset, *converted, allocator);
		if (arms) // a tomahawk is thrown by a gesture, it keeps the view animations of the twin
		{
			converted->anims = convert_anims(anims, *rigs, false, allocator);
		}

		if (!twin) // Cold War's walk and sprint clips break on BO3, its own gun of the class gives them
		{
			const auto standard = std::ranges::find_if(stock, [](const target::WeaponVariantDef* weapon)
			{
				return std::string_view(weapon->name).ends_with("_standard_mp");
			});
			const auto* donor = standard != stock.end() ? *standard : stock[0];
			for (const auto slot : stock_move_anims)
			{
				converted->anims[slot] = donor->anims && donor->anims[slot] ? donor->anims[slot] : "";
			}

			def->sprintLoopTime = donor->weapDef->sprintLoopTime;
			ZONETOOL_INFO("weapon \"%s\": walk and sprint of \"%s\", sprint loop \"%s\"", converted->name, donor->name, converted->anims[73]);
		}

		set_low_ready(anims, *rigs, *converted, allocator);
		def->camo = weapon_camo::convert(asset->camo, allocator);
		auto* neutral_unique = converted->attachmentUniques[0];
		attachment::convert(*asset, attachments, *rigs, false, *converted, allocator);
		if (tunables->healTime) // used at once, not thrown
		{
			def->holdFireTime = 0;
			def->projectileModel = def->worldModel;
			converted->anims[6] = converted->anims[4];
			converted->anims[7] = converted->anims[1];
		}

		converted->displayName = convert_display_name(*asset, name, allocator);
		converted->altWeapon = "";
		converted->attachmentUnique = "";
		converted->ammoDisplayName = "";
		converted->ammoName = converted->baseName;
		converted->clipName = converted->baseName;
		converted->hideTags = convert_hide_tags(asset->hideTags, allocator);
		def->cosmeticVariants60 = allocator.allocate_array<target::AttachmentCosmeticVariant*>(44);

		write_asset(target::ASSET_TYPE_WEAPON, converted, target_name);
		add_run_time_asset(target::BGCACHE_WEAPON, target_name);
		dump_inspect(*asset, *converted, anims, attachments, *rigs, neutral_unique, allocator);
		ZONETOOL_INFO("weapon \"%s\": class %d, fire type %d, damage %d to %d, clip %d, fire time %d ms, missing numbers from %zu stock weapons", target_name.data(),
			def->weaponClass, def->fireType, def->damage, def->minDamage, converted->clipSize, def->fireTime, stock.size());
		return tunables->healTime ? script::dump_healing(name, tunables->healTime) : std::string{};
	}
}
