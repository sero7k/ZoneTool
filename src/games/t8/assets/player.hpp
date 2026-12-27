#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class character_body_type
	{
	public:
		static void read(zone_reader& reader, CharacterBodyType* asset);
	};

	class char_mixer
	{
	public:
		static void read(zone_reader& reader, CharMixer* asset);
	};

	class customization_table
	{
	public:
		static void read(zone_reader& reader, CustomizationTable* asset);
	};

	class motion_matching_input
	{
	public:
		static void read(zone_reader& reader, MotionMatchingInput* asset);
	};

	class player_animation
	{
	public:
		static void read(zone_reader& reader, PlayerAnimation* asset);
	};

	class player_fx_table
	{
	public:
		static void read(zone_reader& reader, PlayerFxTable* asset);
	};

	class player_movement_tunables
	{
	public:
		static void read(zone_reader& reader, PlayerMovementTunables* asset);
	};

	class player_outfit
	{
	public:
		static void read(zone_reader& reader, PlayerOutfit* asset);
	};

	class player_role_category
	{
	public:
		static void read(zone_reader& reader, PlayerRoleCategory* asset);
	};

	class player_role_category_table
	{
	public:
		static void read(zone_reader& reader, PlayerRoleCategoryTable* asset);
	};

	class player_role_template
	{
	public:
		static void read(zone_reader& reader, PlayerRoleTemplate* asset);
	};

	class player_sounds_table
	{
	public:
		static void read(zone_reader& reader, PlayerSoundsTable* asset);
	};

	class player_talent_template
	{
	public:
		static void read(zone_reader& reader, PlayerTalentTemplate* asset);
	};

	class spray_or_gesture_item
	{
	public:
		static void read(zone_reader& reader, SprayOrGestureItem* asset);
	};

	class spray_or_gesture_list
	{
	public:
		static void read(zone_reader& reader, SprayOrGestureList* asset);
	};

	class talent
	{
	public:
		static void read(zone_reader& reader, Talent* asset);
	};
}
