#include <std_include.hpp>

#include "../include.hpp"
#include "fxeffectdef.hpp"
#include "material.hpp"
#include "physcollmap.hpp"
#include "physpreset.hpp"
#include "sound.hpp"
#include "weapon.hpp"
#include "weapon_models.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <h1/assets/weapondef.hpp>
#include <h1/assets/weaponattachment.hpp>
#include <s2/assets/weapon.hpp>

namespace zonetool::s2::converter::h1::weapon
{
	namespace
	{
		const std::vector<std::pair<weapAnimFiles_t, zonetool::h1::weapAnimFiles_t>> anim_map =
		{
			{WEAP_ANIM_ROOT, zonetool::h1::WEAP_ANIM_ROOT},
			{WEAP_ANIM_IDLE, zonetool::h1::WEAP_ANIM_IDLE},
			{WEAP_ANIM_EMPTY_IDLE, zonetool::h1::WEAP_ANIM_EMPTY_IDLE},
			{WEAP_ANIM_FIRE, zonetool::h1::WEAP_ANIM_FIRE},
			{WEAP_ANIM_HOLD_FIRE, zonetool::h1::WEAP_ANIM_HOLD_FIRE},
			{WEAP_ANIM_LASTSHOT, zonetool::h1::WEAP_ANIM_LASTSHOT},
			{WEAP_ANIM_RECHAMBER, zonetool::h1::WEAP_ANIM_RECHAMBER},
			{WEAP_ANIM_GRENADE_PRIME, zonetool::h1::WEAP_ANIM_GRENADE_PRIME},
			{WEAP_ANIM_GRENADE_PRIME_READY_TO_THROW, zonetool::h1::WEAP_ANIM_GRENADE_PRIME_READY_TO_THROW},
			{WEAP_ANIM_MELEE_SWIPE, zonetool::h1::WEAP_ANIM_MELEE_SWIPE},
			{WEAP_ANIM_MELEE_HIT, zonetool::h1::WEAP_ANIM_MELEE_FATAL},
			{WEAP_ANIM_MELEE_FATAL, zonetool::h1::WEAP_ANIM_MELEE_FATAL},
			{WEAP_ANIM_MELEE_MISS, zonetool::h1::WEAP_ANIM_MELEE_MISS},
			{WEAP_ANIM_MELEE_VICTIM_CROUCHING_HIT, zonetool::h1::WEAP_ANIM_MELEE_FATAL},
			{WEAP_ANIM_MELEE_VICTIM_CROUCHING_FATAL, zonetool::h1::WEAP_ANIM_MELEE_FATAL},
			{WEAP_ANIM_MELEE_VICTIM_CROUCHING_MISS, zonetool::h1::WEAP_ANIM_MELEE_MISS},
			{WEAP_ANIM_RELOAD, zonetool::h1::WEAP_ANIM_RELOAD},
			{WEAP_ANIM_RELOAD_EMPTY, zonetool::h1::WEAP_ANIM_RELOAD_EMPTY},
			{WEAP_ANIM_RELOAD_START, zonetool::h1::WEAP_ANIM_RELOAD_START},
			{WEAP_ANIM_RELOAD_END, zonetool::h1::WEAP_ANIM_RELOAD_END},
			{WEAP_ANIM_FAST_RELOAD, zonetool::h1::WEAP_ANIM_FAST_RELOAD},
			{WEAP_ANIM_FAST_RELOAD_EMPTY, zonetool::h1::WEAP_ANIM_FAST_RELOAD_EMPTY},
			{WEAP_ANIM_FAST_RELOAD_START, zonetool::h1::WEAP_ANIM_FAST_RELOAD_START},
			{WEAP_ANIM_FAST_RELOAD_END, zonetool::h1::WEAP_ANIM_FAST_RELOAD_END},
			{WEAP_ANIM_DUALMAG_RELOAD, zonetool::h1::WEAP_ANIM_DUALMAG_RELOAD},
			{WEAP_ANIM_DUALMAG_RELOAD_EMPTY, zonetool::h1::WEAP_ANIM_DUALMAG_RELOAD_EMPTY},
			{WEAP_ANIM_SPEED_RELOAD, zonetool::h1::WEAP_ANIM_SPEED_RELOAD},
			{WEAP_ANIM_RELOAD_FROM_ALT, zonetool::h1::WEAP_ANIM_RELOAD_FROM_ALT},
			{WEAP_ANIM_RAISE, zonetool::h1::WEAP_ANIM_RAISE},
			{WEAP_ANIM_FIRST_RAISE, zonetool::h1::WEAP_ANIM_FIRST_RAISE},
			{WEAP_ANIM_BREACH_RAISE, zonetool::h1::WEAP_ANIM_BREACH_RAISE},
			{WEAP_ANIM_DROP, zonetool::h1::WEAP_ANIM_DROP},
			{WEAP_ANIM_INSPECTION, zonetool::h1::WEAP_ANIM_INSPECTION},
			{WEAP_ANIM_ALT_RAISE, zonetool::h1::WEAP_ANIM_ALT_RAISE},
			{WEAP_ANIM_ALT_DROP, zonetool::h1::WEAP_ANIM_ALT_DROP},
			{WEAP_ANIM_ALT_OVERRIDE, zonetool::h1::WEAP_ANIM_ALT_OVERRIDE},
			{WEAP_ANIM_QUICK_RAISE, zonetool::h1::WEAP_ANIM_QUICK_RAISE},
			{WEAP_ANIM_QUICK_DROP, zonetool::h1::WEAP_ANIM_QUICK_DROP},
			{WEAP_ANIM_EMPTY_RAISE, zonetool::h1::WEAP_ANIM_EMPTY_RAISE},
			{WEAP_ANIM_EMPTY_DROP, zonetool::h1::WEAP_ANIM_EMPTY_DROP},
			{WEAP_ANIM_HYBRID_SIGHT_ON, zonetool::h1::WEAP_ANIM_HYBRID_SIGHT_ON},
			{WEAP_ANIM_HYBRID_SIGHT_OFF, zonetool::h1::WEAP_ANIM_HYBRID_SIGHT_OFF},
			{WEAP_ANIM_SPRINT_IN, zonetool::h1::WEAP_ANIM_SPRINT_IN},
			{WEAP_ANIM_SPRINT_IN_CANCEL, zonetool::h1::WEAP_ANIM_SPRINT_IN_CANCEL},
			{WEAP_ANIM_SPRINT_LOOP, zonetool::h1::WEAP_ANIM_SPRINT_LOOP},
			{WEAP_ANIM_SPRINT_OUT, zonetool::h1::WEAP_ANIM_SPRINT_OUT},
			{WEAP_ANIM_STUNNED_START, zonetool::h1::WEAP_ANIM_STUNNED_START},
			{WEAP_ANIM_STUNNED_LOOP, zonetool::h1::WEAP_ANIM_STUNNED_LOOP},
			{WEAP_ANIM_STUNNED_END, zonetool::h1::WEAP_ANIM_STUNNED_END},
			{WEAP_ANIM_DETONATE, zonetool::h1::WEAP_ANIM_DETONATE},
			{WEAP_ANIM_NIGHTVISION_WEAR, zonetool::h1::WEAP_ANIM_NIGHTVISION_WEAR},
			{WEAP_ANIM_NIGHTVISION_REMOVE, zonetool::h1::WEAP_ANIM_NIGHTVISION_REMOVE},
			{WEAP_ANIM_ADS_FIRE, zonetool::h1::WEAP_ANIM_ADS_FIRE},
			{WEAP_ANIM_ADS_LASTSHOT, zonetool::h1::WEAP_ANIM_ADS_LASTSHOT},
			{WEAP_ANIM_ADS_RECHAMBER, zonetool::h1::WEAP_ANIM_ADS_RECHAMBER},
			{WEAP_ANIM_RECOIL_SETTLE, zonetool::h1::WEAP_ANIM_RECOIL_SETTLE},
			{WEAP_ANIM_SWIM_LOOP, zonetool::h1::WEAP_ANIM_SWIM_LOOP},
			{WEAP_ANIM_MANTLE_UP_64, zonetool::h1::WEAP_ANIM_MANTLE_UP_64},
			{WEAP_ANIM_MANTLE_UP_56, zonetool::h1::WEAP_ANIM_MANTLE_UP_56},
			{WEAP_ANIM_MANTLE_UP_48, zonetool::h1::WEAP_ANIM_MANTLE_UP_48},
			{WEAP_ANIM_MANTLE_UP_40, zonetool::h1::WEAP_ANIM_MANTLE_UP_40},
			{WEAP_ANIM_MANTLE_UP_32, zonetool::h1::WEAP_ANIM_MANTLE_UP_32},
			{WEAP_ANIM_MANTLE_UP_24, zonetool::h1::WEAP_ANIM_MANTLE_UP_24},
			{WEAP_ANIM_MANTLE_UP_16, zonetool::h1::WEAP_ANIM_MANTLE_UP_16},
			{WEAP_ANIM_MANTLE_OVER_64, zonetool::h1::WEAP_ANIM_MANTLE_OVER_64},
			{WEAP_ANIM_MANTLE_OVER_56, zonetool::h1::WEAP_ANIM_MANTLE_OVER_56},
			{WEAP_ANIM_MANTLE_OVER_48, zonetool::h1::WEAP_ANIM_MANTLE_OVER_48},
			{WEAP_ANIM_MANTLE_OVER_40, zonetool::h1::WEAP_ANIM_MANTLE_OVER_40},
			{WEAP_ANIM_MANTLE_OVER_32, zonetool::h1::WEAP_ANIM_MANTLE_OVER_32},
			{WEAP_ANIM_MANTLE_OVER_24, zonetool::h1::WEAP_ANIM_MANTLE_OVER_24},
			{WEAP_ANIM_MANTLE_OVER_16, zonetool::h1::WEAP_ANIM_MANTLE_OVER_16},
			{WEAP_ANIM_GOLIATH_ENTRY, zonetool::h1::WEAP_ANIM_GOLIATH_ENTRY},
			{WEAP_ANIM_OFFHAND_SWITCH, zonetool::h1::WEAP_ANIM_OFFHAND_SWITCH},
			{WEAP_ANIM_HEAT_COOLDOWN_IN, zonetool::h1::WEAP_ANIM_HEAT_COOLDOWN_IN},
			{WEAP_ANIM_HEAT_COOLDOWN_OUT, zonetool::h1::WEAP_ANIM_HEAT_COOLDOWN_OUT},
			{WEAP_ANIM_OVERHEAT_OUT, zonetool::h1::WEAP_ANIM_OVERHEAT_OUT},
			{WEAP_ANIM_SCRIPTED, zonetool::h1::WEAP_ANIM_SCRIPTED},
			{WEAP_ANIM_RELOAD_MULTIPLE_1, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_1},
			{WEAP_ANIM_RELOAD_MULTIPLE_2, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_2},
			{WEAP_ANIM_RELOAD_MULTIPLE_3, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_3},
			{WEAP_ANIM_RELOAD_MULTIPLE_4, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_4},
			{WEAP_ANIM_RELOAD_MULTIPLE_5, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_5},
			{WEAP_ANIM_RELOAD_MULTIPLE_6, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_6},
			{WEAP_ANIM_RELOAD_MULTIPLE_7, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_7},
			{WEAP_ANIM_RELOAD_MULTIPLE_8, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_8},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_1, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_1},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_2, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_2},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_3, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_3},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_4, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_4},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_5, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_5},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_6, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_6},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_7, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_7},
			{WEAP_ANIM_RELOAD_MULTIPLE_FAST_8, zonetool::h1::WEAP_ANIM_RELOAD_MULTIPLE_FAST_8},
			{WEAP_ANIM_ADS_UP, zonetool::h1::WEAP_ANIM_ADS_UP},
			{WEAP_ANIM_ADS_DOWN, zonetool::h1::WEAP_ANIM_ADS_DOWN},
			{WEAP_ANIM_RECOIL, zonetool::h1::WEAP_ANIM_RECOIL},
			{WEAP_ANIM_SLIDE_IN, zonetool::h1::WEAP_ANIM_SLIDE_IN},
			{WEAP_ANIM_SLIDE_LOOP, zonetool::h1::WEAP_ANIM_SLIDE_LOOP},
			{WEAP_ANIM_SLIDE_OUT, zonetool::h1::WEAP_ANIM_SLIDE_OUT},
			{WEAP_ANIM_BLAST_FRONT, zonetool::h1::WEAP_ANIM_BLAST_FRONT},
			{WEAP_ANIM_BLAST_RIGHT, zonetool::h1::WEAP_ANIM_BLAST_RIGHT},
			{WEAP_ANIM_BLAST_BACK, zonetool::h1::WEAP_ANIM_BLAST_BACK},
			{WEAP_ANIM_BLAST_LEFT, zonetool::h1::WEAP_ANIM_BLAST_LEFT},
			{WEAP_ANIM_SPRINTANDFIRE_IN, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_IN},
			{WEAP_ANIM_SPRINTANDFIRE_LOOP, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_LOOP},
			{WEAP_ANIM_SPRINTANDFIRE_OUT, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_OUT},
			{WEAP_ANIM_ADDITIVE_ADS_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_ADS_ROOT},
			{WEAP_ANIM_ADDITIVE_ADS_UP, zonetool::h1::WEAP_ANIM_ADDITIVE_ADS_UP},
			{WEAP_ANIM_ADDITIVE_DRAG_LEFT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_LEFT_ROOT},
			{WEAP_ANIM_ADDITIVE_DRAG_LEFT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_LEFT},
			{WEAP_ANIM_ADDITIVE_DRAG_RIGHT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_RIGHT_ROOT},
			{WEAP_ANIM_ADDITIVE_DRAG_RIGHT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_RIGHT},
			{WEAP_ANIM_ADDITIVE_DRAG_UP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_UP_ROOT},
			{WEAP_ANIM_ADDITIVE_DRAG_UP, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_UP},
			{WEAP_ANIM_ADDITIVE_DRAG_DOWN_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_DOWN_ROOT},
			{WEAP_ANIM_ADDITIVE_DRAG_DOWN, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_DOWN},
			{WEAP_ANIM_ADDITIVE_JUMP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP_ROOT},
			{WEAP_ANIM_ADDITIVE_JUMP, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP},
			{WEAP_ANIM_ADDITIVE_JUMP_BOOST, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP_BOOST},
			{WEAP_ANIM_ADDITIVE_JUMP_LAND_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP_LAND_ROOT},
			{WEAP_ANIM_ADDITIVE_JUMP_LAND, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP_LAND},
			{WEAP_ANIM_ADDITIVE_JUMP_LAND_HEAVY, zonetool::h1::WEAP_ANIM_ADDITIVE_JUMP_LAND_HEAVY},
			{WEAP_ANIM_ADDITIVE_WALK_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_WALK_ROOT},
			{WEAP_ANIM_ADDITIVE_WALK, zonetool::h1::WEAP_ANIM_ADDITIVE_WALK},
			{WEAP_ANIM_ADDITIVE_HEAT_COOLDOWN_LOOP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_HEAT_COOLDOWN_LOOP_ROOT},
			{WEAP_ANIM_ADDITIVE_HEAT_COOLDOWN_LOOP, zonetool::h1::WEAP_ANIM_ADDITIVE_HEAT_COOLDOWN_LOOP},
			{WEAP_ANIM_ADDITIVE_OVERHEAT_IN_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_OVERHEAT_IN_ROOT},
			{WEAP_ANIM_ADDITIVE_OVERHEAT_IN, zonetool::h1::WEAP_ANIM_ADDITIVE_OVERHEAT_IN},
			{WEAP_ANIM_ADDITIVE_OVERHEAT_LOOP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_OVERHEAT_LOOP_ROOT},
			{WEAP_ANIM_ADDITIVE_OVERHEAT_LOOP, zonetool::h1::WEAP_ANIM_ADDITIVE_OVERHEAT_LOOP},
			{WEAP_ANIM_ADDITIVE_CRAWL_IN_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_IN_ROOT},
			{WEAP_ANIM_ADDITIVE_CRAWL_IN, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_IN},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP_ROOT},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP_LEFT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP_LEFT_ROOT},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP_LEFT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP_LEFT},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP_RIGHT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP_RIGHT_ROOT},
			{WEAP_ANIM_ADDITIVE_CRAWL_LOOP_RIGHT, zonetool::h1::WEAP_ANIM_ADDITIVE_CRAWL_LOOP_RIGHT},
			{WEAP_ANIM_ADDITIVE_PRONE_DROP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_PRONE_DROP_ROOT},
			{WEAP_ANIM_ADDITIVE_PRONE_DROP, zonetool::h1::WEAP_ANIM_ADDITIVE_PRONE_DROP},
			{WEAP_ANIM_ADDITIVE_EMPTY_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_EMPTY_ROOT},
			{WEAP_ANIM_ADDITIVE_EMPTY, zonetool::h1::WEAP_ANIM_ADDITIVE_EMPTY},
			{WEAP_ANIM_ADDITIVE_SCRIPTED_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SCRIPTED_ROOT},
			{WEAP_ANIM_ADDITIVE_SCRIPTED, zonetool::h1::WEAP_ANIM_ADDITIVE_SCRIPTED},
		};

		std::unordered_set<std::string> dumped_weapons;

		zonetool::h1::snd_alias_list_t* convert_sound(snd_alias_list_t* asset)
		{
			if (!asset || !asset->name || !sound::dump_used(asset->name))
			{
				return nullptr;
			}

			return reinterpret_cast<zonetool::h1::snd_alias_list_t*>(asset);
		}

		zonetool::h1::snd_alias_list_t** convert_surface_sounds(snd_alias_list_t** sounds, utils::memory::allocator& allocator)
		{
			if (!sounds)
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<zonetool::h1::snd_alias_list_t*>(53);
			for (auto i = 1u; i < 62u; i++)
			{
				const auto h1_type = convert_surface_type(i);
				if (h1_type && h1_type <= 53 && !result[h1_type - 1])
				{
					result[h1_type - 1] = convert_sound(sounds[i - 1]);
				}
			}

			return result;
		}

		zonetool::h1::FxEffectDef* convert_effect(FxEffectDef* asset)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			fxeffectdef::dump(asset);
			return reinterpret_cast<zonetool::h1::FxEffectDef*>(asset);
		}

		zonetool::h1::Material* convert_material(Material* asset)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			material::dump(asset);
			return reinterpret_cast<zonetool::h1::Material*>(asset);
		}

		zonetool::h1::XModel* convert_model(XModel* asset)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			xmodel::reference(asset);
			return xmodel::is_dumped(asset->name) ? reinterpret_cast<zonetool::h1::XModel*>(asset) : nullptr;
		}

		zonetool::h1::XAnimParts* convert_anim(XAnimParts* asset)
		{
			if (!asset || !asset->name || !xanim::dump_view_anim(asset->name))
			{
				return nullptr;
			}

			return reinterpret_cast<zonetool::h1::XAnimParts*>(asset);
		}

		template <typename T>
		T* name_reference(const char* name, utils::memory::allocator& allocator)
		{
			if (!name)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<T>();
			result->name = allocator.duplicate_string(name);
			return result;
		}

		zonetool::h1::weapType_t convert_weap_type(const weapType_t value)
		{
			switch (value)
			{
			case WEAPTYPE_NONE: return zonetool::h1::WEAPTYPE_NONE;
			case WEAPTYPE_BULLET: return zonetool::h1::WEAPTYPE_BULLET;
			case WEAPTYPE_GRENADE: return zonetool::h1::WEAPTYPE_GRENADE;
			case WEAPTYPE_PROJECTILE: return zonetool::h1::WEAPTYPE_PROJECTILE;
			case WEAPTYPE_GAS: return zonetool::h1::WEAPTYPE_GRENADE;
			case WEAPTYPE_RIOTSHIELD: return zonetool::h1::WEAPTYPE_RIOTSHIELD;
			case WEAPTYPE_ENERGY: return zonetool::h1::WEAPTYPE_ENERGY;
			case WEAPTYPE_MELEE: return zonetool::h1::WEAPTYPE_BULLET;
			default: return zonetool::h1::WEAPTYPE_BULLET;
			}
		}

		zonetool::h1::weapClass_t convert_weap_class(const weapClass_t value)
		{
			switch (value)
			{
			case WEAPCLASS_RIFLE: return zonetool::h1::WEAPCLASS_RIFLE;
			case WEAPCLASS_SNIPER: return zonetool::h1::WEAPCLASS_SNIPER;
			case WEAPCLASS_MG: return zonetool::h1::WEAPCLASS_MG;
			case WEAPCLASS_SMG: return zonetool::h1::WEAPCLASS_SMG;
			case WEAPCLASS_SPREAD: return zonetool::h1::WEAPCLASS_SPREAD;
			case WEAPCLASS_PISTOL: return zonetool::h1::WEAPCLASS_PISTOL;
			case WEAPCLASS_GRENADE: return zonetool::h1::WEAPCLASS_GRENADE;
			case WEAPCLASS_ROCKETLAUNCHER: return zonetool::h1::WEAPCLASS_ROCKETLAUNCHER;
			case WEAPCLASS_TURRET: return zonetool::h1::WEAPCLASS_TURRET;
			case WEAPCLASS_THROWINGKNIFE: return zonetool::h1::WEAPCLASS_THROWINGKNIFE;
			case WEAPCLASS_NON_PLAYER: return zonetool::h1::WEAPCLASS_NON_PLAYER;
			case WEAPCLASS_GAS: return zonetool::h1::WEAPCLASS_GRENADE;
			case WEAPCLASS_ITEM: return zonetool::h1::WEAPCLASS_ITEM;
			case WEAPCLASS_BEAM: return zonetool::h1::WEAPCLASS_BEAM;
			case WEAPCLASS_SHIELD: return zonetool::h1::WEAPCLASS_SHIELD;
			case WEAPCLASS_HOVER: return zonetool::h1::WEAPCLASS_HOVER;
			case WEAPCLASS_CLOAK: return zonetool::h1::WEAPCLASS_CLOAK;
			case WEAPCLASS_PING: return zonetool::h1::WEAPCLASS_PING;
			case WEAPCLASS_REPULSOR: return zonetool::h1::WEAPCLASS_REPULSOR;
			case WEAPCLASS_ADRENALINE: return zonetool::h1::WEAPCLASS_ADRENALINE;
			case WEAPCLASS_HEALTH: return zonetool::h1::WEAPCLASS_HEALTH;
			case WEAPCLASS_MUTE: return zonetool::h1::WEAPCLASS_MUTE;
			case WEAPCLASS_UNDERWATER: return zonetool::h1::WEAPCLASS_UNDERWATER;
			case WEAPCLASS_BALL: return zonetool::h1::WEAPCLASS_BALL;
			case WEAPCLASS_KNIFE: return zonetool::h1::WEAPCLASS_NON_PLAYER;
			default: return zonetool::h1::WEAPCLASS_RIFLE;
			}
		}

		zonetool::h1::playerAnimType_t convert_player_anim_type(const playerAnimType_t type)
		{
			switch (type)
			{
			case PLAYERANIMTYPE_NONE: return zonetool::h1::PLAYERANIMTYPE_NONE;
			case PLAYERANIMTYPE_OTHER: return zonetool::h1::PLAYERANIMTYPE_OTHER;
			case PLAYERANIMTYPE_PISTOL: return zonetool::h1::PLAYERANIMTYPE_PISTOL;
			case PLAYERANIMTYPE_SMG: return zonetool::h1::PLAYERANIMTYPE_SMG;
			case PLAYERANIMTYPE_AUTORIFLE: return zonetool::h1::PLAYERANIMTYPE_AUTORIFLE;
			case PLAYERANIMTYPE_SNIPER: return zonetool::h1::PLAYERANIMTYPE_SNIPER;
			case PLAYERANIMTYPE_ROCKETLAUNCHER: return zonetool::h1::PLAYERANIMTYPE_ROCKET_LAUNCHER;
			case PLAYERANIMTYPE_GRENADE: return zonetool::h1::PLAYERANIMTYPE_GRENADE;
			case PLAYERANIMTYPE_M203: return zonetool::h1::PLAYERANIMTYPE_M203;
			case PLAYERANIMTYPE_HOLD: return zonetool::h1::PLAYERANIMTYPE_HOLD;
			case PLAYERANIMTYPE_BRIEFCASE: return zonetool::h1::PLAYERANIMTYPE_BRIEFCASE;
			case PLAYERANIMTYPE_RIOTSHIELD: return zonetool::h1::PLAYERANIMTYPE_RIOTSHIELD;
			case PLAYERANIMTYPE_LAPTOP: return zonetool::h1::PLAYERANIMTYPE_LAPTOP;
			case PLAYERANIMTYPE_THROWINGKNIFE: return zonetool::h1::PLAYERANIMTYPE_THROWINGKNIFE;
			case PLAYERANIMTYPE_MINIGUN: return zonetool::h1::PLAYERANIMTYPE_MINIGUN;
			case PLAYERANIMTYPE_COMBATKNIFE: return zonetool::h1::PLAYERANIMTYPE_COMBATKNIFE;
			case PLAYERANIMTYPE_SHOVEL:
			case PLAYERANIMTYPE_HAMMER:
			case PLAYERANIMTYPE_WRENCH:
			case PLAYERANIMTYPE_TWOHANDEDMELEE:
			case PLAYERANIMTYPE_FISTS:
				return zonetool::h1::PLAYERANIMTYPE_COMBATKNIFE;
			default:
				return zonetool::h1::PLAYERANIMTYPE_AUTORIFLE;
			}
		}

		zonetool::h1::ImpactType convert_impact_type(const ImpactType type)
		{
			if (type == IMPACT_TYPE_MELEE)
			{
				return zonetool::h1::IMPACT_TYPE_NONE;
			}

			return static_cast<zonetool::h1::ImpactType>(type);
		}

		zonetool::h1::weapInventoryType_t convert_inventory_type(const weapInventoryType_t type)
		{
			switch (type)
			{
			case WEAPINVENTORY_PRIMARY: return zonetool::h1::WEAPINVENTORY_PRIMARY;
			case WEAPINVENTORY_OFFHAND: return zonetool::h1::WEAPINVENTORY_OFFHAND;
			case WEAPINVENTORY_ITEM: return zonetool::h1::WEAPINVENTORY_ITEM;
			case WEAPINVENTORY_EXCLUSIVE: return zonetool::h1::WEAPINVENTORY_EXCLUSIVE;
			case WEAPINVENTORY_SCAVENGER: return zonetool::h1::WEAPINVENTORY_SCAVENGER;
			default: return zonetool::h1::WEAPINVENTORY_PRIMARY;
			}
		}

		zonetool::h1::weapFireType_t convert_fire_type(const weapFireType_t type)
		{
			switch (type)
			{
			case WEAPON_FIRETYPE_FULLAUTO: return zonetool::h1::WEAPON_FIRETYPE_FULLAUTO;
			case WEAPON_FIRETYPE_SINGLESHOT: return zonetool::h1::WEAPON_FIRETYPE_SINGLESHOT;
			case WEAPON_FIRETYPE_BURSTFIRE2: return zonetool::h1::WEAPON_FIRETYPE_BURSTFIRE2;
			case WEAPON_FIRETYPE_BURSTFIRE3: return zonetool::h1::WEAPON_FIRETYPE_BURSTFIRE3;
			case WEAPON_FIRETYPE_BURSTFIRE4: return zonetool::h1::WEAPON_FIRETYPE_BURSTFIRE4;
			case WEAPON_FIRETYPE_DOUBLEBARREL: return zonetool::h1::WEAPON_FIRETYPE_DOUBLEBARREL;
			default: return zonetool::h1::WEAPON_FIRETYPE_SINGLESHOT;
			}
		}

		void copy_values(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->penetrateDepth = asset->penetrateDepth;
			weapon->burstFireCooldown = asset->burstFireCooldown;
			weapon->reticleCenterSize = asset->reticleCenterSize;
			weapon->reticleSideSize = asset->reticleSideSize;
			weapon->reticleMinOfs = asset->reticleMinOfs;
			static_assert(sizeof(weapon->standMove) == sizeof(asset->standMove));
			std::memcpy(weapon->standMove, asset->standMove, sizeof(weapon->standMove));
			static_assert(sizeof(weapon->standRot) == sizeof(asset->standRot));
			std::memcpy(weapon->standRot, asset->standRot, sizeof(weapon->standRot));
			static_assert(sizeof(weapon->strafeMove) == sizeof(asset->strafeMove));
			std::memcpy(weapon->strafeMove, asset->strafeMove, sizeof(weapon->strafeMove));
			static_assert(sizeof(weapon->strafeRot) == sizeof(asset->strafeRot));
			std::memcpy(weapon->strafeRot, asset->strafeRot, sizeof(weapon->strafeRot));
			static_assert(sizeof(weapon->duckedOfs) == sizeof(asset->duckedOfs));
			std::memcpy(weapon->duckedOfs, asset->duckedOfs, sizeof(weapon->duckedOfs));
			static_assert(sizeof(weapon->duckedMove) == sizeof(asset->duckedMove));
			std::memcpy(weapon->duckedMove, asset->duckedMove, sizeof(weapon->duckedMove));
			static_assert(sizeof(weapon->duckedRot) == sizeof(asset->duckedRot));
			std::memcpy(weapon->duckedRot, asset->duckedRot, sizeof(weapon->duckedRot));
			static_assert(sizeof(weapon->proneOfs) == sizeof(asset->proneOfs));
			std::memcpy(weapon->proneOfs, asset->proneOfs, sizeof(weapon->proneOfs));
			static_assert(sizeof(weapon->proneMove) == sizeof(asset->proneMove));
			std::memcpy(weapon->proneMove, asset->proneMove, sizeof(weapon->proneMove));
			static_assert(sizeof(weapon->proneRot) == sizeof(asset->proneRot));
			std::memcpy(weapon->proneRot, asset->proneRot, sizeof(weapon->proneRot));
			weapon->posMoveRate = asset->posMoveRate;
			weapon->posProneMoveRate = asset->posProneMoveRate;
			weapon->standMoveMinSpeed = asset->standMoveMinSpeed;
			weapon->duckedMoveMinSpeed = asset->duckedMoveMinSpeed;
			weapon->proneMoveMinSpeed = asset->proneMoveMinSpeed;
			weapon->posRotRate = asset->posRotRate;
			weapon->posProneRotRate = asset->posProneRotRate;
			weapon->startAmmo = asset->startAmmo;
			weapon->maxAmmo = asset->maxAmmo;
			weapon->minAmmoReq = asset->minAmmoReq;
			weapon->clipSize = asset->clipSize;
			weapon->shotCount = asset->shotCount;
			weapon->sharedAmmoCapIndex = asset->sharedAmmoCapIndex;
			weapon->sharedAmmoCap = asset->sharedAmmoCap;
			weapon->damage = asset->damage;
			weapon->playerDamage = asset->playerDamage;
			weapon->meleeDamage = asset->meleeDamage;
			weapon->damageType = asset->damageType;
			weapon->autoAimRange = asset->autoAimRange;
			weapon->aimAssistRange = asset->aimAssistRange;
			weapon->aimAssistRangeAds = asset->aimAssistRangeAds;
			weapon->aimPadding = asset->aimPadding;
			weapon->enemyCrosshairRange = asset->enemyCrosshairRange;
			weapon->moveSpeedScale = asset->moveSpeedScale;
			weapon->adsMoveSpeedScale = asset->adsMoveSpeedScale;
			weapon->sprintDurationScale = asset->sprintDurationScale;
			weapon->adsZoomFov = asset->adsZoomFov;
			weapon->adsZoomInFrac = asset->adsZoomInFrac;
			weapon->adsZoomOutFrac = asset->adsZoomOutFrac;
			weapon->adsBobFactor = asset->adsBobFactor;
			weapon->adsViewBobMult = asset->adsViewBobMult;
			weapon->hipSpreadStandMin = asset->hipSpreadStandMin;
			weapon->hipSpreadDuckedMin = asset->hipSpreadDuckedMin;
			weapon->hipSpreadProneMin = asset->hipSpreadProneMin;
			weapon->hipSpreadStandMax = asset->hipSpreadStandMax;
			weapon->hipSpreadSprintMax = asset->hipSpreadSprintMax;
			weapon->hipSpreadSlideMax = asset->hipSpreadSlideMax;
			weapon->hipSpreadDuckedMax = asset->hipSpreadDuckedMax;
			weapon->hipSpreadProneMax = asset->hipSpreadProneMax;
			weapon->hipSpreadDecayRate = asset->hipSpreadDecayRate;
			weapon->hipSpreadFireAdd = asset->hipSpreadFireAdd;
			weapon->hipSpreadTurnAdd = asset->hipSpreadTurnAdd;
			weapon->hipSpreadMoveAdd = asset->hipSpreadMoveAdd;
			weapon->hipSpreadDuckedDecay = asset->hipSpreadDuckedDecay;
			weapon->hipSpreadProneDecay = asset->hipSpreadProneDecay;
			weapon->hipReticleSidePos = asset->hipReticleSidePos;
			weapon->adsIdleAmount = asset->adsIdleAmount;
			weapon->hipIdleAmount = asset->hipIdleAmount;
			weapon->adsIdleSpeed = asset->adsIdleSpeed;
			weapon->hipIdleSpeed = asset->hipIdleSpeed;
			weapon->idleCrouchFactor = asset->idleCrouchFactor;
			weapon->idleProneFactor = asset->idleProneFactor;
			weapon->gunMaxPitch = asset->gunMaxPitch;
			weapon->gunMaxYaw = asset->gunMaxYaw;
			weapon->adsIdleLerpStartTime = asset->adsIdleLerpStartTime;
			weapon->adsIdleLerpTime = asset->adsIdleLerpTime;
			weapon->adsTransInTime = asset->adsTransInTime;
			weapon->adsTransInFromSprintTime = asset->adsTransInFromSprintTime;
			weapon->adsTransOutTime = asset->adsTransOutTime;
			weapon->swayMaxAngleSteadyAim = asset->swayMaxAngleSteadyAim;
			weapon->swayMaxAngle = asset->swayMaxAngle;
			weapon->swayLerpSpeed = asset->swayLerpSpeed;
			weapon->swayPitchScale = asset->swayPitchScale;
			weapon->swayYawScale = asset->swayYawScale;
			weapon->swayHorizScale = asset->swayHorizScale;
			weapon->swayVertScale = asset->swayVertScale;
			weapon->swayShellShockScale = asset->swayShellShockScale;
			weapon->adsSwayMaxAngle = asset->adsSwayMaxAngle;
			weapon->adsSwayLerpSpeed = asset->adsSwayLerpSpeed;
			weapon->adsSwayPitchScale = asset->adsSwayPitchScale;
			weapon->adsSwayYawScale = asset->adsSwayYawScale;
			weapon->adsSwayHorizScale = asset->adsSwayHorizScale;
			weapon->adsSwayVertScale = asset->adsSwayVertScale;
			weapon->adsViewErrorMin = asset->adsViewErrorMin;
			weapon->adsViewErrorMax = asset->adsViewErrorMax;
			weapon->adsFireAnimFrac = asset->adsFireAnimFrac;
			weapon->scopeDriftDelay = asset->scopeDriftDelay;
			weapon->scopeDriftLerpInTime = asset->scopeDriftLerpInTime;
			weapon->scopeDriftSteadyTime = asset->scopeDriftSteadyTime;
			weapon->scopeDriftLerpOutTime = asset->scopeDriftLerpOutTime;
			weapon->scopeDriftSteadyFactor = asset->scopeDriftSteadyFactor;
			weapon->scopeDriftUnsteadyFactor = asset->scopeDriftUnsteadyFactor;
			weapon->bobVerticalFactor = asset->bobVerticalFactor;
			weapon->bobHorizontalFactor = asset->bobHorizontalFactor;
			weapon->bobViewVerticalFactor = asset->bobViewVerticalFactor;
			weapon->bobViewHorizontalFactor = asset->bobViewHorizontalFactor;
			weapon->stationaryZoomFov = asset->stationaryZoomFov;
			weapon->stationaryZoomDelay = asset->stationaryZoomDelay;
			weapon->stationaryZoomLerpInTime = asset->stationaryZoomLerpInTime;
			weapon->stationaryZoomLerpOutTime = asset->stationaryZoomLerpOutTime;
			weapon->adsDofStart = asset->adsDofStart;
			weapon->adsDofEnd = asset->adsDofEnd;
			weapon->fireAnimLength = asset->fireAnimLength;
			weapon->fireAnimLengthAkimbo = asset->fireAnimLengthAkimbo;
			weapon->reloadAmmoAdd = asset->reloadAmmoAdd;
			weapon->reloadStartAdd = asset->reloadStartAdd;
			weapon->ammoDropStockMin = asset->ammoDropStockMin;
			weapon->ammoDropStockMax = asset->ammoDropStockMax;
			weapon->ammoDropClipPercentMin = asset->ammoDropClipPercentMin;
			weapon->ammoDropClipPercentMax = asset->ammoDropClipPercentMax;
			weapon->explosionRadius = asset->explosionRadius;
			weapon->explosionRadiusMin = asset->explosionRadiusMin;
			weapon->explosionInnerDamage = asset->explosionInnerDamage;
			weapon->explosionOuterDamage = asset->explosionOuterDamage;
			weapon->damageConeAngle = asset->damageConeAngle;
			weapon->projectileSpeed = asset->projectileSpeed;
			weapon->projectileSpeedUp = asset->projectileSpeedUp;
			weapon->projectileSpeedForward = asset->projectileSpeedForward;
			weapon->projectileActivateDist = asset->projectileActivateDist;
			weapon->projLifetime = asset->projLifetime;
			weapon->timeToAccelerate = asset->timeToAccelerate;
			weapon->projectileCurvature = asset->projectileCurvature;
			weapon->lowAmmoWarningThreshold = asset->lowAmmoWarningThreshold;
			weapon->ricochetChance = asset->ricochetChance;
			weapon->riotShieldHealth = asset->riotShieldHealth;
			weapon->riotShieldDamageMult = asset->riotShieldDamageMult;
			static_assert(sizeof(weapon->projectileColor) == sizeof(asset->projectileColor));
			std::memcpy(weapon->projectileColor, asset->projectileColor, sizeof(weapon->projectileColor));
			weapon->maxSteeringAccel = asset->maxSteeringAccel;
			weapon->projIgnitionDelay = asset->projIgnitionDelay;
			weapon->adsAimPitch = asset->adsAimPitch;
			weapon->adsCrosshairInFrac = asset->adsCrosshairInFrac;
			weapon->adsCrosshairOutFrac = asset->adsCrosshairOutFrac;
			weapon->adsGunKickReducedKickBullets = asset->adsGunKickReducedKickBullets;
			weapon->adsGunKickReducedKickPercent = asset->adsGunKickReducedKickPercent;
			weapon->adsGunKickPitchMin = asset->adsGunKickPitchMin;
			weapon->adsGunKickPitchMax = asset->adsGunKickPitchMax;
			weapon->adsGunKickYawMin = asset->adsGunKickYawMin;
			weapon->adsGunKickYawMax = asset->adsGunKickYawMax;
			weapon->adsGunKickMagMin = asset->adsGunKickMagMin;
			weapon->adsGunKickAccel = asset->adsGunKickAccel;
			weapon->adsGunKickSpeedMax = asset->adsGunKickSpeedMax;
			weapon->adsGunKickSpeedDecay = asset->adsGunKickSpeedDecay;
			weapon->adsGunKickStaticDecay = asset->adsGunKickStaticDecay;
			weapon->adsViewKickPitchMin = asset->adsViewKickPitchMin;
			weapon->adsViewKickPitchMax = asset->adsViewKickPitchMax;
			weapon->adsViewKickYawMin = asset->adsViewKickYawMin;
			weapon->adsViewKickYawMax = asset->adsViewKickYawMax;
			weapon->adsViewKickMagMin = asset->adsViewKickMagMin;
			weapon->adsViewKickCenterSpeed = asset->adsViewKickCenterSpeed;
			weapon->adsViewScatterMin = asset->adsViewScatterMin;
			weapon->adsViewScatterMax = asset->adsViewScatterMax;
			weapon->adsSpread = asset->adsSpread;
			weapon->hipGunKickReducedKickBullets = asset->hipGunKickReducedKickBullets;
			weapon->hipGunKickReducedKickPercent = asset->hipGunKickReducedKickPercent;
			weapon->hipGunKickPitchMin = asset->hipGunKickPitchMin;
			weapon->hipGunKickPitchMax = asset->hipGunKickPitchMax;
			weapon->hipGunKickYawMin = asset->hipGunKickYawMin;
			weapon->hipGunKickYawMax = asset->hipGunKickYawMax;
			weapon->hipGunKickMagMin = asset->hipGunKickMagMin;
			weapon->hipGunKickAccel = asset->hipGunKickAccel;
			weapon->hipGunKickSpeedMax = asset->hipGunKickSpeedMax;
			weapon->hipGunKickSpeedDecay = asset->hipGunKickSpeedDecay;
			weapon->hipGunKickStaticDecay = asset->hipGunKickStaticDecay;
			weapon->hipViewKickPitchMin = asset->hipViewKickPitchMin;
			weapon->hipViewKickPitchMax = asset->hipViewKickPitchMax;
			weapon->hipViewKickYawMin = asset->hipViewKickYawMin;
			weapon->hipViewKickYawMax = asset->hipViewKickYawMax;
			weapon->hipViewKickMagMin = asset->hipViewKickMagMin;
			weapon->hipViewKickCenterSpeed = asset->hipViewKickCenterSpeed;
			weapon->hipViewScatterMin = asset->hipViewScatterMin;
			weapon->hipViewScatterMax = asset->hipViewScatterMax;
			weapon->viewKickScale = asset->viewKickScale;
			weapon->positionReloadTransTime = asset->positionReloadTransTime;
			weapon->fightDist = asset->fightDist;
			weapon->maxDist = asset->maxDist;
			weapon->leftArc = asset->leftArc;
			weapon->rightArc = asset->rightArc;
			weapon->topArc = asset->topArc;
			weapon->bottomArc = asset->bottomArc;
			weapon->accuracy = asset->accuracy;
			weapon->aiSpread = asset->aiSpread;
			weapon->playerSpread = asset->playerSpread;
			static_assert(sizeof(weapon->minTurnSpeed) == sizeof(asset->minTurnSpeed));
			std::memcpy(weapon->minTurnSpeed, asset->minTurnSpeed, sizeof(weapon->minTurnSpeed));
			static_assert(sizeof(weapon->maxTurnSpeed) == sizeof(asset->maxTurnSpeed));
			std::memcpy(weapon->maxTurnSpeed, asset->maxTurnSpeed, sizeof(weapon->maxTurnSpeed));
			weapon->pitchConvergenceTime = asset->pitchConvergenceTime;
			weapon->yawConvergenceTime = asset->yawConvergenceTime;
			weapon->suppressTime = asset->suppressTime;
			weapon->maxRange = asset->maxRange;
			weapon->animHorRotateInc = asset->animHorRotateInc;
			weapon->playerPositionDist = asset->playerPositionDist;
			weapon->useHintStringIndex = asset->useHintStringIndex;
			weapon->dropHintStringIndex = asset->dropHintStringIndex;
			weapon->horizViewJitter = asset->horizViewJitter;
			weapon->vertViewJitter = asset->vertViewJitter;
			weapon->scanSpeed = asset->scanSpeed;
			weapon->scanAccel = asset->scanAccel;
			weapon->scanPauseTime = asset->scanPauseTime;
			weapon->minDamage = asset->minDamage;
			weapon->minPlayerDamage = asset->minPlayerDamage;
			weapon->maxDamageRange = asset->maxDamageRange;
			weapon->minDamageRange = asset->minDamageRange;
			weapon->signatureDamage = asset->signatureDamage;
			weapon->signatureMinDamage = asset->signatureMinDamage;
			weapon->signatureMaxDamageRange = asset->signatureMaxDamageRange;
			weapon->signatureMinDamageRange = asset->signatureMinDamageRange;
			weapon->destabilizationRateTime = asset->destabilizationRateTime;
			weapon->destabilizationCurvatureMax = asset->destabilizationCurvatureMax;
			weapon->destabilizeDistance = asset->destabilizeDistance;
			weapon->turretADSTime = asset->turretADSTime;
			weapon->turretFov = asset->turretFov;
			weapon->turretFovADS = asset->turretFovADS;
			weapon->turretScopeZoomRate = asset->turretScopeZoomRate;
			weapon->turretScopeZoomMin = asset->turretScopeZoomMin;
			weapon->turretScopeZoomMax = asset->turretScopeZoomMax;
			weapon->overheatUpRate = asset->overheatUpRate;
			weapon->overheatDownRate = asset->overheatDownRate;
			weapon->overheatCooldownRate = asset->overheatCooldownRate;
			weapon->overheatPenalty = asset->overheatPenalty;
			weapon->turretBarrelSpinSpeed = asset->turretBarrelSpinSpeed;
			weapon->turretBarrelSpinUpTime = asset->turretBarrelSpinUpTime;
			weapon->missileConeSoundRadiusAtTop = asset->missileConeSoundRadiusAtTop;
			weapon->missileConeSoundRadiusAtBase = asset->missileConeSoundRadiusAtBase;
			weapon->missileConeSoundHeight = asset->missileConeSoundHeight;
			weapon->missileConeSoundOriginOffset = asset->missileConeSoundOriginOffset;
			weapon->missileConeSoundVolumescaleAtCore = asset->missileConeSoundVolumescaleAtCore;
			weapon->missileConeSoundVolumescaleAtEdge = asset->missileConeSoundVolumescaleAtEdge;
			weapon->missileConeSoundVolumescaleCoreSize = asset->missileConeSoundVolumescaleCoreSize;
			weapon->missileConeSoundPitchAtTop = asset->missileConeSoundPitchAtTop;
			weapon->missileConeSoundPitchAtBottom = asset->missileConeSoundPitchAtBottom;
			weapon->missileConeSoundPitchTopSize = asset->missileConeSoundPitchTopSize;
			weapon->missileConeSoundPitchBottomSize = asset->missileConeSoundPitchBottomSize;
			weapon->missileConeSoundCrossfadeTopSize = asset->missileConeSoundCrossfadeTopSize;
			weapon->missileConeSoundCrossfadeBottomSize = asset->missileConeSoundCrossfadeBottomSize;
			weapon->aim_automelee_lerp = asset->aim_automelee_lerp;
			weapon->aim_automelee_range = asset->aim_automelee_range;
			weapon->aim_automelee_region_height = asset->aim_automelee_region_height;
			weapon->aim_automelee_region_width = asset->aim_automelee_region_width;
			weapon->player_meleeHeight = asset->player_meleeHeight;
			weapon->player_meleeRange = asset->player_meleeRange;
			weapon->player_meleeWidth = asset->player_meleeWidth;
			weapon->changedFireTime = asset->changedFireTime;
			weapon->changedFireTimeNumBullets = asset->changedFireTimeNumBullets;
			weapon->generateAmmo = asset->generateAmmo;
			weapon->ammoPerShot = asset->ammoPerShot;
			weapon->explodeCount = asset->explodeCount;
			weapon->rattleSoundType = asset->rattleSoundType;
			weapon->adsShouldShowCrosshair = asset->adsShouldShowCrosshair;
			weapon->adsCrosshairShouldScale = asset->adsCrosshairShouldScale;
			weapon->turretADSEnabled = asset->turretADSEnabled;
			weapon->knifeAlwaysAttached = asset->knifeAlwaysAttached;
			weapon->meleeOverrideValues = asset->meleeOverrideValues;
			weapon->riotShieldEnableDamage = asset->riotShieldEnableDamage;
			weapon->allowPrimaryWeaponPickup = asset->allowPrimaryWeaponPickup;
			weapon->sharedAmmo = asset->sharedAmmo;
			weapon->lockonSupported = asset->lockonSupported;
			weapon->requireLockonToFire = asset->requireLockonToFire;
			weapon->isAirburstWeapon = asset->isAirburstWeapon;
			weapon->bigExplosion = asset->bigExplosion;
			weapon->noAdsWhenMagEmpty = asset->noAdsWhenMagEmpty;
			weapon->avoidDropCleanup = asset->avoidDropCleanup;
			weapon->inheritsPerks = asset->inheritsPerks;
			weapon->crosshairColorChange = asset->crosshairColorChange;
			weapon->rifleBullet = asset->rifleBullet;
			weapon->armorPiercing = asset->armorPiercing;
			weapon->boltAction = asset->boltAction;
			weapon->aimDownSight = asset->aimDownSight;
			weapon->canHoldBreath = asset->canHoldBreath;
			weapon->meleeOnly = asset->meleeOnly;
			weapon->canVariableZoom = asset->canVariableZoom;
			weapon->rechamberWhileAds = asset->rechamberWhileAds;
			weapon->bulletExplosiveDamage = asset->bulletExplosiveDamage;
			weapon->cookOffHold = asset->cookOffHold;
			weapon->useBattery = asset->useBattery;
			weapon->reticleSpin45 = asset->reticleSpin45;
			weapon->clipOnly = asset->clipOnly;
			weapon->noAmmoPickup = asset->noAmmoPickup;
			weapon->disableSwitchToWhenEmpty = asset->disableSwitchToWhenEmpty;
			weapon->suppressAmmoReserveDisplay = asset->suppressAmmoReserveDisplay;
			weapon->motionTracker = asset->motionTracker;
			weapon->markableViewmodel = asset->markableViewmodel;
			weapon->noDualWield = asset->noDualWield;
			weapon->flipKillIcon = asset->flipKillIcon;
			weapon->noPartialReload = asset->noPartialReload;
			weapon->segmentedReload = asset->segmentedReload;
			weapon->multipleReload = asset->multipleReload;
			weapon->blocksProne = asset->blocksProne;
			weapon->silenced = asset->silenced;
			weapon->isRollingGrenade = asset->isRollingGrenade;
			weapon->projExplosionEffectForceNormalUp = asset->projExplosionEffectForceNormalUp;
			weapon->projExplosionEffectInheritParentDirection = asset->projExplosionEffectInheritParentDirection;
			weapon->projImpactExplode = asset->projImpactExplode;
			weapon->projTrajectoryEvents = asset->projTrajectoryEvents;
			weapon->projWhizByEnabled = asset->projWhizByEnabled;
			weapon->stickToPlayers = asset->stickToPlayers;
			weapon->stickToVehicles = asset->stickToVehicles;
			weapon->stickToTurrets = asset->stickToTurrets;
			weapon->thrownSideways = asset->thrownSideways;
			weapon->disableFiring = asset->disableFiring;
			weapon->timedDetonation = asset->timedDetonation;
			weapon->noCrumpleMissile = asset->noCrumpleMissile;
			weapon->fuseLitAfterImpact = asset->fuseLitAfterImpact;
			weapon->rotate = asset->rotate;
			weapon->holdButtonToThrow = asset->holdButtonToThrow;
			weapon->freezeMovementWhenFiring = asset->freezeMovementWhenFiring;
			weapon->outlineEnemies = asset->outlineEnemies;
			weapon->altModeSameWeapon = asset->altModeSameWeapon;
			weapon->turretBarrelSpinEnabled = asset->turretBarrelSpinEnabled;
			weapon->missileConeSoundEnabled = asset->missileConeSoundEnabled;
			weapon->missileConeSoundPitchshiftEnabled = asset->missileConeSoundPitchshiftEnabled;
			weapon->missileConeSoundCrossfadeEnabled = asset->missileConeSoundCrossfadeEnabled;
			weapon->offhandHoldIsCancelable = asset->offhandHoldIsCancelable;
			weapon->doNotAllowAttachmentsToOverrideSpread = asset->doNotAllowAttachmentsToOverrideSpread;
			weapon->useFastReloadAnims = asset->useFastReloadAnims;
			weapon->reloadStopsAlt = asset->reloadStopsAlt;
			weapon->useScopeDrift = asset->useScopeDrift;
			weapon->alwaysShatterGlassOnImpact = asset->alwaysShatterGlassOnImpact;
			weapon->notifyOnPlayerImpact = asset->notifyOnPlayerImpact;
			weapon->decreasingKick = asset->decreasingKick;
			weapon->counterSilencer = asset->counterSilencer;
			weapon->projSuppressedByEMP = asset->projSuppressedByEMP;
			weapon->projDisabledByEMP = asset->projDisabledByEMP;
			weapon->autosimDisableVariableRate = asset->autosimDisableVariableRate;
			weapon->projPlayTrailEffectForOwnerOnly = asset->projPlayTrailEffectForOwnerOnly;
			weapon->projPlayBeaconEffectForOwnerOnly = asset->projPlayBeaconEffectForOwnerOnly;
			weapon->projKillTrailEffectOnDeath = asset->projKillTrailEffectOnDeath;
			weapon->projKillBeaconEffectOnDeath = asset->projKillBeaconEffectOnDeath;
			weapon->reticleDetonateHide = asset->reticleDetonateHide;
			weapon->cloaked = asset->cloaked;
			weapon->adsHideWeapon = asset->adsHideWeapon;
			weapon->usesSniperScope = asset->usesSniperScope;
			weapon->hasTransientModels = asset->hasTransientModels;
			weapon->signatureAmmoAlternate = asset->signatureAmmoAlternate;
			weapon->useScriptCallbackForHit = asset->useScriptCallbackForHit;
			weapon->adsDofPhysicalFstop = asset->adsDofPhysicalFstop;
			weapon->adsDofPhysicalFocusDistance = asset->adsDofPhysicalFocusDistance;
			weapon->autosimSpeedScale = asset->autosimSpeedScale;
		}

		void copy_sounds(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			weapon->pickupSound = convert_sound(asset->pickupSound);
			weapon->pickupSoundPlayer = convert_sound(asset->pickupSoundPlayer);
			weapon->ammoPickupSound = convert_sound(asset->ammoPickupSound);
			weapon->ammoPickupSoundPlayer = convert_sound(asset->ammoPickupSoundPlayer);
			weapon->projectileSound = convert_sound(asset->projectileSound);
			weapon->pullbackSound = convert_sound(asset->pullbackSound);
			weapon->pullbackSoundPlayer = convert_sound(asset->pullbackSoundPlayer);
			weapon->fireSound = convert_sound(asset->fireSound);
			weapon->fireSoundPlayer = convert_sound(asset->fireSoundPlayer);
			weapon->fireSoundPlayerAkimbo = convert_sound(asset->fireSoundPlayerAkimbo);
			weapon->fireLoopSound = convert_sound(asset->fireLoopSound);
			weapon->fireLoopSoundPlayer = convert_sound(asset->fireLoopSoundPlayer);
			weapon->fireLoopEndPointSound = convert_sound(asset->fireLoopEndPointSound);
			weapon->fireLoopEndPointSoundPlayer = convert_sound(asset->fireLoopEndPointSoundPlayer);
			weapon->fireStopSound = convert_sound(asset->fireStopSound);
			weapon->fireStopSoundPlayer = convert_sound(asset->fireStopSoundPlayer);
			weapon->fireLastSound = convert_sound(asset->fireLastSound);
			weapon->fireLastSoundPlayer = convert_sound(asset->fireLastSoundPlayer);
			weapon->fireFirstSound = convert_sound(asset->fireFirstSound);
			weapon->fireFirstSoundPlayer = convert_sound(asset->fireFirstSoundPlayer);
			weapon->fireCustomSound = convert_sound(asset->fireCustomSound);
			weapon->fireCustomSoundPlayer = convert_sound(asset->fireCustomSoundPlayer);
			weapon->emptyFireSound = convert_sound(asset->emptyFireSound);
			weapon->emptyFireSoundPlayer = convert_sound(asset->emptyFireSoundPlayer);
			weapon->adsRequiredFireSoundPlayer = convert_sound(asset->adsRequiredFireSoundPlayer);
			weapon->meleeSwipeSound = convert_sound(asset->meleeSwipeSound);
			weapon->meleeSwipeSoundPlayer = convert_sound(asset->meleeSwipeSoundPlayer);
			weapon->meleeHitSound = convert_sound(asset->meleeHitSound);
			weapon->meleeHitSoundPlayer = convert_sound(asset->meleeHitSoundPlayer);
			weapon->meleeMissSound = convert_sound(asset->meleeMissSound);
			weapon->meleeMissSoundPlayer = convert_sound(asset->meleeMissSoundPlayer);
			weapon->rechamberSound = convert_sound(asset->rechamberSound);
			weapon->rechamberSoundPlayer = convert_sound(asset->rechamberSoundPlayer);
			weapon->reloadSound = convert_sound(asset->reloadSound);
			weapon->reloadSoundPlayer = convert_sound(asset->reloadSoundPlayer);
			weapon->reloadEmptySound = convert_sound(asset->reloadEmptySound);
			weapon->reloadEmptySoundPlayer = convert_sound(asset->reloadEmptySoundPlayer);
			weapon->reloadStartSound = convert_sound(asset->reloadStartSound);
			weapon->reloadStartSoundPlayer = convert_sound(asset->reloadStartSoundPlayer);
			weapon->reloadEndSound = convert_sound(asset->reloadEndSound);
			weapon->reloadEndSoundPlayer = convert_sound(asset->reloadEndSoundPlayer);
			weapon->detonateSound = convert_sound(asset->detonateSound);
			weapon->detonateSoundPlayer = convert_sound(asset->detonateSoundPlayer);
			weapon->nightVisionWearSound = convert_sound(asset->nightVisionWearSound);
			weapon->nightVisionWearSoundPlayer = convert_sound(asset->nightVisionWearSoundPlayer);
			weapon->nightVisionRemoveSound = convert_sound(asset->nightVisionRemoveSound);
			weapon->nightVisionRemoveSoundPlayer = convert_sound(asset->nightVisionRemoveSoundPlayer);
			weapon->raiseSound = convert_sound(asset->raiseSound);
			weapon->raiseSoundPlayer = convert_sound(asset->raiseSoundPlayer);
			weapon->firstRaiseSound = convert_sound(asset->firstRaiseSound);
			weapon->firstRaiseSoundPlayer = convert_sound(asset->firstRaiseSoundPlayer);
			weapon->altSwitchSound = convert_sound(asset->altSwitchSound);
			weapon->altSwitchSoundPlayer = convert_sound(asset->altSwitchSoundPlayer);
			weapon->putawaySound = convert_sound(asset->putawaySound);
			weapon->putawaySoundPlayer = convert_sound(asset->putawaySoundPlayer);
			weapon->scanSound = convert_sound(asset->scanSound);
			weapon->changeVariableZoomSound = convert_sound(asset->changeVariableZoomSound);
			weapon->adsUpSound = convert_sound(asset->adsUpSound);
			weapon->adsDownSound = convert_sound(asset->adsDownSound);
			weapon->adsCrosshairEnemySound = convert_sound(asset->adsCrosshairEnemySound);
			weapon->bounceSound = convert_surface_sounds(asset->bounceSound, allocator);
			weapon->rollingSound = convert_surface_sounds(asset->rollingSound, allocator);
			weapon->turretOverheatSound = convert_sound(asset->turretOverheatSound);
			weapon->turretBarrelSpinMaxSnd = convert_sound(asset->turretBarrelSpinMaxSnd);
			for (auto i = 0; i < 4; i++)
			{
				weapon->turretBarrelSpinUpSnd[i] = convert_sound(asset->turretBarrelSpinUpSnd[i]);
			}
			for (auto i = 0; i < 4; i++)
			{
				weapon->turretBarrelSpinDownSnd[i] = convert_sound(asset->turretBarrelSpinDownSnd[i]);
			}
			weapon->missileConeSoundAlias = convert_sound(asset->missileConeSoundAlias);
			weapon->missileConeSoundAliasAtBase = convert_sound(asset->missileConeSoundAliasAtBase);
			weapon->projExplosionSound = convert_sound(asset->projExplosionSound);
			weapon->projDudSound = convert_sound(asset->projDudSound);
			weapon->projIgnitionSound = convert_sound(asset->projIgnitionSound);
		}

		void copy_effects(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->viewFlashEffect = convert_effect(asset->viewFlashEffect);
			weapon->viewBodyFlashEffect = convert_effect(asset->viewBodyFlashEffect);
			weapon->worldFlashEffect = convert_effect(asset->worldFlashEffect);
			weapon->viewFlashADSEffect = convert_effect(asset->viewFlashADSEffect);
			weapon->viewBodyFlashADSEffect = convert_effect(asset->viewBodyFlashADSEffect);
			weapon->signatureViewFlashEffect = convert_effect(asset->signatureViewFlashEffect);
			weapon->signatureViewBodyFlashEffect = convert_effect(asset->signatureViewBodyFlashEffect);
			weapon->signatureWorldFlashEffect = convert_effect(asset->signatureWorldFlashEffect);
			weapon->signatureViewFlashADSEffect = convert_effect(asset->signatureViewFlashADSEffect);
			weapon->signatureViewBodyFlashADSEffect = convert_effect(asset->signatureViewBodyFlashADSEffect);
			weapon->meleeHitEffect = convert_effect(asset->meleeHitEffect);
			weapon->meleeMissEffect = convert_effect(asset->meleeMissEffect);
			weapon->viewShellEjectEffect = convert_effect(asset->viewShellEjectEffect);
			weapon->worldShellEjectEffect = convert_effect(asset->worldShellEjectEffect);
			weapon->viewLastShotEjectEffect = convert_effect(asset->viewLastShotEjectEffect);
			weapon->worldLastShotEjectEffect = convert_effect(asset->worldLastShotEjectEffect);
			weapon->viewMagEjectEffect = convert_effect(asset->viewMagEjectEffect);
			weapon->turretOverheatEffect = convert_effect(asset->turretOverheatEffect);
			weapon->projExplosionEffect = convert_effect(asset->projExplosionEffect);
			weapon->projDudEffect = convert_effect(asset->projDudEffect);
			weapon->projTrailEffect = convert_effect(asset->projTrailEffect);
			weapon->projBeaconEffect = convert_effect(asset->projBeaconEffect);
			weapon->projIgnitionEffect = convert_effect(asset->projIgnitionEffect);
		}

		void copy_materials(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->reticleCenter = convert_material(asset->reticleCenter);
			weapon->reticleSide = convert_material(asset->reticleSide);
			weapon->hudIcon = convert_material(asset->hudIcon);
			weapon->pickupIcon = convert_material(asset->pickupIcon);
			weapon->ammoCounterIcon = convert_material(asset->ammoCounterIcon);
			weapon->killIcon = convert_material(asset->killIcon);
			weapon->dpadIcon = convert_material(asset->dpadIcon);
			weapon->hudProximityWarningIcon = convert_material(asset->hudProximityWarningIcon);
		}

		void copy_strings(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->lobWorldModelName = asset->lobWorldModelName;
			weapon->szAdsrBaseSetting = asset->szAdsrBaseSetting;
			weapon->szAmmoName = asset->szAmmoName;
			weapon->szClipName = asset->szClipName;
			weapon->szSharedAmmoCapName = asset->szSharedAmmoCapName;
			weapon->szUseHintString = asset->szUseHintString;
			weapon->dropHintString = asset->dropHintString;
			weapon->fireRumble = asset->fireRumble;
			weapon->meleeImpactRumble = asset->meleeImpactRumble;
			weapon->turretBarrelSpinRumble = asset->turretBarrelSpinRumble;
			weapon->projectileName = asset->projectileName;
			weapon->szScript = asset->szScript;
		}

		void copy_enums(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->playerAnimType = convert_player_anim_type(asset->playerAnimType);
			weapon->weapType = convert_weap_type(asset->weapType);
			weapon->weapClass = convert_weap_class(asset->weapClass);
			weapon->impactType = convert_impact_type(asset->impactType);
			weapon->inventoryType = convert_inventory_type(asset->inventoryType);
			weapon->fireType = convert_fire_type(asset->fireType);
			weapon->penetrateType = static_cast<zonetool::h1::PenetrateType>(asset->penetrateType);
			weapon->greebleType = static_cast<zonetool::h1::weapGreebleType_t>(asset->greebleType);
			weapon->activeReticleType = static_cast<zonetool::h1::activeReticleType_t>(asset->activeReticleType);
			weapon->ammoCounterClip = static_cast<zonetool::h1::ammoCounterClipType_t>(asset->ammoCounterClip);
			weapon->overlayInterface = static_cast<zonetool::h1::WeapOverlayInteface_t>(asset->overlayInterface);
			weapon->fireBarrels = static_cast<zonetool::h1::weapFireBarrels_t>(asset->fireBarrels);
			weapon->adsFireMode = static_cast<zonetool::h1::weapAdsFireMode_t>(asset->adsFireMode);
			weapon->autoReloadType = static_cast<zonetool::h1::weapAutoReloadType_t>(asset->autoReloadType);
			weapon->autoHolsterType = static_cast<zonetool::h1::weapAutoHolsterType_t>(asset->autoHolsterType);
			weapon->offhandClass = static_cast<zonetool::h1::OffhandClass>(asset->offhandClass);
			weapon->stance = static_cast<zonetool::h1::weapStance_t>(asset->stance);
			weapon->hudIconRatio = static_cast<zonetool::h1::weaponIconRatioType_t>(asset->hudIconRatio);
			weapon->pickupIconRatio = static_cast<zonetool::h1::weaponIconRatioType_t>(asset->pickupIconRatio);
			weapon->ammoCounterIconRatio = static_cast<zonetool::h1::weaponIconRatioType_t>(asset->ammoCounterIconRatio);
			weapon->killIconRatio = static_cast<zonetool::h1::weaponIconRatioType_t>(asset->killIconRatio);
			weapon->dpadIconRatio = static_cast<zonetool::h1::weaponIconRatioType_t>(asset->dpadIconRatio);
			weapon->projExplosion = static_cast<zonetool::h1::weapProjExposion_t>(asset->projExplosion);
			weapon->stickiness = static_cast<zonetool::h1::WeapStickinessType>(asset->stickiness);
			weapon->guidedMissileType = static_cast<zonetool::h1::guidedMissileType_t>(asset->guidedMissileType);
			weapon->fireTimeInterpolationType = static_cast<zonetool::h1::weapFireTimeInterpolation_t>(asset->fireTimeInterpolationType);
		}

		void copy_models(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			weapon->gunModel = allocator.allocate_array<zonetool::h1::XModel*>(2);
			weapon->worldModel = allocator.allocate_array<zonetool::h1::XModel*>(2);
			for (auto i = 0; i < 2; i++)
			{
				weapon->gunModel[i] = asset->gunModel ? convert_model(asset->gunModel[i]) : nullptr;
				weapon->worldModel[i] = asset->worldModel ? convert_model(asset->worldModel[i]) : nullptr;
			}

			weapon->worldClipModel = convert_model(asset->worldClipModel);
			weapon->rocketModel = convert_model(asset->rocketModel);
			weapon->stowOffsetModel = convert_model(asset->stowOffsetModel);
			weapon->projectileModel = convert_model(asset->projectileModel);

			if (asset->physPreset)
			{
				const auto* world = asset->worldModel ? asset->worldModel[0] : nullptr;
				weapon->physPreset = name_reference<zonetool::h1::PhysPreset>(xmodel::reference_phys_preset(world, asset->physPreset), allocator);
			}

			if (asset->physCollmap)
			{
				weapon->physCollmap = name_reference<zonetool::h1::PhysCollmap>(physcollmap::reference(asset->physCollmap), allocator);
			}
		}

		zonetool::h1::XAnimParts** convert_anims(XAnimParts** anims, utils::memory::allocator& allocator)
		{
			if (!anims)
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<zonetool::h1::XAnimParts*>(zonetool::h1::NUM_WEAP_ANIMS);
			for (const auto& [s2_anim, h1_anim] : anim_map)
			{
				if (!result[h1_anim])
				{
					result[h1_anim] = convert_anim(anims[s2_anim]);
				}
			}

			return result;
		}

		// ---- attachments (the non-default WWII attachments become H1 attachments "s2<name without _>") ----

		std::unordered_set<std::string> dumped_attachments;

		std::optional<zonetool::h1::weapAnimFiles_t> h1_anim_index(const unsigned char s2_index)
		{
			for (const auto& [s2_anim, h1_anim] : anim_map)
			{
				if (s2_anim == s2_index)
				{
					return h1_anim;
				}
			}

			return {};
		}

		std::string h1_attachment_name(const char* name)
		{
			std::string result = "s2";
			for (const auto* c = name; *c; c++)
			{
				if (*c != '_')
				{
					result += static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
				}
			}

			return result;
		}

		bool is_suppressor(const WeaponAttachment* attachment)
		{
			return std::string_view(attachment->szInternalName).find("suppressor") != std::string_view::npos;
		}

		// attachments H1 has no equivalent for: alt weapons (grenade launchers), knives, shields, akimbo
		bool is_supported(const WeaponAttachment* attachment)
		{
			if (!attachment || !attachment->szInternalName)
			{
				return false;
			}

			const std::string_view name = attachment->szInternalName;
			if (attachment->riotShield || attachment->tacticalKnife || name.starts_with("akimbo")
				|| name.starts_with("grenade_launcher") || name.starts_with("shield") || name.ends_with("_zm")
				|| name == "zk_alt" || name == "m30_rifle")
			{
				return false;
			}

			return is_suppressor(attachment) || !attachment->treatAsAltWeapon;
		}

		const std::unordered_map<std::string_view, std::string_view> s2_field_renames =
		{
			{"stateTimers.inspectTime", "inspectAnimTime"},
			{"dpadIconShowsAmmo", "actionSlotShowAmmo"},
			{"detonatesOnEmptyThrow", "hasDetonatorEmptyThrow"},
			{"detonatesOnDoubleTap", "hasDetonatorDoubleTap"},
			{"mid1Damage", "midDamage"},
			{"mid1PlayerDamage", "midPlayerDamage"},
			{"signatureMid1Damage", "signatureMidDamage"},
			{"mid2Damage", ""},
			{"mid2PlayerDamage", ""},
			{"mid1DamageRange", ""},
			{"mid2DamageRange", ""},
			{"meleeChargeDamage", ""},
			{"altModeSameWeapon", ""},
			{"silenced", ""},
		};

		std::optional<zonetool::h1::WAField> convert_attachment_field(const std::string& name, const AttachmentField& field, const char* attachment)
		{
			zonetool::h1::WAField result{};
			result.index = field.index;
			result.type = field.type;

			switch (field.type)
			{
			case WAFIELD_TYPE_INT:
			case WAFIELD_TYPE_BOOL:
			case WAFIELD_TYPE_FLOAT:
			case WAFIELD_TYPE_MILLISECONDS:
				if (field.code == WAFIELD_CODE_MULTIPLY)
				{
					result.code = zonetool::h1::FIELD_OP_NUMBER_MULTIPLY;
					result.parm.p_float = field.value.floatValue;
					return result;
				}

				if (field.code != WAFIELD_CODE_SET)
				{
					return {};
				}

				result.code = zonetool::h1::FIELD_OP_NUMBER_SET;
				if (field.type == WAFIELD_TYPE_INT)
				{
					result.parm.p_float = static_cast<float>(field.value.intValue);
				}
				else if (field.type == WAFIELD_TYPE_BOOL)
				{
					result.parm.p_float = field.value.intValue ? 1.0f : 0.0f;
				}
				else if (field.type == WAFIELD_TYPE_MILLISECONDS)
				{
					result.parm.p_float = static_cast<float>(field.value.intValue) / 1000.0f;
				}
				else
				{
					result.parm.p_float = field.value.floatValue;
				}

				return result;
			default:
				break;
			}

			// strings and assets
			result.code = zonetool::h1::FIELD_OP_STRING_SET;
			const auto* value = field.value.string;
			if (!value || !*value)
			{
				result.parm.string = "";
				return result;
			}

			switch (field.type)
			{
			case WAFIELD_TYPE_STRING:
				result.parm.string = value;
				return result;
			case WAFIELD_TYPE_SOUND:
				if (!sound::dump_used(value))
				{
					return {};
				}
				result.parm.string = value;
				return result;
			case WAFIELD_TYPE_FX:
				if (auto* fx = db_find_x_asset_header_safe(ASSET_TYPE_FX, value).fx)
				{
					fxeffectdef::dump(fx);
					result.parm.string = value;
					return result;
				}
				return {};
			case WAFIELD_TYPE_MODEL:
				if (auto* model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, value).model)
				{
					static utils::memory::allocator model_allocator;
					if (auto* converted = weapon_models::convert_model(model, model_allocator))
					{
						result.parm.string = converted->name;
						return result;
					}
				}
				return {};
			case WAFIELD_TYPE_ANIM:
			{
				const auto h1_index = h1_anim_index(field.index);
				if (!h1_index || !xanim::dump_view_anim(value))
				{
					return {};
				}
				result.index = static_cast<unsigned char>(*h1_index);
				result.parm.string = value;
				return result;
			}
			default:
				ZONETOOL_WARNING("attachment \"%s\": field \"%s\" of type %u is not converted", attachment, name.data(), field.type);
				return {};
			}
		}

		zonetool::h1::XModel** convert_attachment_models(XModel** models, const std::size_t count, utils::memory::allocator& allocator)
		{
			auto** result = allocator.allocate_array<zonetool::h1::XModel*>(count);
			for (auto i = 0u; models && i < count; i++)
			{
				if (models[i] && models[i]->name)
				{
					result[i] = weapon_models::convert_model(models[i], allocator);
				}
			}

			return result;
		}

		zonetool::h1::AttachmentType convert_attachment_type(const WeaponAttachment* attachment)
		{
			if (is_suppressor(attachment))
			{
				return zonetool::h1::ATTACHMENT_OTHER;
			}

			switch (attachment->type)
			{
			case ATTACHMENT_SCOPE:
				return zonetool::h1::ATTACHMENT_SCOPE;
			case ATTACHMENT_UNDERBARREL:
				return zonetool::h1::ATTACHMENT_UNDERBARREL;
			default:
				return zonetool::h1::ATTACHMENT_OTHER;
			}
		}

		std::string gun_family(const WeaponCompleteDef* weapon)
		{
			const std::string name(weapon->szInternalName ? weapon->szInternalName : "");
			return name.substr(0, std::min(name.find("_loot"), name.rfind("_mp")));
		}

		bool is_of_one_gun(const WeaponCompleteDef* weapon, const WeaponAttachment* attachment)
		{
			auto result = true;
			db_enum_assets(ASSET_TYPE_WEAPON, [&](void* asset)
			{
				const auto* other = static_cast<const WeaponCompleteDef*>(asset);
				for (auto i = 0; result && other->attachments && i < other->numAttachments; i++)
				{
					result = other->attachments[i] != attachment || gun_family(other) == gun_family(weapon);
				}
			});

			return result;
		}

		const char* const extended_magazine_tags[]{"tag_clip_extmag", "tag_clip_extmag_bullet", "tag_clip_bullet_extmag"};

		void hide_extended_magazine(zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			auto* tags = allocator.allocate_array<zonetool::h1::scr_string_t>(32);
			if (weapon->hideTags)
			{
				std::memcpy(tags, weapon->hideTags, sizeof(zonetool::h1::scr_string_t) * 32);
			}

			auto next = 0;
			for (const auto* tag : extended_magazine_tags)
			{
				while (next < 32 && tags[next])
				{
					next++;
				}

				if (next < 32)
				{
					tags[next] = static_cast<zonetool::h1::scr_string_t>(SL_GetString(tag));
				}
			}

			weapon->hideTags = tags;
		}

		void dump_attachment(const WeaponCompleteDef* weapon, const WeaponAttachment* source, const std::string& name)
		{
			if (!dumped_attachments.insert(name).second)
			{
				return;
			}

			utils::memory::allocator allocator;
			auto* attachment = allocator.allocate<zonetool::h1::WeaponAttachment>();
			attachment->szInternalName = allocator.duplicate_string(name);
			attachment->szDisplayName = source->szDisplayName;
			attachment->type = convert_attachment_type(source);
			attachment->weaponType = convert_weap_type(source->weaponType);
			attachment->weapClass = convert_weap_class(source->weapClass);
			attachment->greebleType = static_cast<zonetool::h1::weapGreebleType_t>(source->greebleType);
			attachment->worldModels = convert_attachment_models(source->worldModels, 2, allocator);
			attachment->viewModels = convert_attachment_models(source->viewModels, 2, allocator);
			if (source->reticleViewModels)
			{
				attachment->reticleViewModels = allocator.allocate_array<zonetool::h1::XModel*>(64);
				for (auto i = 0; i < 64; i++)
				{
					auto* reticle = source->reticleViewModels[i];
					if (reticle && reticle->name)
					{
						xmodel::reference(reticle);
						if (xmodel::is_dumped(reticle->name))
						{
							attachment->reticleViewModels[i] = reinterpret_cast<zonetool::h1::XModel*>(reticle);
						}
					}
				}
			}

			attachment->hideIronSightsWithThisAttachment = source->hideIronSightsWithThisAttachment;
			attachment->showMasterRail = source->showMasterRail;
			attachment->showSideRail = source->showSideRail;
			attachment->riotShield = source->riotShield;
			attachment->automaticAttachment = source->automaticAttachment;

			std::vector<std::pair<unsigned short, zonetool::h1::WAField>> fields;
			for (auto i = 0; source->fields && source->fieldOffsets && i < source->fieldCount; i++)
			{
				const auto s2_name = zonetool::s2::weapon_field_name(source->fieldOffsets[i]);
				if (!s2_name || s2_name->starts_with("stateTimers.alt") || s2_name->starts_with("akimboStateTimers"))
				{
					continue;
				}

				auto h1_name = *s2_name;
				if (const auto rename = s2_field_renames.find(h1_name); rename != s2_field_renames.end())
				{
					if (rename->second.empty())
					{
						continue;
					}
					h1_name = rename->second;
				}

				const auto offset = zonetool::h1::weapon_field_offset(h1_name);
				if (!offset)
				{
					ZONETOOL_WARNING("attachment \"%s\": field \"%s\" has no H1 field", source->szInternalName, s2_name->data());
					continue;
				}

				if (const auto converted = convert_attachment_field(h1_name, source->fields[i], source->szInternalName))
				{
					fields.emplace_back(*offset, *converted);
				}
			}

			if (is_suppressor(source))
			{
				if (const auto offset = zonetool::h1::weapon_field_offset("silenced"))
				{
					zonetool::h1::WAField silenced{};
					silenced.type = zonetool::h1::WAFIELD_TYPE_BOOL;
					silenced.code = zonetool::h1::FIELD_OP_NUMBER_SET;
					silenced.parm.p_float = 1.0f;
					fields.emplace_back(*offset, silenced);
				}
			}

			if (const auto gun = is_of_one_gun(weapon, source) ? weapon_models::open_behind_lens(weapon, source, allocator) : std::nullopt)
			{
				zonetool::h1::WAField model{};
				model.type = zonetool::h1::WAFIELD_TYPE_MODEL;
				model.code = zonetool::h1::FIELD_OP_STRING_SET;
				model.parm.string = allocator.duplicate_string(*gun);
				fields.emplace_back(*zonetool::h1::weapon_field_offset("gunModel"), model);
			}

			if (source->extendedMag && (!source->viewModels || !source->viewModels[0]))
			{
				attachment->hideTags = allocator.allocate_array<zonetool::h1::scr_string_t>(4);
				attachment->showTags = allocator.allocate_array<zonetool::h1::scr_string_t>(4);
				attachment->hideTags[0] = static_cast<zonetool::h1::scr_string_t>(SL_GetString("tag_clip_base"));
				for (auto i = 0u; i < std::size(extended_magazine_tags); i++)
				{
					attachment->showTags[i] = static_cast<zonetool::h1::scr_string_t>(SL_GetString(extended_magazine_tags[i]));
				}
			}

			attachment->numFields = static_cast<unsigned int>(fields.size());
			attachment->fieldOffsets = allocator.allocate_array<unsigned short>(std::max<std::size_t>(fields.size(), 1));
			attachment->fields = allocator.allocate_array<zonetool::h1::WAField>(std::max<std::size_t>(fields.size(), 1));
			for (auto i = 0u; i < fields.size(); i++)
			{
				attachment->fieldOffsets[i] = fields[i].first;
				attachment->fields[i] = fields[i].second;
			}

			zonetool::h1::weapon_attachment::dump(attachment);
			add_csv_row("attachment", name);
		}

		// the gun's own attachment list, anim/sound/fx overrides renumbered to it
		void convert_attachments(const WeaponCompleteDef* source, zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			if (!source->attachments || !source->numAttachments)
			{
				return;
			}

			const auto defaults = weapon_models::default_indices(source);
			std::unordered_map<unsigned char, std::string> names;
			std::vector<zonetool::h1::WeaponAttachment*> attachments;
			for (auto i = 1; i <= source->numAttachments && attachments.size() < 255; i++)
			{
				const auto* attachment = source->attachments[i - 1];
				if (defaults.contains(static_cast<unsigned char>(i)) || !is_supported(attachment))
				{
					continue;
				}

				const auto name = h1_attachment_name(attachment->szInternalName);
				dump_attachment(source, attachment, name);

				auto* stub = allocator.allocate<zonetool::h1::WeaponAttachment>();
				stub->szInternalName = allocator.duplicate_string(name);
				attachments.emplace_back(stub);
				names.emplace(static_cast<unsigned char>(i), name);
			}

			if (attachments.empty())
			{
				return;
			}

			const auto by_name = [](const auto* attachment) { return std::string_view(attachment->szInternalName); };
			std::ranges::sort(attachments, {}, by_name); // the order in a class name
			std::unordered_map<unsigned char, unsigned char> h1_index;
			for (const auto& [index, name] : names)
			{
				h1_index[index] = static_cast<unsigned char>(std::ranges::find(attachments, name, by_name) - attachments.begin() + 1);
			}

			weapon->numAttachments = static_cast<unsigned char>(attachments.size());
			weapon->attachments = allocator.allocate_array<zonetool::h1::WeaponAttachment*>(attachments.size());
			std::ranges::copy(attachments, weapon->attachments);

			// an override applies to this gun's attachments when every attachment it names is either a default one
			// (already part of the gun) or one of the converted ones; returns the H1 pair, or nothing
			const auto remap = [&](const unsigned char a1, const unsigned char a2) -> std::optional<std::pair<unsigned char, unsigned char>>
			{
				std::vector<unsigned char> wanted;
				for (const auto a : {a1, a2})
				{
					if (!a || defaults.contains(a))
					{
						continue;
					}

					const auto found = h1_index.find(a);
					if (found == h1_index.end())
					{
						return {};
					}
					wanted.emplace_back(found->second);
				}

				if (wanted.empty())
				{
					return {};
				}

				std::ranges::sort(wanted);
				return std::make_pair(wanted[0], wanted.size() > 1 ? wanted[1] : static_cast<unsigned char>(0));
			};

			std::vector<zonetool::h1::AnimOverrideEntry> anims;
			for (auto i = 0; source->animOverrides && i < source->numAnimOverrides; i++)
			{
				const auto& entry = source->animOverrides[i];
				const auto pair = remap(entry.attachment1, entry.attachment2);
				const auto index = h1_anim_index(entry.animTreeType);
				auto* anim = entry.overrideAnim ? entry.overrideAnim : entry.altmodeAnim;
				if (entry.animHand || !pair || !index || *index == zonetool::h1::WEAP_ANIM_ALT_RAISE || *index == zonetool::h1::WEAP_ANIM_ALT_DROP)
				{
					continue;
				}

				auto* converted = convert_anim(anim);
				if (!converted)
				{
					continue;
				}

				zonetool::h1::AnimOverrideEntry h1{};
				h1.attachment1 = pair->first;
				h1.attachment2 = pair->second;
				h1.animTreeType = static_cast<unsigned char>(*index);
				h1.overrideAnim = converted;
				h1.altmodeAnim = converted;
				h1.animTime = entry.animTime;
				h1.altTime = entry.animTime;
				if (std::ranges::none_of(anims, [&](const auto& e) { return e.attachment1 == h1.attachment1 && e.attachment2 == h1.attachment2 && e.animTreeType == h1.animTreeType; }))
				{
					anims.emplace_back(h1);
				}
			}

			std::vector<zonetool::h1::SoundOverrideEntry> sounds;
			for (auto i = 0; source->soundOverrides && i < source->numSoundOverrides; i++)
			{
				const auto& entry = source->soundOverrides[i];
				const auto pair = remap(entry.attachment1, entry.attachment2);
				auto* sound = convert_sound(entry.overrideSound ? entry.overrideSound : entry.altmodeSound);
				if (!pair || !sound)
				{
					continue;
				}

				zonetool::h1::SoundOverrideEntry h1{};
				h1.attachment1 = pair->first;
				h1.attachment2 = pair->second;
				h1.soundType = entry.soundType;
				h1.overrideSound = sound;
				h1.altmodeSound = sound;
				sounds.emplace_back(h1);
			}

			std::vector<zonetool::h1::FXOverrideEntry> effects;
			for (auto i = 0; source->fxOverrides && i < source->numFXOverrides; i++)
			{
				const auto& entry = source->fxOverrides[i];
				const auto pair = remap(entry.attachment1, entry.attachment2);
				auto* fx = convert_effect(entry.overrideFX ? entry.overrideFX : entry.altmodeFX);
				if (!pair || !fx)
				{
					continue;
				}

				zonetool::h1::FXOverrideEntry h1{};
				h1.attachment1 = pair->first;
				h1.attachment2 = pair->second;
				h1.fxType = entry.fxType;
				h1.overrideFX = fx;
				h1.altmodeFX = fx;
				effects.emplace_back(h1);
			}

			const auto by_key = [](const auto& a, const auto& b) { return std::tie(a.attachment1, a.attachment2) < std::tie(b.attachment1, b.attachment2); };
			std::ranges::stable_sort(anims, by_key);
			std::ranges::stable_sort(sounds, by_key);
			std::ranges::stable_sort(effects, by_key);

			const auto store = [&](auto& list, auto*& target, unsigned char& count)
			{
				const auto n = std::min<std::size_t>(list.size(), 255);
				count = static_cast<unsigned char>(n);
				if (!n)
				{
					target = nullptr;
					return;
				}
				target = allocator.allocate_array<std::remove_reference_t<decltype(list[0])>>(n);
				std::copy_n(list.begin(), n, target);
			};
			store(anims, weapon->animOverrides, weapon->numAnimOverrides);
			store(sounds, weapon->soundOverrides, weapon->numSoundOverrides);
			store(effects, weapon->fxOverrides, weapon->numFXOverrides);
		}

		int anim_time_ms(const XAnimParts* parts)
		{
			if (!parts || parts->framerate <= 0.0f)
			{
				return 0;
			}

			return static_cast<int>(std::lround(1000.0f * static_cast<float>(parts->numframes) / parts->framerate));
		}

		void copy_state_timers(const StateTimers& s2, zonetool::h1::StateTimers& h1)
		{
			h1.fireDelay = s2.fireDelay;
			h1.meleeDelay = s2.meleeDelay;
			h1.meleeChargeDelay = s2.meleeChargeDelay;
			h1.detonateDelay = s2.detonateDelay;
			h1.fireTime = s2.fireTime;
			h1.rechamberTime = s2.rechamberTime;
			h1.rechamberTimeOneHanded = s2.rechamberTimeOneHanded;
			h1.rechamberBoltTime = s2.rechamberBoltTime;
			h1.holdFireTime = s2.holdFireTime;
			h1.grenadePrimeReadyToThrowTime = s2.grenadePrimeReadyToThrowTime;
			h1.detonateTime = s2.detonateTime;
			h1.meleeTime = s2.meleeTime;
			h1.meleeChargeTime = s2.meleeChargeTime;
			h1.reloadTime = s2.reloadTime;
			h1.reloadShowRocketTime = s2.reloadShowRocketTime;
			h1.reloadEmptyTime = s2.reloadEmptyTime;
			h1.reloadAddTime = s2.reloadAddTime;
			h1.reloadEmptyAddTime = s2.reloadEmptyAddTime;
			h1.reloadStartTime = s2.reloadStartTime;
			h1.reloadStartAddTime = s2.reloadStartAddTime;
			h1.reloadEndTime = s2.reloadEndTime;
			h1.reloadTimeDualWield = s2.reloadTimeDualWield;
			h1.reloadAddTimeDualWield = s2.reloadAddTimeDualWield;
			h1.reloadEmptyDualMag = s2.reloadEmptyDualMag;
			h1.reloadEmptyAddTimeDualMag = s2.reloadEmptyAddTimeDualMag;
			h1.speedReloadTime = s2.speedReloadTime;
			h1.speedReloadAddTime = s2.speedReloadAddTime;
			h1.dropTime = s2.dropTime;
			h1.raiseTime = s2.raiseTime;
			h1.altDropTime = s2.altDropTime;
			h1.altRaiseTime = s2.altRaiseTime;
			h1.quickDropTime = s2.quickDropTime;
			h1.quickRaiseTime = s2.quickRaiseTime;
			h1.firstRaiseTime = s2.firstRaiseTime;
			h1.breachRaiseTime = s2.breachRaiseTime;
			h1.emptyRaiseTime = s2.emptyRaiseTime;
			h1.emptyDropTime = s2.emptyDropTime;
			h1.sprintInTime = s2.sprintInTime;
			h1.sprintLoopTime = s2.sprintLoopTime;
			h1.sprintOutTime = s2.sprintOutTime;
			h1.stunnedTimeBegin = s2.stunnedTimeBegin;
			h1.stunnedTimeLoop = s2.stunnedTimeLoop;
			h1.stunnedTimeEnd = s2.stunnedTimeEnd;
			h1.nightVisionWearTime = s2.nightVisionWearTime;
			h1.nightVisionWearTimeFadeOutEnd = s2.nightVisionWearTimeFadeOutEnd;
			h1.nightVisionWearTimePowerUp = s2.nightVisionWearTimePowerUp;
			h1.nightVisionRemoveTime = s2.nightVisionRemoveTime;
			h1.nightVisionRemoveTimePowerDown = s2.nightVisionRemoveTimePowerDown;
			h1.nightVisionRemoveTimeFadeInStart = s2.nightVisionRemoveTimeFadeInStart;
			h1.fuseTime = s2.fuseTime;
			h1.aiFuseTime = s2.aiFuseTime;
			h1.missileTime = s2.missileTime;
			h1.primeTime = s2.primeTime;
			h1.bHoldFullPrime = s2.bHoldFullPrime;
			h1.blastFrontTime = s2.blastFrontTime;
			h1.blastRightTime = s2.blastRightTime;
			h1.blastBackTime = s2.blastBackTime;
			h1.blastLeftTime = s2.blastLeftTime;
			h1.slideInTime = s2.slideInTime;
			h1.slideLoopTime = s2.slideLoopTime;
			h1.slideOutTime = s2.slideOutTime;
			h1.offhandSwitchTime = s2.offhandSwitchTime;
		}

		float* convert_bounce(const float* s2_values, utils::memory::allocator& allocator)
		{
			if (!s2_values)
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<float>(53);
			for (auto i = 1u; i < 62u; i++)
			{
				const auto h1_type = convert_surface_type(i);
				if (h1_type && h1_type <= 53 && result[h1_type - 1] == 0.0f)
				{
					result[h1_type - 1] = s2_values[i - 1];
				}
			}

			return result;
		}

		void copy_notetracks(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			weapon->hideTags = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->hideTags);
			hide_extended_magazine(weapon, allocator);
			weapon->notetrackSoundMapKeys = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackSoundMapKeys);
			weapon->notetrackSoundMapValues = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackSoundMapValues);
			weapon->notetrackRumbleMapKeys = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackRumbleMapKeys);
			weapon->notetrackRumbleMapValues = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackRumbleMapValues);
			weapon->notetrackFXMapKeys = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackFXMapKeys);
			weapon->notetrackFXMapTagValues = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->notetrackFXMapTagValues);

			if (asset->notetrackFXMapValues)
			{
				weapon->notetrackFXMapValues = allocator.allocate_array<zonetool::h1::FxEffectDef*>(16);
				for (auto i = 0; i < 16; i++)
				{
					weapon->notetrackFXMapValues[i] = convert_effect(asset->notetrackFXMapValues[i]);
				}
			}

			if (asset->notetrackSoundMapValues)
			{
				for (auto i = 0; i < 36; i++)
				{
					if (asset->notetrackSoundMapValues[i])
					{
						sound::dump_used(SL_ConvertToString(asset->notetrackSoundMapValues[i]));
					}
				}
			}
		}

		void copy_overlay(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->overlay.shader = convert_material(asset->overlay.shader);
			weapon->overlay.shaderLowRes = convert_material(asset->overlay.shaderLowRes);
			weapon->overlay.shaderEMP = convert_material(asset->overlay.shaderEMP);
			weapon->overlay.shaderEMPLowRes = convert_material(asset->overlay.shaderEMPLowRes);
			weapon->overlay.reticle = static_cast<zonetool::h1::weapOverlayReticle_t>(asset->overlay.reticle);
			weapon->overlay.width = asset->overlay.width;
			weapon->overlay.height = asset->overlay.height;
			weapon->overlay.widthSplitscreen = asset->overlay.widthSplitscreen;
			weapon->overlay.heightSplitscreen = asset->overlay.heightSplitscreen;
		}

		void copy_accuracy_graphs(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			for (auto i = 0; i < 2; i++)
			{
				weapon->accuracyGraphName[i] = asset->accuracyGraphName[i];
				weapon->accuracyGraphKnots[i] = reinterpret_cast<zonetool::h1::vec2_t*>(asset->accuracyGraphKnots[i]);
				weapon->originalAccuracyGraphKnots[i] = reinterpret_cast<zonetool::h1::vec2_t*>(asset->originalAccuracyGraphKnots[i]);
				weapon->accuracyGraphKnotCount[i] = static_cast<short>(asset->accuracyGraphKnotCount[i]);
				weapon->originalAccuracyGraphKnotCount[i] = static_cast<short>(asset->originalAccuracyGraphKnotCount[i]);
			}
		}

		const char* stock_tracer(const zonetool::h1::weapClass_t weap_class)
		{
			switch (weap_class)
			{
			case zonetool::h1::WEAPCLASS_RIFLE: return "assaultrifle";
			case zonetool::h1::WEAPCLASS_SMG: return "smg";
			case zonetool::h1::WEAPCLASS_SPREAD: return "shotgun";
			case zonetool::h1::WEAPCLASS_MG: return "lmg";
			case zonetool::h1::WEAPCLASS_PISTOL: return "pistol";
			default: return nullptr;
			}
		}

		void set_h1_only_values(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon)
		{
			weapon->midDamage = asset->mid1Damage;
			weapon->midPlayerDamage = asset->mid1PlayerDamage;
			weapon->signatureMidDamage = asset->signatureMid1Damage;
			weapon->adsSceneBlurStrength = asset->adsSceneBlur;
			weapon->adsSceneBlur = asset->adsSceneBlur > 0.0f;
			weapon->adsSceneBlurPhysicalScale = 1.0f;
			weapon->inspectAnimTime = asset->szXAnims ? anim_time_ms(asset->szXAnims[WEAP_ANIM_INSPECTION]) : 0;
			weapon->quickMelee = true;
			weapon->hasTransientModels = false;
			weapon->adsHideHands = asset->adsHideWeapon;
			weapon->dualMagReloadSupported = asset->useDualMagReloadAnims;
			weapon->hasDetonatorEmptyThrow = asset->detonatesOnEmptyThrow;
			weapon->hasDetonatorDoubleTap = asset->detonatesOnDoubleTap;
			weapon->knifeModel = nullptr;
			weapon->worldKnifeModel = nullptr;
		}

		void set_ammo(const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon, utils::memory::allocator& allocator)
		{
			weapon->maxAmmo = asset->maxAmmo ? asset->maxAmmo : asset->maxAmmoClips * asset->clipSize;
			weapon->startAmmo = asset->startAmmo ? asset->startAmmo : asset->startAmmoClips * asset->clipSize;

			std::string ammo_name = asset->szInternalName;
			if (ammo_name.ends_with("_mp"))
			{
				ammo_name.resize(ammo_name.size() - 3);
			}

			ammo_name = "s2_" + ammo_name;
			if (!asset->szAmmoName || !*asset->szAmmoName)
			{
				weapon->szAmmoName = allocator.duplicate_string(ammo_name);
			}

			if (!asset->szClipName || !*asset->szClipName)
			{
				weapon->szClipName = allocator.duplicate_string(ammo_name);
			}
		}
	}

	void dump(WeaponCompleteDef* source)
	{
		if (!source || !source->szInternalName || !dumped_weapons.insert(source->szInternalName).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		auto* asset = weapon_models::apply_default_attachments(source, allocator);

		auto* weapon = allocator.allocate<zonetool::h1::WeaponDef>();
		weapon->name = asset->szInternalName;
		weapon->szDisplayName = asset->szDisplayName;
		weapon->handModel = nullptr;

		copy_values(asset, weapon);
		copy_enums(asset, weapon);
		copy_sounds(asset, weapon, allocator);
		copy_effects(asset, weapon);
		copy_materials(asset, weapon);
		copy_strings(asset, weapon);
		copy_models(asset, weapon, allocator);
		copy_overlay(asset, weapon);
		copy_accuracy_graphs(asset, weapon);
		copy_notetracks(asset, weapon, allocator);
		set_h1_only_values(asset, weapon);
		set_ammo(asset, weapon, allocator);

		weapon->szXAnimsRightHanded = convert_anims(asset->szXAnimsRightHanded, allocator);
		weapon->szXAnimsLeftHanded = convert_anims(asset->szXAnimsLeftHanded, allocator);
		weapon->szXAnims = convert_anims(asset->szXAnims, allocator);

		copy_state_timers(asset->stateTimers, weapon->stateTimers);
		copy_state_timers(asset->akimboStateTimers, weapon->akimboStateTimers);

		weapon->iAmmoIndex.isAlternate = asset->iAmmoIndex.isAlternate;
		weapon->iClipIndex.isAlternate = asset->iClipIndex.isAlternate;
		weapon->locationDamageMultipliers = asset->locationDamageMultipliers;
		weapon->parallelBounce = convert_bounce(asset->parallelBounce, allocator);
		weapon->perpendicularBounce = convert_bounce(asset->perpendicularBounce, allocator);
		weapon->stowTag = static_cast<zonetool::h1::scr_string_t>(asset->stowTag);
		if (asset->tracerType)
		{
			weapon->tracerType = name_reference<zonetool::h1::TracerDef>(stock_tracer(weapon->weapClass), allocator);
		}

		weapon_models::finish_weapon(source, asset, weapon, allocator);
		convert_attachments(source, weapon, allocator);

		zonetool::h1::weapon_def::dump(weapon);
		add_csv_row("weapon", weapon->name);
	}
}
