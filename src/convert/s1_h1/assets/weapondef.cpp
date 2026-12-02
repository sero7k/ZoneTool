#include <std_include.hpp>
#include "../include.hpp"
#include "weapondef.hpp"
#include "weaponattachment.hpp"

#include <h1/assets/weapondef.hpp>

namespace zonetool::s1
{
	namespace converter::h1
	{
		namespace weapondef
		{
			namespace
			{
#define COPY_FIELD_1(_field) \
	h1_asset->_field = asset->_field;

#define COPY_FIELD_2(_field, _field2) \
	h1_asset->_field = asset->_field2;

#define _COPY_FIELD_GET_MACRO(_1, _2, NAME, ...) NAME
#define _EXPAND(x) x
#define COPY_FIELD(...) \
	_EXPAND(_COPY_FIELD_GET_MACRO(__VA_ARGS__, COPY_FIELD_2, COPY_FIELD_1)(__VA_ARGS__))

#define _FIELD_TYPE(_field) std::remove_cv_t<std::remove_reference_t<decltype(h1_asset->_field)>>

#define COPY_FIELD_CAST_1(_field) \
	(h1_asset->_field) = static_cast<_FIELD_TYPE(_field)>((asset->_field))

#define COPY_FIELD_CAST_2(_field, _field2) \
	(h1_asset->_field) = static_cast<_FIELD_TYPE(_field)>((asset->_field2))

#define _COPY_FIELD_CAST_GET_MACRO(_1, _2, NAME, ...) NAME
#define COPY_FIELD_CAST(...) \
	_EXPAND(_COPY_FIELD_CAST_GET_MACRO(__VA_ARGS__, COPY_FIELD_CAST_2, COPY_FIELD_CAST_1)(__VA_ARGS__))

#define REINTERPRET_CAST_1(_field) \
	h1_asset->_field = reinterpret_cast<decltype(h1_asset->_field)>(asset->_field);

#define REINTERPRET_CAST_2(_field, _field2) \
	h1_asset->_field = reinterpret_cast<decltype(h1_asset->_field)>(asset->_field2);

#define _REINTERPRET_CAST_GET_MACRO(_1, _2, NAME, ...) NAME
#define REINTERPRET_CAST(...) \
	_EXPAND(_REINTERPRET_CAST_GET_MACRO(__VA_ARGS__, REINTERPRET_CAST_2, REINTERPRET_CAST_1)(__VA_ARGS__))

#define COPY_ARR_(_field, _field2) \
	static_assert(sizeof(h1_asset->_field) == sizeof(asset->_field2)); \
	std::memcpy(&h1_asset->_field, &asset->_field2, sizeof(h1_asset->_field));

				constexpr std::pair<weapAnimFiles_t, zonetool::h1::weapAnimFiles_t> anim_map[] =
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
					{WEAP_ANIM_MELEE_HIT, zonetool::h1::WEAP_ANIM_MELEE_HIT},
					{WEAP_ANIM_MELEE_FATAL, zonetool::h1::WEAP_ANIM_MELEE_FATAL},
					{WEAP_ANIM_MELEE_MISS, zonetool::h1::WEAP_ANIM_MELEE_MISS},
					{WEAP_ANIM_MELEE_VICTIM_CROUCHING_HIT, zonetool::h1::WEAP_ANIM_MELEE_VICTIM_CROUCHING_HIT},
					{WEAP_ANIM_MELEE_VICTIM_CROUCHING_FATAL, zonetool::h1::WEAP_ANIM_MELEE_VICTIM_CROUCHING_FATAL},
					{WEAP_ANIM_MELEE_VICTIM_CROUCHING_MISS, zonetool::h1::WEAP_ANIM_MELEE_VICTIM_CROUCHING_MISS},
					{WEAP_ANIM_MELEE_ALT_STANDING, zonetool::h1::WEAP_ANIM_MELEE_ALT_STANDING},
					{WEAP_ANIM_MELEE_ALT_CROUCHING, zonetool::h1::WEAP_ANIM_MELEE_ALT_CROUCHING},
					{WEAP_ANIM_MELEE_ALT_PRONE, zonetool::h1::WEAP_ANIM_MELEE_ALT_PRONE},
					{WEAP_ANIM_MELEE_ALT_JUMPING, zonetool::h1::WEAP_ANIM_MELEE_ALT_JUMPING},
					{WEAP_ANIM_MELEE_ALT_STANDING_VICTIM_CROUCHING, zonetool::h1::WEAP_ANIM_MELEE_ALT_STANDING_VICTIM_CROUCHING},
					{WEAP_ANIM_MELEE_ALT_CROUCHING_VICTIM_CROUCHING, zonetool::h1::WEAP_ANIM_MELEE_ALT_CROUCHING_VICTIM_CROUCHING},
					{WEAP_ANIM_MELEE_ALT_PRONE_VICTIM_CROUCHING, zonetool::h1::WEAP_ANIM_MELEE_ALT_PRONE_VICTIM_CROUCHING},
					{WEAP_ANIM_MELEE_ALT_JUMPING_VICTIM_CROUCHING, zonetool::h1::WEAP_ANIM_MELEE_ALT_JUMPING_VICTIM_CROUCHING},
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
					{WEAP_ANIM_SPRINT_IN_FROM_SLIDE, zonetool::h1::WEAP_ANIM_SPRINT_IN_FROM_SLIDE},
					{WEAP_ANIM_SPRINT_IN_CANCEL, zonetool::h1::WEAP_ANIM_SPRINT_IN_CANCEL},
					{WEAP_ANIM_SPRINT_LOOP, zonetool::h1::WEAP_ANIM_SPRINT_LOOP},
					{WEAP_ANIM_SPRINT_OUT, zonetool::h1::WEAP_ANIM_SPRINT_OUT},
					{WEAP_ANIM_SPRINTANDFIRE_IN, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_IN},
					{WEAP_ANIM_SPRINTANDFIRE_LOOP, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_LOOP},
					{WEAP_ANIM_SPRINTANDFIRE_OUT, zonetool::h1::WEAP_ANIM_SPRINTANDFIRE_OUT},
					{WEAP_ANIM_STUNNED_START, zonetool::h1::WEAP_ANIM_STUNNED_START},
					{WEAP_ANIM_STUNNED_LOOP, zonetool::h1::WEAP_ANIM_STUNNED_LOOP},
					{WEAP_ANIM_STUNNED_END, zonetool::h1::WEAP_ANIM_STUNNED_END},
					{WEAP_ANIM_THROWBACK, zonetool::h1::WEAP_ANIM_THROWBACK},
					{WEAP_ANIM_DETONATE, zonetool::h1::WEAP_ANIM_DETONATE},
					{WEAP_ANIM_NIGHTVISION_WEAR, zonetool::h1::WEAP_ANIM_NIGHTVISION_WEAR},
					{WEAP_ANIM_NIGHTVISION_REMOVE, zonetool::h1::WEAP_ANIM_NIGHTVISION_REMOVE},
					{WEAP_ANIM_ADS_FIRE, zonetool::h1::WEAP_ANIM_ADS_FIRE},
					{WEAP_ANIM_ADS_LASTSHOT, zonetool::h1::WEAP_ANIM_ADS_LASTSHOT},
					{WEAP_ANIM_ADS_RECHAMBER, zonetool::h1::WEAP_ANIM_ADS_RECHAMBER},
					{WEAP_ANIM_BLAST_FRONT, zonetool::h1::WEAP_ANIM_BLAST_FRONT},
					{WEAP_ANIM_BLAST_RIGHT, zonetool::h1::WEAP_ANIM_BLAST_RIGHT},
					{WEAP_ANIM_BLAST_BACK, zonetool::h1::WEAP_ANIM_BLAST_BACK},
					{WEAP_ANIM_BLAST_LEFT, zonetool::h1::WEAP_ANIM_BLAST_LEFT},
					{WEAP_ANIM_SLIDE_IN, zonetool::h1::WEAP_ANIM_SLIDE_IN},
					{WEAP_ANIM_SLIDE_LOOP, zonetool::h1::WEAP_ANIM_SLIDE_LOOP},
					{WEAP_ANIM_SLIDE_OUT_TO_SPRINT, zonetool::h1::WEAP_ANIM_SLIDE_OUT_TO_SPRINT},
					{WEAP_ANIM_SLIDE_OUT, zonetool::h1::WEAP_ANIM_SLIDE_OUT},
					{WEAP_ANIM_SLIDE_AND_FIRE_IN, zonetool::h1::WEAP_ANIM_SLIDE_AND_FIRE_IN},
					{WEAP_ANIM_SLIDE_AND_FIRE_LOOP, zonetool::h1::WEAP_ANIM_SLIDE_AND_FIRE_LOOP},
					{WEAP_ANIM_SLIDE_AND_FIRE_OUT, zonetool::h1::WEAP_ANIM_SLIDE_AND_FIRE_OUT},
					{WEAP_ANIM_HIGH_JUMP_IN, zonetool::h1::WEAP_ANIM_HIGH_JUMP_IN},
					{WEAP_ANIM_HIGH_JUMP_DROP_IN, zonetool::h1::WEAP_ANIM_HIGH_JUMP_DROP_IN},
					{WEAP_ANIM_HIGH_JUMP_DROP_LOOP, zonetool::h1::WEAP_ANIM_HIGH_JUMP_DROP_LOOP},
					{WEAP_ANIM_HIGH_JUMP_DROP_LAND, zonetool::h1::WEAP_ANIM_HIGH_JUMP_DROP_LAND},
					{WEAP_ANIM_DODGE_GROUND_BACK, zonetool::h1::WEAP_ANIM_DODGE_GROUND_BACK},
					{WEAP_ANIM_DODGE_GROUND_LEFT, zonetool::h1::WEAP_ANIM_DODGE_GROUND_LEFT},
					{WEAP_ANIM_DODGE_GROUND_RIGHT, zonetool::h1::WEAP_ANIM_DODGE_GROUND_RIGHT},
					{WEAP_ANIM_DODGE_AIR_FORWARD, zonetool::h1::WEAP_ANIM_DODGE_AIR_FORWARD},
					{WEAP_ANIM_DODGE_AIR_BACK, zonetool::h1::WEAP_ANIM_DODGE_AIR_BACK},
					{WEAP_ANIM_DODGE_AIR_LEFT, zonetool::h1::WEAP_ANIM_DODGE_AIR_LEFT},
					{WEAP_ANIM_DODGE_AIR_RIGHT, zonetool::h1::WEAP_ANIM_DODGE_AIR_RIGHT},
					{WEAP_ANIM_LAND_DIP, zonetool::h1::WEAP_ANIM_LAND_DIP},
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
					{WEAP_ALT_ANIM_ADJUST, zonetool::h1::WEAP_ALT_ANIM_ADJUST},
					{WEAP_ANIM_ADDITIVE_ADS_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_ADS_ROOT},
					{WEAP_ANIM_ADDITIVE_ADS_UP, zonetool::h1::WEAP_ANIM_ADDITIVE_ADS_UP},
					{WEAP_ANIM_ADDITIVE_HYBRID_SIGHT_UP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_HYBRID_SIGHT_UP_ROOT},
					{WEAP_ANIM_ADDITIVE_HYBRID_SIGHT_UP, zonetool::h1::WEAP_ANIM_ADDITIVE_HYBRID_SIGHT_UP},
					{WEAP_ANIM_ADDITIVE_DRAG_LEFT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_LEFT_ROOT},
					{WEAP_ANIM_ADDITIVE_DRAG_LEFT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_LEFT},
					{WEAP_ANIM_ADDITIVE_DRAG_RIGHT_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_RIGHT_ROOT},
					{WEAP_ANIM_ADDITIVE_DRAG_RIGHT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_RIGHT},
					{WEAP_ANIM_ADDITIVE_DRAG_UP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_UP_ROOT},
					{WEAP_ANIM_ADDITIVE_DRAG_UP, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_UP},
					{WEAP_ANIM_ADDITIVE_DRAG_DOWN_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_DOWN_ROOT},
					{WEAP_ANIM_ADDITIVE_DRAG_DOWN, zonetool::h1::WEAP_ANIM_ADDITIVE_DRAG_DOWN},
					{WEAP_ANIM_ADDITIVE_SWIM_FORWARD_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SWIM_FORWARD_ROOT},
					{WEAP_ANIM_ADDITIVE_SWIM_FORWARD, zonetool::h1::WEAP_ANIM_ADDITIVE_SWIM_FORWARD},
					{WEAP_ANIM_ADDITIVE_SWIM_BACKWARD_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SWIM_BACKWARD_ROOT},
					{WEAP_ANIM_ADDITIVE_SWIM_BACKWARD, zonetool::h1::WEAP_ANIM_ADDITIVE_SWIM_BACKWARD},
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
					{WEAP_ANIM_ADDITIVE_SHOT_CHARGE_IN_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SHOT_CHARGE_IN_ROOT},
					{WEAP_ANIM_ADDITIVE_SHOT_CHARGE_IN, zonetool::h1::WEAP_ANIM_ADDITIVE_SHOT_CHARGE_IN},
					{WEAP_ANIM_ADDITIVE_SHOT_CHARGE_LOOP_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SHOT_CHARGE_LOOP_ROOT},
					{WEAP_ANIM_ADDITIVE_SHOT_CHARGE_LOOP, zonetool::h1::WEAP_ANIM_ADDITIVE_SHOT_CHARGE_LOOP},
					{WEAP_ANIM_ADDITIVE_SCRIPTED_ROOT, zonetool::h1::WEAP_ANIM_ADDITIVE_SCRIPTED_ROOT},
					{WEAP_ANIM_ADDITIVE_SCRIPTED, zonetool::h1::WEAP_ANIM_ADDITIVE_SCRIPTED},
				};

				zonetool::h1::playerAnimType_t convert_player_anim_type(const playerAnimType_t value)
				{
					switch (value)
					{
					case PLAYERANIMTYPE_NONE:
						return zonetool::h1::PLAYERANIMTYPE_NONE;
					case PLAYERANIMTYPE_OTHER:
						return zonetool::h1::PLAYERANIMTYPE_OTHER;
					case PLAYERANIMTYPE_PISTOL:
						return zonetool::h1::PLAYERANIMTYPE_PISTOL;
					case PLAYERANIMTYPE_SMG:
						return zonetool::h1::PLAYERANIMTYPE_SMG;
					case PLAYERANIMTYPE_AUTORIFLE:
						return zonetool::h1::PLAYERANIMTYPE_AUTORIFLE;
					case PLAYERANIMTYPE_SNIPER:
						return zonetool::h1::PLAYERANIMTYPE_SNIPER;
					case PLAYERANIMTYPE_ROCKET_LAUNCHER:
						return zonetool::h1::PLAYERANIMTYPE_ROCKET_LAUNCHER;
					case PLAYERANIMTYPE_GRENADE:
						return zonetool::h1::PLAYERANIMTYPE_GRENADE;
					case PLAYERANIMTYPE_M203:
						return zonetool::h1::PLAYERANIMTYPE_M203;
					case PLAYERANIMTYPE_HOLD:
						return zonetool::h1::PLAYERANIMTYPE_HOLD;
					case PLAYERANIMTYPE_BRIEFCASE:
						return zonetool::h1::PLAYERANIMTYPE_BRIEFCASE;
					case PLAYERANIMTYPE_RIOTSHIELD:
						return zonetool::h1::PLAYERANIMTYPE_RIOTSHIELD;
					case PLAYERANIMTYPE_LAPTOP:
						return zonetool::h1::PLAYERANIMTYPE_LAPTOP;
					case PLAYERANIMTYPE_THROWINGKNIFE:
						return zonetool::h1::PLAYERANIMTYPE_THROWINGKNIFE;
					case PLAYERANIMTYPE_MINIGUN:
						return zonetool::h1::PLAYERANIMTYPE_MINIGUN;
					case PLAYERANIMTYPE_SMG_BULLPUP:
						return zonetool::h1::PLAYERANIMTYPE_SMG_BULLPUP;
					case PLAYERANIMTYPE_AUTOFILE_BULLPUP:
						return zonetool::h1::PLAYERANIMTYPE_AUTOFILE_BULLPUP;
					case PLAYERANIMTYPE_SNIPER_BULLPUP:
						return zonetool::h1::PLAYERANIMTYPE_SNIPER_BULLPUP;
					case PLAYERANIMTYPE_KILLSTREAKTRIGGER:
						return zonetool::h1::PLAYERANIMTYPE_KILLSTREAKTRIGGER;
					case PLAYERANIMTYPE_TROPHYSYSTEM:
						return zonetool::h1::PLAYERANIMTYPE_TROPHYSYSTEM;
					case PLAYERANIMTYPE_COMBATKNIFE:
						return zonetool::h1::PLAYERANIMTYPE_COMBATKNIFE;
					default:
						return zonetool::h1::PLAYERANIMTYPE_NONE;
					}
				}

				zonetool::h1::ImpactType convert_impact_type(const ImpactType value)
				{
					switch (value)
					{
					case IMPACT_TYPE_NONE:
						return zonetool::h1::IMPACT_TYPE_NONE;
					case IMPACT_TYPE_BULLET_SMALL:
						return zonetool::h1::IMPACT_TYPE_BULLET_SMALL;
					case IMPACT_TYPE_BULLET_LARGE:
						return zonetool::h1::IMPACT_TYPE_BULLET_LARGE;
					case IMPACT_TYPE_BULLET_AP:
						return zonetool::h1::IMPACT_TYPE_BULLET_AP;
					case IMPACT_TYPE_BULLET_EXPLODE:
						return zonetool::h1::IMPACT_TYPE_BULLET_EXPLODE;
					case IMPACT_TYPE_SHOTGUN:
						return zonetool::h1::IMPACT_TYPE_SHOTGUN;
					case IMPACT_TYPE_SHOTGUN_EXPLODE:
						return zonetool::h1::IMPACT_TYPE_SHOTGUN_EXPLODE;
					case IMPACT_TYPE_GRENADE_BOUNCE:
						return zonetool::h1::IMPACT_TYPE_GRENADE_BOUNCE;
					case IMPACT_TYPE_GRENADE_EXPLODE:
						return zonetool::h1::IMPACT_TYPE_GRENADE_EXPLODE;
					case IMPACT_TYPE_ROCKET_EXPLODE:
						return zonetool::h1::IMPACT_TYPE_ROCKET_EXPLODE;
					case IMPACT_TYPE_PROJECTILE_DUD:
						return zonetool::h1::IMPACT_TYPE_PROJECTILE_DUD;
					case IMPACT_TYPE_ENERGY_BEAM:
						return zonetool::h1::IMPACT_TYPE_ENERGY_BEAM;
					default:
						return zonetool::h1::IMPACT_TYPE_NONE;
					}
				}

				zonetool::h1::weapInventoryType_t convert_inventory_type(const weapInventoryType_t value)
				{
					switch (value)
					{
					case WEAPINVENTORY_PRIMARY:
						return zonetool::h1::WEAPINVENTORY_PRIMARY;
					case WEAPINVENTORY_OFFHAND:
						return zonetool::h1::WEAPINVENTORY_OFFHAND;
					case WEAPINVENTORY_ITEM:
						return zonetool::h1::WEAPINVENTORY_ITEM;
					case WEAPINVENTORY_ALTMODE:
						return zonetool::h1::WEAPINVENTORY_ALTMODE;
					case WEAPINVENTORY_EXCLUSIVE:
						return zonetool::h1::WEAPINVENTORY_EXCLUSIVE;
					case WEAPINVENTORY_SCAVENGER:
						return zonetool::h1::WEAPINVENTORY_SCAVENGER;
					default:
						return zonetool::h1::WEAPINVENTORY_PRIMARY;
					}
				}

				zonetool::h1::OffhandClass convert_offhand_class(const OffhandClass value)
				{
					switch (value)
					{
					case OFFHAND_CLASS_NONE:
						return zonetool::h1::OFFHAND_CLASS_NONE;
					case OFFHAND_CLASS_FRAG_GRENADE:
						return zonetool::h1::OFFHAND_CLASS_FRAG_GRENADE;
					case OFFHAND_CLASS_SMOKE_GRENADE:
						return zonetool::h1::OFFHAND_CLASS_SMOKE_GRENADE;
					case OFFHAND_CLASS_FLASH_GRENADE:
						return zonetool::h1::OFFHAND_CLASS_FLASH_GRENADE;
					case OFFHAND_CLASS_THROWINGKNIFE:
						return zonetool::h1::OFFHAND_CLASS_THROWINGKNIFE;
					case OFFHAND_CLASS_OTHER:
						return zonetool::h1::OFFHAND_CLASS_OTHER;
					default:
						return zonetool::h1::OFFHAND_CLASS_NONE;
					}
				}

				zonetool::h1::weapProjExposion_t convert_proj_explosion(const weapProjExposion_t value)
				{
					switch (value)
					{
					case WEAPPROJEXP_GRENADE:
						return zonetool::h1::WEAPPROJEXP_GRENADE;
					case WEAPPROJEXP_ROCKET:
						return zonetool::h1::WEAPPROJEXP_ROCKET;
					case WEAPPROJEXP_FLASHBANG:
						return zonetool::h1::WEAPPROJEXP_FLASHBANG;
					case WEAPPROJEXP_NONE:
						return zonetool::h1::WEAPPROJEXP_NONE;
					case WEAPPROJEXP_DUD:
						return zonetool::h1::WEAPPROJEXP_DUD;
					case WEAPPROJEXP_SMOKE:
						return zonetool::h1::WEAPPROJEXP_SMOKE;
					case WEAPPROJEXP_HEAVY:
						return zonetool::h1::WEAPPROJEXP_HEAVY;
					default:
						return zonetool::h1::WEAPPROJEXP_NONE;
					}
				}

				zonetool::h1::guidedMissileType_t convert_guided_missile_type(const guidedMissileType_t value)
				{
					switch (value)
					{
					case MISSILE_GUIDANCE_NONE:
						return zonetool::h1::MISSILE_GUIDANCE_NONE;
					case MISSILE_GUIDANCE_SIDEWINDER:
						return zonetool::h1::MISSILE_GUIDANCE_SIDEWINDER;
					case MISSILE_GUIDANCE_HELLFIRE:
						return zonetool::h1::MISSILE_GUIDANCE_HELLFIRE;
					case MISSILE_GUIDANCE_JAVELIN:
						return zonetool::h1::MISSILE_GUIDANCE_JAVELIN;
					default:
						return zonetool::h1::MISSILE_GUIDANCE_NONE;
					}
				}

				zonetool::h1::WeaponAttachment** convert_attachments(WeaponAttachment** attachments, const unsigned char count, utils::memory::allocator& allocator)
				{
					if (!attachments || !count)
					{
						return nullptr;
					}

					auto* h1_attachments = allocator.allocate_array<zonetool::h1::WeaponAttachment*>(count);
					for (auto i = 0; i < count; i++)
					{
						if (attachments[i])
						{
							h1_attachments[i] = allocator.manual_allocate<zonetool::h1::WeaponAttachment>(sizeof(const char*));
							h1_attachments[i]->name = weaponattachment::convert_name(attachments[i]->name, allocator);
						}
					}

					return h1_attachments;
				}

				zonetool::h1::XAnimParts** convert_anims(XAnimParts** anims, utils::memory::allocator& allocator)
				{
					if (!anims)
					{
						return nullptr;
					}

					auto* h1_anims = allocator.allocate_array<zonetool::h1::XAnimParts*>(zonetool::h1::NUM_WEAP_ANIMS);
					for (const auto& [s1_anim, h1_anim] : anim_map)
					{
						h1_anims[h1_anim] = reinterpret_cast<zonetool::h1::XAnimParts*>(anims[s1_anim]);
					}

					return h1_anims;
				}

				zonetool::h1::AnimOverrideEntry* convert_anim_overrides(AnimOverrideEntry* overrides, const unsigned int count, utils::memory::allocator& allocator)
				{
					if (!overrides || !count)
					{
						return nullptr;
					}

					auto* h1_overrides = allocator.allocate_array<zonetool::h1::AnimOverrideEntry>(count);
					for (auto i = 0u; i < count; i++)
					{
						h1_overrides[i].animHand = overrides[i].animHand;
						h1_overrides[i].attachment1 = overrides[i].attachment1;
						h1_overrides[i].attachment2 = overrides[i].attachment2;
						h1_overrides[i].animTreeType = static_cast<unsigned char>(convert_anim_index(static_cast<weapAnimFiles_t>(overrides[i].animTreeType)));
						h1_overrides[i].overrideAnim = reinterpret_cast<zonetool::h1::XAnimParts*>(overrides[i].overrideAnim);
						h1_overrides[i].altmodeAnim = reinterpret_cast<zonetool::h1::XAnimParts*>(overrides[i].altmodeAnim);
						h1_overrides[i].animTime = overrides[i].animTime;
						h1_overrides[i].altTime = overrides[i].altTime;
					}

					return h1_overrides;
				}

				zonetool::h1::TurretHydraulicSettings* convert_turret_hydraulic_settings(TurretHydraulicSettings* settings, utils::memory::allocator& allocator)
				{
					if (!settings)
					{
						return nullptr;
					}

					auto* h1_settings = allocator.allocate<zonetool::h1::TurretHydraulicSettings>();
					h1_settings->minVelocity = settings->minVelocity;
					h1_settings->maxVelocity = settings->minVelocity;
					h1_settings->verticalSound = reinterpret_cast<zonetool::h1::snd_alias_list_t*>(settings->verticalSound);
					h1_settings->verticalStopSound = reinterpret_cast<zonetool::h1::snd_alias_list_t*>(settings->verticalStopSound);
					h1_settings->horizontalSound = reinterpret_cast<zonetool::h1::snd_alias_list_t*>(settings->horizontalSound);
					h1_settings->horizontalStopSound = reinterpret_cast<zonetool::h1::snd_alias_list_t*>(settings->horizontalStopSound);
					return h1_settings;
				}
			}

			zonetool::h1::WeaponDef* convert(WeaponDef* asset, utils::memory::allocator& allocator)
			{
				auto* h1_asset = allocator.allocate<zonetool::h1::WeaponDef>();

				h1_asset->name = asset->name;
				REINTERPRET_CAST(gunModel);
				REINTERPRET_CAST(worldModel);
				h1_asset->szXAnimsRightHanded = convert_anims(asset->szXAnimsRightHanded, allocator);
				h1_asset->szXAnimsLeftHanded = convert_anims(asset->szXAnimsLeftHanded, allocator);
				h1_asset->szXAnims = convert_anims(asset->szXAnims, allocator);
				h1_asset->attachments = convert_attachments(asset->attachments, asset->numAttachments, allocator);
				COPY_FIELD(numAttachments);
				h1_asset->animOverrides = convert_anim_overrides(asset->animOverrides, asset->numAnimOverrides, allocator);
				h1_asset->turretHydraulicSettings = convert_turret_hydraulic_settings(asset->turretHydraulicSettings, allocator);

				COPY_FIELD(szDisplayName);
				COPY_FIELD(szAltWeaponName);
				REINTERPRET_CAST(handModel);
				REINTERPRET_CAST(persistentArmXModel);
				COPY_FIELD(lobWorldModelName);
				REINTERPRET_CAST(hideTags);
				REINTERPRET_CAST(soundOverrides);
				REINTERPRET_CAST(fxOverrides);
				REINTERPRET_CAST(reloadOverrides);
				REINTERPRET_CAST(notetrackOverrides);
				REINTERPRET_CAST(notetrackSoundMapKeys);
				REINTERPRET_CAST(notetrackSoundMapValues);
				REINTERPRET_CAST(notetrackRumbleMapKeys);
				REINTERPRET_CAST(notetrackRumbleMapValues);
				REINTERPRET_CAST(notetrackFXMapKeys);
				REINTERPRET_CAST(notetrackFXMapValues);
				REINTERPRET_CAST(notetrackFXMapTagValues);
				COPY_FIELD(szAdsrBaseSetting);
				REINTERPRET_CAST(viewFlashEffect);
				REINTERPRET_CAST(viewBodyFlashEffect);
				REINTERPRET_CAST(worldFlashEffect);
				REINTERPRET_CAST(viewFlashADSEffect);
				REINTERPRET_CAST(viewBodyFlashADSEffect);
				REINTERPRET_CAST(signatureViewFlashEffect);
				REINTERPRET_CAST(signatureViewBodyFlashEffect);
				REINTERPRET_CAST(signatureWorldFlashEffect);
				REINTERPRET_CAST(signatureViewFlashADSEffect);
				REINTERPRET_CAST(signatureViewBodyFlashADSEffect);
				REINTERPRET_CAST(meleeHitEffect);
				REINTERPRET_CAST(meleeMissEffect);
				REINTERPRET_CAST(pickupSound);
				REINTERPRET_CAST(pickupSoundPlayer);
				REINTERPRET_CAST(ammoPickupSound);
				REINTERPRET_CAST(ammoPickupSoundPlayer);
				REINTERPRET_CAST(projectileSound);
				REINTERPRET_CAST(pullbackSound);
				REINTERPRET_CAST(pullbackSoundPlayer);
				REINTERPRET_CAST(fireSound);
				REINTERPRET_CAST(fireSoundPlayer);
				REINTERPRET_CAST(fireSoundPlayerAkimbo);
				REINTERPRET_CAST(fireMedSound);
				REINTERPRET_CAST(fireMedSoundPlayer);
				REINTERPRET_CAST(fireHighSound);
				REINTERPRET_CAST(fireHighSoundPlayer);
				REINTERPRET_CAST(fireLoopSound);
				REINTERPRET_CAST(fireLoopSoundPlayer);
				REINTERPRET_CAST(fireMedLoopSound);
				REINTERPRET_CAST(fireMedLoopSoundPlayer);
				REINTERPRET_CAST(fireHighLoopSound);
				REINTERPRET_CAST(fireHighLoopSoundPlayer);
				REINTERPRET_CAST(fireLoopEndPointSound);
				REINTERPRET_CAST(fireLoopEndPointSoundPlayer);
				REINTERPRET_CAST(fireStopSound);
				REINTERPRET_CAST(fireStopSoundPlayer);
				REINTERPRET_CAST(fireMedStopSound);
				REINTERPRET_CAST(fireMedStopSoundPlayer);
				REINTERPRET_CAST(fireHighStopSound);
				REINTERPRET_CAST(fireHighStopSoundPlayer);
				REINTERPRET_CAST(fireLastSound);
				REINTERPRET_CAST(fireLastSoundPlayer);
				REINTERPRET_CAST(fireFirstSound);
				REINTERPRET_CAST(fireFirstSoundPlayer);
				REINTERPRET_CAST(fireCustomSound);
				REINTERPRET_CAST(fireCustomSoundPlayer);
				REINTERPRET_CAST(emptyFireSound);
				REINTERPRET_CAST(emptyFireSoundPlayer);
				REINTERPRET_CAST(adsRequiredFireSoundPlayer);
				REINTERPRET_CAST(meleeSwipeSound);
				REINTERPRET_CAST(meleeSwipeSoundPlayer);
				REINTERPRET_CAST(meleeHitSound);
				REINTERPRET_CAST(meleeHitSoundPlayer);
				REINTERPRET_CAST(meleeMissSound);
				REINTERPRET_CAST(meleeMissSoundPlayer);
				REINTERPRET_CAST(rechamberSound);
				REINTERPRET_CAST(rechamberSoundPlayer);
				REINTERPRET_CAST(reloadSound);
				REINTERPRET_CAST(reloadSoundPlayer);
				REINTERPRET_CAST(reloadEmptySound);
				REINTERPRET_CAST(reloadEmptySoundPlayer);
				REINTERPRET_CAST(reloadStartSound);
				REINTERPRET_CAST(reloadStartSoundPlayer);
				REINTERPRET_CAST(reloadEndSound);
				REINTERPRET_CAST(reloadEndSoundPlayer);
				REINTERPRET_CAST(detonateSound);
				REINTERPRET_CAST(detonateSoundPlayer);
				REINTERPRET_CAST(nightVisionWearSound);
				REINTERPRET_CAST(nightVisionWearSoundPlayer);
				REINTERPRET_CAST(nightVisionRemoveSound);
				REINTERPRET_CAST(nightVisionRemoveSoundPlayer);
				REINTERPRET_CAST(raiseSound);
				REINTERPRET_CAST(raiseSoundPlayer);
				REINTERPRET_CAST(firstRaiseSound);
				REINTERPRET_CAST(firstRaiseSoundPlayer);
				REINTERPRET_CAST(altSwitchSound);
				REINTERPRET_CAST(altSwitchSoundPlayer);
				REINTERPRET_CAST(putawaySound);
				REINTERPRET_CAST(putawaySoundPlayer);
				REINTERPRET_CAST(scanSound);
				REINTERPRET_CAST(changeVariableZoomSound);
				REINTERPRET_CAST(adsUpSound);
				REINTERPRET_CAST(adsDownSound);
				REINTERPRET_CAST(adsCrosshairEnemySound);
				REINTERPRET_CAST(bounceSound);
				REINTERPRET_CAST(rollingSound);
				REINTERPRET_CAST(viewShellEjectEffect);
				REINTERPRET_CAST(worldShellEjectEffect);
				REINTERPRET_CAST(viewLastShotEjectEffect);
				REINTERPRET_CAST(worldLastShotEjectEffect);
				REINTERPRET_CAST(viewMagEjectEffect);
				REINTERPRET_CAST(reticleCenter);
				REINTERPRET_CAST(reticleSide);
				REINTERPRET_CAST(worldClipModel);
				REINTERPRET_CAST(rocketModel);
				REINTERPRET_CAST(knifeModel);
				REINTERPRET_CAST(worldKnifeModel);
				REINTERPRET_CAST(hudIcon);
				REINTERPRET_CAST(pickupIcon);
				REINTERPRET_CAST(minimapIconFriendly);
				REINTERPRET_CAST(minimapIconEnemy);
				REINTERPRET_CAST(minimapIconNeutral);
				REINTERPRET_CAST(ammoCounterIcon);
				COPY_FIELD(szAmmoName);
				COPY_FIELD(szClipName);
				COPY_FIELD(szSharedAmmoCapName);
				REINTERPRET_CAST(physCollmap);
				REINTERPRET_CAST(physPreset);
				COPY_FIELD(szUseHintString);
				COPY_FIELD(dropHintString);
				REINTERPRET_CAST(locationDamageMultipliers);
				COPY_FIELD(fireRumble);
				COPY_FIELD(fireMedRumble);
				COPY_FIELD(fireHighRumble);
				COPY_FIELD(meleeImpactRumble);
				REINTERPRET_CAST(tracerType);
				REINTERPRET_CAST(signatureTracerType);
				REINTERPRET_CAST(laserType);
				REINTERPRET_CAST(turretOverheatSound);
				h1_asset->turretOverheatEffect = reinterpret_cast<zonetool::h1::FxEffectDef*>(const_cast<FxEffectDef*>(asset->turretOverheatEffect));
				COPY_FIELD(turretBarrelSpinRumble);
				REINTERPRET_CAST(turretBarrelSpinMaxSnd);
				COPY_ARR_(turretBarrelSpinUpSnd, turretBarrelSpinUpSnd);
				COPY_ARR_(turretBarrelSpinDownSnd, turretBarrelSpinDownSnd);
				REINTERPRET_CAST(missileConeSoundAlias);
				REINTERPRET_CAST(missileConeSoundAliasAtBase);
				REINTERPRET_CAST(stowOffsetModel);
				COPY_FIELD(altWeapon);
				COPY_FIELD(numAnimOverrides);
				COPY_FIELD(numSoundOverrides);
				COPY_FIELD(numFXOverrides);
				COPY_FIELD(numReloadStateTimerOverrides);
				COPY_FIELD(numNotetrackOverrides);
				COPY_ARR_(__pad000, __pad000);
				COPY_FIELD_CAST(weapType);
				COPY_FIELD_CAST(weapClass);
				COPY_FIELD_CAST(penetrateType);
				COPY_FIELD(penetrateDepth);
				COPY_FIELD_CAST(fireType);
				COPY_FIELD_CAST(fireBarrels);
				COPY_FIELD_CAST(adsFireMode);
				COPY_FIELD(burstFireCooldown);
				COPY_FIELD_CAST(greebleType);
				COPY_FIELD_CAST(autoReloadType);
				COPY_FIELD_CAST(autoHolsterType);
				COPY_FIELD_CAST(stance);
				COPY_FIELD(reticleCenterSize);
				COPY_FIELD(reticleSideSize);
				COPY_FIELD(reticleMinOfs);
				COPY_FIELD_CAST(activeReticleType);
				COPY_ARR_(standMove, standMove);
				COPY_ARR_(standRot, standRot);
				COPY_ARR_(strafeMove, strafeMove);
				COPY_ARR_(strafeRot, strafeRot);
				COPY_ARR_(duckedOfs, duckedOfs);
				COPY_ARR_(duckedMove, duckedMove);
				COPY_ARR_(duckedRot, duckedRot);
				COPY_ARR_(proneOfs, proneOfs);
				COPY_ARR_(proneMove, proneMove);
				COPY_ARR_(proneRot, proneRot);
				COPY_FIELD(posMoveRate);
				COPY_FIELD(posProneMoveRate);
				COPY_FIELD(standMoveMinSpeed);
				COPY_FIELD(duckedMoveMinSpeed);
				COPY_FIELD(proneMoveMinSpeed);
				COPY_FIELD(posRotRate);
				COPY_FIELD(posProneRotRate);
				COPY_FIELD_CAST(hudIconRatio);
				COPY_FIELD_CAST(pickupIconRatio);
				COPY_FIELD_CAST(ammoCounterIconRatio);
				COPY_FIELD_CAST(ammoCounterClip);
				COPY_FIELD(startAmmo);
				COPY_ARR_(iAmmoIndex, iAmmoIndex);
				COPY_ARR_(iClipIndex, iClipIndex);
				COPY_FIELD(maxAmmo);
				COPY_FIELD(minAmmoReq);
				COPY_FIELD(clipSize);
				COPY_FIELD(shotCount);
				COPY_FIELD(sharedAmmoCapIndex);
				COPY_FIELD(sharedAmmoCap);
				COPY_FIELD(damage);
				COPY_FIELD(playerDamage);
				COPY_FIELD(meleeDamage);
				COPY_FIELD(damageType);
				COPY_ARR_(stateTimers, stateTimers);
				COPY_ARR_(akimboStateTimers, akimboStateTimers);
				COPY_FIELD(autoAimRange);
				COPY_FIELD(aimAssistRange);
				COPY_FIELD(aimAssistRangeAds);
				COPY_FIELD(aimPadding);
				COPY_FIELD(enemyCrosshairRange);
				COPY_FIELD(moveSpeedScale);
				COPY_FIELD(adsMoveSpeedScale);
				COPY_FIELD(sprintDurationScale);
				COPY_FIELD(adsZoomFov);
				COPY_FIELD(adsZoomInFrac);
				COPY_FIELD(adsZoomOutFrac);
				COPY_ARR_(overlay, overlay);
				COPY_FIELD_CAST(overlayInterface);
				COPY_FIELD(adsBobFactor);
				COPY_FIELD(adsViewBobMult);
				COPY_FIELD(hipSpreadStandMin);
				COPY_FIELD(hipSpreadDuckedMin);
				COPY_FIELD(hipSpreadProneMin);
				COPY_FIELD(hipSpreadStandMax);
				COPY_FIELD(hipSpreadSprintMax);
				COPY_FIELD(hipSpreadSlideMax);
				COPY_FIELD(hipSpreadDuckedMax);
				COPY_FIELD(hipSpreadProneMax);
				COPY_FIELD(hipSpreadDecayRate);
				COPY_FIELD(hipSpreadFireAdd);
				COPY_FIELD(hipSpreadTurnAdd);
				COPY_FIELD(hipSpreadMoveAdd);
				COPY_FIELD(hipSpreadDuckedDecay);
				COPY_FIELD(hipSpreadProneDecay);
				COPY_FIELD(hipReticleSidePos);
				COPY_FIELD(adsIdleAmount);
				COPY_FIELD(hipIdleAmount);
				COPY_FIELD(adsIdleSpeed);
				COPY_FIELD(hipIdleSpeed);
				COPY_FIELD(idleCrouchFactor);
				COPY_FIELD(idleProneFactor);
				COPY_FIELD(gunMaxPitch);
				COPY_FIELD(gunMaxYaw);
				COPY_FIELD(adsIdleLerpStartTime);
				COPY_FIELD(adsIdleLerpTime);
				COPY_FIELD(adsTransInTime);
				COPY_FIELD(adsTransInFromSprintTime);
				COPY_FIELD(adsTransOutTime);
				COPY_FIELD(swayMaxAngleSteadyAim);
				COPY_FIELD(swayMaxAngle);
				COPY_FIELD(swayLerpSpeed);
				COPY_FIELD(swayPitchScale);
				COPY_FIELD(swayYawScale);
				COPY_FIELD(swayHorizScale);
				COPY_FIELD(swayVertScale);
				COPY_FIELD(swayShellShockScale);
				COPY_FIELD(adsSwayMaxAngle);
				COPY_FIELD(adsSwayLerpSpeed);
				COPY_FIELD(adsSwayPitchScale);
				COPY_FIELD(adsSwayYawScale);
				COPY_FIELD(adsSwayHorizScale);
				COPY_FIELD(adsSwayVertScale);
				COPY_FIELD(adsViewErrorMin);
				COPY_FIELD(adsViewErrorMax);
				COPY_FIELD(adsFireAnimFrac);
				COPY_FIELD(dualWieldViewModelOffset);
				COPY_FIELD(scopeDriftDelay);
				COPY_FIELD(scopeDriftLerpInTime);
				COPY_FIELD(scopeDriftSteadyTime);
				COPY_FIELD(scopeDriftLerpOutTime);
				COPY_FIELD(scopeDriftSteadyFactor);
				COPY_FIELD(scopeDriftUnsteadyFactor);
				COPY_FIELD(bobVerticalFactor, weaponBobVerticalFactor);
				COPY_FIELD(bobHorizontalFactor, weaponBobHorizontalFactor);
				COPY_FIELD(bobViewVerticalFactor, viewBobVerticalFactor);
				COPY_FIELD(bobViewHorizontalFactor, viewBobHorizontalFactor);
				COPY_FIELD(stationaryZoomFov);
				COPY_FIELD(stationaryZoomDelay, stationaryZoomDelayTime);
				COPY_FIELD(stationaryZoomLerpInTime);
				COPY_FIELD(stationaryZoomLerpOutTime);
				COPY_FIELD(adsDofStart);
				COPY_FIELD(adsDofEnd);
				REINTERPRET_CAST(killIcon);
				REINTERPRET_CAST(dpadIcon);
				REINTERPRET_CAST(hudProximityWarningIcon);
				COPY_FIELD_CAST(killIconRatio);
				COPY_FIELD_CAST(dpadIconRatio);
				COPY_FIELD(fireAnimLength);
				COPY_FIELD(fireAnimLengthAkimbo);
				COPY_FIELD(reloadAmmoAdd);
				COPY_FIELD(reloadStartAdd);
				COPY_FIELD(ammoDropStockMin);
				COPY_FIELD(ammoDropStockMax);
				COPY_FIELD(ammoDropClipPercentMin);
				COPY_FIELD(ammoDropClipPercentMax);
				COPY_FIELD(explosionRadius);
				COPY_FIELD(explosionRadiusMin);
				COPY_FIELD(explosionInnerDamage);
				COPY_FIELD(explosionOuterDamage);
				COPY_FIELD(damageConeAngle);
				COPY_FIELD(bulletExplDmgMult);
				COPY_FIELD(bulletExplRadiusMult);
				COPY_FIELD(projectileSpeed);
				COPY_FIELD(projectileSpeedUp);
				COPY_FIELD(projectileSpeedForward);
				COPY_FIELD(projectileActivateDist);
				COPY_FIELD(projLifetime);
				COPY_FIELD(timeToAccelerate);
				COPY_FIELD(projectileCurvature);
				COPY_FIELD(projectileName);
				REINTERPRET_CAST(projectileModel);
				REINTERPRET_CAST(projExplosionEffect);
				REINTERPRET_CAST(projDudEffect);
				REINTERPRET_CAST(projExplosionSound);
				REINTERPRET_CAST(projDudSound);
				COPY_FIELD_CAST(stickiness);
				COPY_FIELD(lowAmmoWarningThreshold);
				COPY_FIELD(ricochetChance);
				COPY_FIELD(riotShieldHealth);
				COPY_FIELD(riotShieldDamageMult);
				REINTERPRET_CAST(parallelBounce);
				REINTERPRET_CAST(perpendicularBounce);
				REINTERPRET_CAST(projTrailEffect);
				REINTERPRET_CAST(projBeaconEffect);
				COPY_ARR_(projectileColor, projectileColor);
				COPY_FIELD(maxSteeringAccel);
				COPY_FIELD(projIgnitionDelay);
				REINTERPRET_CAST(projIgnitionEffect);
				REINTERPRET_CAST(projIgnitionSound);
				COPY_FIELD(adsAimPitch);
				COPY_FIELD(adsCrosshairInFrac);
				COPY_FIELD(adsCrosshairOutFrac);
				COPY_FIELD(adsGunKickReducedKickBullets);
				COPY_FIELD(adsGunKickReducedKickPercent);
				COPY_FIELD(adsGunKickPitchMin);
				COPY_FIELD(adsGunKickPitchMax);
				COPY_FIELD(adsGunKickYawMin);
				COPY_FIELD(adsGunKickYawMax);
				COPY_FIELD(adsGunKickMagMin);
				COPY_FIELD(adsGunKickAccel);
				COPY_FIELD(adsGunKickSpeedMax);
				COPY_FIELD(adsGunKickSpeedDecay);
				COPY_FIELD(adsGunKickStaticDecay);
				COPY_FIELD(adsViewKickPitchMin);
				COPY_FIELD(adsViewKickPitchMax);
				COPY_FIELD(adsViewKickYawMin);
				COPY_FIELD(adsViewKickYawMax);
				COPY_FIELD(adsViewKickMagMin);
				COPY_FIELD(adsViewKickCenterSpeed);
				COPY_FIELD(adsViewScatterMin);
				COPY_FIELD(adsViewScatterMax);
				COPY_FIELD(adsSpread);
				COPY_FIELD(hipGunKickReducedKickBullets);
				COPY_FIELD(hipGunKickReducedKickPercent);
				COPY_FIELD(hipGunKickPitchMin);
				COPY_FIELD(hipGunKickPitchMax);
				COPY_FIELD(hipGunKickYawMin);
				COPY_FIELD(hipGunKickYawMax);
				COPY_FIELD(hipGunKickMagMin);
				COPY_FIELD(hipGunKickAccel);
				COPY_FIELD(hipGunKickSpeedMax);
				COPY_FIELD(hipGunKickSpeedDecay);
				COPY_FIELD(hipGunKickStaticDecay);
				COPY_FIELD(hipViewKickPitchMin);
				COPY_FIELD(hipViewKickPitchMax);
				COPY_FIELD(hipViewKickYawMin);
				COPY_FIELD(hipViewKickYawMax);
				COPY_FIELD(hipViewKickMagMin);
				COPY_FIELD(hipViewKickCenterSpeed);
				COPY_FIELD(hipViewScatterMin);
				COPY_FIELD(hipViewScatterMax);
				COPY_FIELD(viewKickScale);
				COPY_FIELD(positionReloadTransTime);
				COPY_FIELD(fightDist);
				COPY_FIELD(maxDist);
				COPY_ARR_(accuracyGraphName, accuracyGraphName);
				COPY_ARR_(accuracyGraphKnots, accuracyGraphKnots);
				COPY_ARR_(originalAccuracyGraphKnots, originalAccuracyGraphKnots);
				COPY_ARR_(accuracyGraphKnotCount, accuracyGraphKnotCount);
				COPY_FIELD(leftArc);
				COPY_FIELD(rightArc);
				COPY_FIELD(topArc);
				COPY_FIELD(bottomArc);
				COPY_FIELD(accuracy);
				COPY_FIELD(aiSpread);
				COPY_FIELD(playerSpread);
				COPY_ARR_(minTurnSpeed, minTurnSpeed);
				COPY_ARR_(maxTurnSpeed, maxTurnSpeed);
				COPY_FIELD(pitchConvergenceTime);
				COPY_FIELD(yawConvergenceTime);
				COPY_FIELD(suppressTime);
				COPY_FIELD(maxRange);
				COPY_FIELD(animHorRotateInc);
				COPY_FIELD(playerPositionDist);
				COPY_FIELD(useHintStringIndex);
				COPY_FIELD(dropHintStringIndex);
				COPY_FIELD(horizViewJitter);
				COPY_FIELD(vertViewJitter);
				COPY_FIELD(scanSpeed);
				COPY_FIELD(scanAccel);
				COPY_FIELD(scanPauseTime);
				COPY_FIELD(szScript);
				COPY_FIELD(minDamage);
				COPY_FIELD(midDamage);
				COPY_FIELD(minPlayerDamage);
				COPY_FIELD(midPlayerDamage);
				COPY_FIELD(maxDamageRange);
				COPY_FIELD(minDamageRange);
				COPY_FIELD(signatureAmmoInClip);
				COPY_FIELD(signatureDamage);
				COPY_FIELD(signatureMidDamage);
				COPY_FIELD(signatureMinDamage);
				COPY_FIELD(signatureMaxDamageRange);
				COPY_FIELD(signatureMinDamageRange);
				COPY_FIELD(destabilizationRateTime);
				COPY_FIELD(destabilizationCurvatureMax);
				COPY_FIELD(destabilizeDistance);
				COPY_FIELD(turretADSTime);
				COPY_FIELD(turretFov);
				COPY_FIELD(turretFovADS);
				COPY_FIELD(turretScopeZoomRate);
				COPY_FIELD(turretScopeZoomMin);
				COPY_FIELD(turretScopeZoomMax);
				COPY_FIELD(overheatUpRate);
				COPY_FIELD(overheatDownRate);
				COPY_FIELD(overheatCooldownRate);
				COPY_FIELD(overheatPenalty);
				COPY_FIELD(turretBarrelSpinSpeed);
				COPY_FIELD(turretBarrelSpinUpTime);
				COPY_FIELD(turretBarrelSpinDownTime);
				COPY_FIELD(missileConeSoundRadiusAtTop);
				COPY_FIELD(missileConeSoundRadiusAtBase);
				COPY_FIELD(missileConeSoundHeight);
				COPY_FIELD(missileConeSoundOriginOffset);
				COPY_FIELD(missileConeSoundVolumescaleAtCore);
				COPY_FIELD(missileConeSoundVolumescaleAtEdge);
				COPY_FIELD(missileConeSoundVolumescaleCoreSize);
				COPY_FIELD(missileConeSoundPitchAtTop);
				COPY_FIELD(missileConeSoundPitchAtBottom);
				COPY_FIELD(missileConeSoundPitchTopSize);
				COPY_FIELD(missileConeSoundPitchBottomSize);
				COPY_FIELD(missileConeSoundCrossfadeTopSize);
				COPY_FIELD(missileConeSoundCrossfadeBottomSize);
				COPY_FIELD(aim_automelee_lerp);
				COPY_FIELD(aim_automelee_range);
				COPY_FIELD(aim_automelee_region_height);
				COPY_FIELD(aim_automelee_region_width);
				COPY_FIELD(player_meleeHeight);
				COPY_FIELD(player_meleeRange);
				COPY_FIELD(player_meleeWidth);
				COPY_FIELD(changedFireTime);
				COPY_FIELD(changedFireTimeNumBullets);
				COPY_FIELD_CAST(fireTimeInterpolationType);
				COPY_FIELD(generateAmmo);
				COPY_FIELD(ammoPerShot);
				COPY_FIELD(explodeCount);
				COPY_FIELD(batteryDischargeRate);
				COPY_FIELD(extendedBattery);
				COPY_FIELD(stowTag);
				COPY_FIELD(rattleSoundType);
				COPY_FIELD(adsShouldShowCrosshair);
				COPY_FIELD(adsCrosshairShouldScale);
				COPY_FIELD(turretADSEnabled);
				COPY_FIELD(knifeAlwaysAttached);
				COPY_FIELD(meleeOverrideValues);
				COPY_FIELD(riotShieldEnableDamage);
				COPY_FIELD(allowPrimaryWeaponPickup);
				COPY_FIELD(sharedAmmo);
				COPY_FIELD(lockonSupported);
				COPY_FIELD(requireLockonToFire);
				COPY_FIELD(isAirburstWeapon);
				COPY_FIELD(bigExplosion);
				COPY_FIELD(noAdsWhenMagEmpty);
				COPY_FIELD(avoidDropCleanup);
				COPY_FIELD(inheritsPerks);
				COPY_FIELD(crosshairColorChange);
				COPY_FIELD(rifleBullet);
				COPY_FIELD(armorPiercing);
				COPY_FIELD(boltAction);
				COPY_FIELD(aimDownSight);
				COPY_FIELD(canHoldBreath);
				COPY_FIELD(meleeOnly);
				COPY_FIELD(quickMelee, altMelee);
				COPY_FIELD(canVariableZoom);
				COPY_FIELD(rechamberWhileAds);
				COPY_FIELD(bulletExplosiveDamage);
				COPY_FIELD(cookOffHold);
				COPY_FIELD(useBattery);
				COPY_FIELD(reticleSpin45);
				COPY_FIELD(clipOnly);
				COPY_FIELD(noAmmoPickup);
				COPY_FIELD(disableSwitchToWhenEmpty);
				COPY_FIELD(suppressAmmoReserveDisplay);
				COPY_FIELD(motionTracker);
				COPY_FIELD(markableViewmodel);
				COPY_FIELD(noDualWield);
				COPY_FIELD(flipKillIcon);
				COPY_FIELD(actionSlotShowAmmo, dpadIconShowsAmmo);
				COPY_FIELD(noPartialReload);
				COPY_FIELD(segmentedReload);
				COPY_FIELD(multipleReload);
				COPY_FIELD(blocksProne);
				COPY_FIELD(silenced);
				COPY_FIELD(isRollingGrenade);
				COPY_FIELD(projExplosionEffectForceNormalUp);
				COPY_FIELD(projExplosionEffectInheritParentDirection);
				COPY_FIELD(projImpactExplode);
				COPY_FIELD(projTrajectoryEvents);
				COPY_FIELD(projWhizByEnabled);
				COPY_FIELD(stickToPlayers);
				COPY_FIELD(stickToVehicles);
				COPY_FIELD(stickToTurrets);
				COPY_FIELD(thrownSideways);
				COPY_FIELD(hasDetonatorEmptyThrow, detonatesOnEmptyThrow);
				COPY_FIELD(hasDetonatorDoubleTap, detonatesOnDoubleTap);
				COPY_FIELD(disableFiring);
				COPY_FIELD(timedDetonation);
				COPY_FIELD(noCrumpleMissile);
				COPY_FIELD(fuseLitAfterImpact);
				COPY_FIELD(rotate);
				COPY_FIELD(holdButtonToThrow);
				COPY_FIELD(freezeMovementWhenFiring);
				COPY_FIELD(thermalScope);
				COPY_FIELD(thermalToggle);
				COPY_FIELD(outlineEnemies);
				COPY_FIELD(altModeSameWeapon);
				COPY_FIELD(turretBarrelSpinEnabled);
				COPY_FIELD(missileConeSoundEnabled);
				COPY_FIELD(missileConeSoundPitchshiftEnabled);
				COPY_FIELD(missileConeSoundCrossfadeEnabled);
				COPY_FIELD(offhandHoldIsCancelable);
				COPY_FIELD(doNotAllowAttachmentsToOverrideSpread);
				COPY_FIELD(useFastReloadAnims);
				COPY_FIELD(dualMagReloadSupported, useDualMagReloadAnims);
				COPY_FIELD(reloadStopsAlt);
				COPY_FIELD(useScopeDrift);
				COPY_FIELD(alwaysShatterGlassOnImpact);
				COPY_FIELD(oldWeapon);
				COPY_FIELD(raiseToHold);
				COPY_FIELD(notifyOnPlayerImpact);
				COPY_FIELD(decreasingKick);
				COPY_FIELD(counterSilencer);
				COPY_FIELD(projSuppressedByEMP);
				COPY_FIELD(projDisabledByEMP);
				COPY_FIELD(autosimDisableVariableRate);
				COPY_FIELD(projPlayTrailEffectForOwnerOnly);
				COPY_FIELD(projPlayBeaconEffectForOwnerOnly);
				COPY_FIELD(projKillTrailEffectOnDeath);
				COPY_FIELD(projKillBeaconEffectOnDeath);
				COPY_FIELD(reticleDetonateHide);
				COPY_FIELD(cloaked);
				COPY_FIELD(adsHideWeapon);
				COPY_FIELD(hasTransientModels);
				COPY_FIELD(signatureAmmoAlternate);
				COPY_FIELD(useScriptCallbackForHit);
				COPY_FIELD(adsDofPhysicalFstop);
				COPY_FIELD(adsDofPhysicalFocusDistance);
				COPY_FIELD(autosimSpeedScale);
				COPY_FIELD(reactiveMotionRadiusScale);
				COPY_FIELD(reactiveMotionFrequencyScale);
				COPY_FIELD(reactiveMotionAmplitudeScale);
				COPY_FIELD(reactiveMotionFalloff);
				COPY_FIELD(reactiveMotionLifetime);

				h1_asset->playerAnimType = convert_player_anim_type(asset->playerAnimType);
				h1_asset->impactType = convert_impact_type(asset->impactType);
				h1_asset->inventoryType = convert_inventory_type(asset->inventoryType);
				h1_asset->offhandClass = convert_offhand_class(asset->offhandClass);
				h1_asset->projExplosion = convert_proj_explosion(asset->projExplosion);
				h1_asset->guidedMissileType = convert_guided_missile_type(asset->guidedMissileType);
				if (asset->projExplosion == WEAPPROJEXP_SPAWNER)
				{
					ZONETOOL_WARNING("weapon \"%s\": projectile explosion type \"spawner\" does not exist in h1, using none", asset->name);
				}

				h1_asset->adsSceneBlur = asset->adsSceneBlur > 0.0f;
				h1_asset->adsSceneBlurStrength = asset->adsSceneBlur;
				h1_asset->adsSceneBlurPhysicalScale = 0.0f;
				h1_asset->usesSniperScope = asset->overlay.shader != nullptr;
				h1_asset->knifeAttachTagLeft = false;
				h1_asset->inspectAnimTime = 0;
				h1_asset->bulletsPerTag = 0;
				h1_asset->maxTags = 0;
				COPY_ARR_(originalAccuracyGraphKnotCount, accuracyGraphKnotCount);
				h1_asset->fU_3604[0] = 30.0f;
				h1_asset->fU_3604[1] = 0.0f;
				h1_asset->fU_3604[2] = 0.5899999737739563f;

				return h1_asset;
			}

			void dump(WeaponDef* asset)
			{
				utils::memory::allocator allocator;
				auto* converted_asset = convert(asset, allocator);
				zonetool::h1::weapon_def::dump(converted_asset);
			}

			zonetool::h1::weapAnimFiles_t convert_anim_index(const weapAnimFiles_t index)
			{
				for (const auto& [s1_anim, h1_anim] : anim_map)
				{
					if (s1_anim == index)
					{
						return h1_anim;
					}
				}

				return zonetool::h1::WEAP_ANIM_INVALID;
			}
		}
	}
}
