#pragma once
#include "../t7.hpp"

namespace zonetool::t7
{
	class xcam
	{
	public:
		static void read(auto& reader, XCam* asset);
	};

	class stringtable
	{
	public:
		static void read(auto& reader, StringTable* asset);
	};

	class bitfield
	{
	public:
		static void read(auto& reader, BitField* asset);
	};

	class shellshock
	{
	public:
		static void read(auto& reader, ShellshockParams* asset);
	};

	class vehicle_sound_def
	{
	public:
		static void read(auto& reader, VehicleSoundDef* asset);
	};

	class vehicle_fx_def
	{
	public:
		static void read(auto& reader, VehicleFxDef* asset);
	};

	class rumble
	{
	public:
		static void read(auto& reader, RumbleInfo* asset);
	};

	class vehicledef
	{
	public:
		static void read(auto& reader, VehicleDef* asset);
	};

	class entity_fx_impacts
	{
	public:
		static void read(auto& reader, EntityFxImpacts* asset);
	};

	class scriptbundle_list
	{
	public:
		static void read(auto& reader, ScriptBundleList* asset);
	};

	class objective
	{
	public:
		static void read(auto& reader, Objective* asset);
	};

	class objective_list
	{
	public:
		static void read(auto& reader, ObjectiveList* asset);
	};

	class impact_fx
	{
	public:
		static void read(auto& reader, ImpactFx* asset);
	};

	class tracer
	{
	public:
		static void read(auto& reader, TracerDef* asset);
	};

	class weapon_camo
	{
	public:
		static void read(auto& reader, WeaponCamo* asset);
	};

	class medal
	{
	public:
		static void read(auto& reader, Medal* asset);
	};

	class medal_table
	{
	public:
		static void read(auto& reader, MedalTable* asset);
	};

	class player_sounds
	{
	public:
		static void read(auto& reader, PlayerSounds* asset);
	};

	class laser
	{
	public:
		static void read(auto& reader, LaserDef* asset);
	};

	class player_fx
	{
	public:
		static void read(auto& reader, PlayerFx* asset);
	};

	class flame_table
	{
	public:
		static void read(auto& reader, FlameTable* asset);
	};

	class customization_table_color
	{
	public:
		static void read(auto& reader, CustomizationTableColor* asset);
	};

	class customization_table
	{
	public:
		static void read(auto& reader, CustomizationTable* asset);
	};

	class customization_table_fe_images
	{
	public:
		static void read(auto& reader, CustomizationTableFeImages* asset);
	};

	class beam
	{
	public:
		static void read(auto& reader, BeamDef* asset);
	};

	class map_table
	{
	public:
		static void read(auto& reader, MapTable* asset);
	};

	class streamer_hint
	{
	public:
		static void read(auto& reader, StreamerHint* asset);
	};

	class sound_patch
	{
	public:
		static void read(auto& reader, SoundPatch* asset);
	};

	class loc_dmg_table
	{
	public:
		static void read(auto& reader, LocDmgTable* asset);
	};

	class map_table_loading_images
	{
	public:
		static void read(auto& reader, MapTableLoadingImages* asset);
	};

	class bullet_penetration
	{
	public:
		static void read(auto& reader, BulletPenetrationTable* asset);
	};

	class ddl
	{
	public:
		static void read(auto& reader, DDLRoot* asset);

	private:
		static void read_def(auto& reader, DDLDef* def);
	};

	class leaderboard
	{
	public:
		static void read(auto& reader, LeaderboardDef* asset);
	};

	class cg_media
	{
	public:
		static void read(auto& reader, CgMediaTable* asset);
	};

	class font_icon
	{
	public:
		static void read(auto& reader, FontIcon* asset);
	};

	class compute_shader_set
	{
	public:
		static void read(auto& reader, MaterialComputeShaderSet* asset);
	};

	class snd_driver_globals
	{
	public:
		static void read(auto& reader, SndDriverGlobals* asset);
	};

	class structured_table
	{
	public:
		static void read(auto& reader, StructuredTable* asset);
	};

	class surfacefx_table
	{
	public:
		static void read(auto& reader, SurfaceFxTable* asset);
	};

	class surfacesounddef
	{
	public:
		static void read(auto& reader, SurfaceSoundDef* asset);
	};

	class footstep_table
	{
	public:
		static void read(auto& reader, FootstepTableDef* asset);
	};

	class entitysoundimpacts
	{
	public:
		static void read(auto& reader, EntitySoundImpacts* asset);
	};

	class impact_sound
	{
	public:
		static void read(auto& reader, SoundsImpactTable* asset);
	};

	class zbarrier
	{
	public:
		static void read(auto& reader, ZBarrierDef* asset);
	};

	class scriptbundle
	{
	public:
		static void read(auto& reader, ScriptBundle* asset);
	};

	class glasses
	{
	public:
		static void read(auto& reader, Glasses* asset);
	};
}
