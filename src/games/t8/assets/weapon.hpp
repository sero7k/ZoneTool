#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class attachment
	{
	public:
		static void read(zone_reader& reader, Attachment* asset);
	};

	class attachment_unique
	{
	public:
		static void read(zone_reader& reader, AttachmentUnique* asset);
	};

	class gesture
	{
	public:
		static void read(zone_reader& reader, Gesture* asset);
	};

	class gesture_table
	{
	public:
		static void read(zone_reader& reader, GestureTable* asset);
	};

	class shared_weapon_sounds
	{
	public:
		static void read(zone_reader& reader, SharedWeaponSounds* asset);
	};

	class weapon
	{
	public:
		static void read(zone_reader& reader, Weapon* asset);
	};

	class weapon_camo
	{
	public:
		static void read(zone_reader& reader, WeaponCamo* asset);
	};

	class weapon_tunables
	{
	public:
		static void read(zone_reader& reader, WeaponTunables* asset);
	};
}
