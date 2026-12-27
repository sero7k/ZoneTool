#include <std_include.hpp>

#include "../include.hpp"
#include "map_rules.hpp"
#include "script.hpp"

#undef CONST // winnt.h macro, clashes with the arc token kind
#include <xsk/arc/engine/t7.hpp>

namespace zonetool::t9::converter::t7::script
{
	namespace
	{
		namespace target = zonetool::t7;

		std::vector<std::uint8_t> compile(const std::string& name, const std::string& source, const xsk::arc::instance instance)
		{
			xsk::arc::t7::context context(instance);
			context.init(xsk::arc::build::prod, [](const std::string& include) -> std::vector<std::uint8_t>
			{
				throw std::runtime_error(std::format("script include \"{}\" is not available", include));
			});

			std::vector<std::uint8_t> data(source.begin(), source.end());
			const auto assembly = context.compiler().compile(name, data);
			const auto [bytecode, map] = context.assembler().assemble(*assembly, name);
			return {bytecode.data, bytecode.data + bytecode.size};
		}

		void write_script(const std::string& name, const std::string& source, const xsk::arc::instance instance)
		{
			auto bytecode = compile(name, source, instance);

			target::ScriptParseTree tree{};
			tree.name = name.data();
			tree.len = static_cast<std::int32_t>(bytecode.size());
			tree.buffer = bytecode.data();
			write_asset(target::ASSET_TYPE_SCRIPTPARSETREE, &tree, name);
		}

		std::string make_ladder_script(const std::vector<clipmap::ladder>& ladders) // BO3 player movement has no ladders
		{
			std::string text = "\nfunction climb_ladders()\n{\n\tlevel.map_ladders = [];\n";
			for (const auto& ladder : ladders)
			{
				text += std::format("\tadd_ladder( ( {}, {}, {} ), ( {}, {}, 0 ), {}, {} );\n", ladder.bottom[0], ladder.bottom[1], ladder.bottom[2], ladder.normal[0],
					ladder.normal[1], ladder.height, ladder.half_width);
			}

			return text + R"(
	while ( true )
	{
		players = GetPlayers();
		for ( i = 0; i < players.size; i++ )
		{
			if ( IsAlive( players[ i ] ) )
			{
				players[ i ] update_ladder();
			}
		}

		wait 0.05;
	}
}

function add_ladder( bottom, normal, height, half_width )
{
	ladder = SpawnStruct();
	ladder.bottom = bottom;
	ladder.normal = normal;
	ladder.height = height;
	ladder.half_width = half_width;
	level.map_ladders[ level.map_ladders.size ] = ladder;
}

function is_at_ladder( ladder )
{
	offset = self.origin - ladder.bottom;
	distance = VectorDot( offset, ladder.normal );
	side = VectorDot( offset, ( 0 - ladder.normal[ 1 ], ladder.normal[ 0 ], 0 ) );
	return distance > 0 && distance < 24 && Abs( side ) < ladder.half_width + 8 && offset[ 2 ] > -16 && offset[ 2 ] < ladder.height + 4;
}

function find_ladder()
{
	for ( i = 0; i < level.map_ladders.size; i++ )
	{
		if ( self is_at_ladder( level.map_ladders[ i ] ) )
		{
			return level.map_ladders[ i ];
		}
	}

	return undefined;
}

function leap_off_ladder()
{
	if ( GetTime() >= self.ladder_leap_time || self IsOnGround() )
	{
		self.ladder_leap = undefined;
		return;
	}

	velocity = self GetVelocity();
	self SetVelocity( self.ladder_leap + ( 0, 0, velocity[ 2 ] ) );
}

function update_ladder()
{
	if ( isdefined( self.ladder_leap ) )
	{
		self leap_off_ladder();
		return;
	}

	ladder = self find_ladder();
	if ( !isdefined( ladder ) || self IsMantling() || self GetStance() == "prone" )
	{
		self.ladder_time = undefined;
		return;
	}

	move = self GetNormalizedMovement();
	angles = self GetPlayerAngles();
	facing = 0 - VectorDot( AnglesToForward( ( 0, angles[ 1 ], 0 ) ), ladder.normal );
	climb = move[ 0 ];
	if ( facing < 0 || angles[ 0 ] > 50 )
	{
		climb = 0 - climb;
	}

	if ( !isdefined( self.ladder_time ) )
	{
		if ( self IsOnGround() && ( climb <= 0.1 || facing < 0.5 ) )
		{
			return;
		}

		self.ladder_time = GetTime();
	}

	self SetDoubleJumpEnergy( 0 );
	if ( self JumpButtonPressed() && GetTime() - self.ladder_time > 300 )
	{
		self.ladder_time = undefined;
		self.ladder_leap = ladder.normal * 160;
		self.ladder_leap_time = GetTime() + 300;
		self SetVelocity( self.ladder_leap + ( 0, 0, 120 ) );
		return;
	}

	if ( self IsOnGround() && self.origin[ 2 ] < ladder.bottom[ 2 ] + 16 )
	{
		if ( climb <= 0.1 )
		{
			self.ladder_time = undefined;
			return;
		}

		self SetOrigin( self.origin + ( 0, 0, 8 ) );
	}

	right = AnglesToRight( ( 0, angles[ 1 ], 0 ) );
	velocity = right * ( move[ 1 ] * 60 ) - ladder.normal * 40;
	if ( self.origin[ 2 ] > ladder.bottom[ 2 ] + ladder.height - 6 && climb > 0.1 )
	{
		self SetVelocity( ( 0, 0, 160 ) - ladder.normal * 130 );
		return;
	}

	self SetVelocity( velocity + ( 0, 0, climb * 130 + 20 ) );
}
)";
		}

		constexpr auto vehicle_script = R"(
function watch_vehicles()
{
	foreach ( vehicle in GetEntArray( "destructible", "targetname" ) )
	{
		vehicle thread hurt_around_vehicle();
	}
}

function hurt_around_vehicle()
{
	self thread keep_vehicle_attacker();
	self waittill( "car_dead" );
	wait 0.05;
	if ( !isdefined( self ) )
	{
		return;
	}

	center = self.origin + ( 0, 0, 30 );
	if ( isdefined( self.map_attacker ) )
	{
		self RadiusDamage( center, 227, 300, 100, self.map_attacker, "MOD_EXPLOSIVE", GetWeapon( "destructible_car" ) );
	}
	else
	{
		self RadiusDamage( center, 227, 300, 100 );
	}
}

function keep_vehicle_attacker()
{
	self waittill( "death", attacker );
	if ( isdefined( self ) )
	{
		self.map_attacker = attacker;
	}
}
)"; // stock falloff up to the deadly radius, the stock call starts at the origin in the ground

		std::string make_zip_line_script(const std::vector<mapents::zip_line>& lines) // T9 moves the player by its own law (sub_7FF6E38742C0)
		{
			std::string text = "\nfunction run_zip_lines()\n{\n";
			for (const auto& line : lines)
			{
				text += std::format("\tadd_zip_line( ( {}, {}, {} ), ( {}, {}, {} ), {}, {}, \"{}\" );\n", line.start[0], line.start[1], line.start[2], line.end[0], line.end[1], line.end[2],
					line.radius, line.height, line.modes);
			}

			return text + R"(}

function add_zip_line( start, end, radius, height, modes )
{
	gametype = ToLower( GetDvarString( "g_gametype" ) );
	names = StrTok( modes, " " );
	used = names.size == 0;
	for ( i = 0; i < names.size; i++ )
	{
		used = used || names[ i ] == gametype;
	}

	if ( !used )
	{
		return;
	}

	trigger = Spawn( "trigger_radius_use", start + ( 0, 0, 16 ), 0, radius, height );
	trigger TriggerIgnoreTeam();
	trigger SetCursorHint( "HINT_NOICON" );
	trigger SetHintString( "Hold ^3[{+activate}]^7 to use the zip line" );
	trigger thread watch_zip_line( end );
}

function watch_zip_line( end )
{
	while ( true )
	{
		self waittill( "trigger", player );
		if ( IsPlayer( player ) && IsAlive( player ) && !isdefined( player.zip_line ) && !( player IsMantling() ) && player GetStance() != "prone" )
		{
			player thread ride_zip_line( end );
		}
	}
}

function delete_zip_line( player )
{
	player util::waittill_any( "disconnect", "zip_line_end" );
	self Delete();
}

function ride_zip_line( end )
{
	self endon( "disconnect" );
	mover = Spawn( "script_origin", self.origin );
	self.zip_line = mover;
	mover thread delete_zip_line( self );
	direction = VectorNormalize( end - self.origin );
	speed = VectorDot( self GetVelocity(), direction );
	if ( speed < 0 )
	{
		speed = 0;
	}

	self PlayerLinkTo( mover );
	while ( IsAlive( self ) && !( self JumpButtonPressed() ) )
	{
		left = Distance( mover.origin, end );
		if ( left < 90 )
		{
			break;
		}

		if ( left < 500 )
		{
			speed = ( speed > 400 ? speed - 45 : 400 );
		}
		else if ( speed < 1000 )
		{
			speed += 12.8;
		}

		direction = VectorNormalize( end - mover.origin );
		mover MoveTo( mover.origin + VectorScale( direction, speed * 0.05 ), 0.05 );
		wait 0.05;
	}

	self Unlink();
	self SetVelocity( VectorScale( direction, speed ) );
	self.zip_line = undefined;
	self notify( "zip_line_end" );
}
)"; // 256 units/s2 up to 1000, 900 down to 400 in the last 500
		}

		std::string make_group_script(const std::vector<map_rules::prop_group>& groups, const std::string_view hide_group)
		{
			std::string text = "\nfunction hide_prop_groups()\n{\n";
			for (const auto& group : groups)
			{
				text += std::format("\thide_prop_group( \"{}\", \"{}\" );\n", group.name, group.modes);
			}

			return text + R"(}

function hide_prop_group( name, modes )
{
	gametype = ToLower( GetDvarString( "g_gametype" ) );
	shown = StrTok( modes, " " );
	for ( i = 0; i < shown.size; i++ )
	{
		if ( shown[ i ] == gametype )
		{
			return;
		}
	}
)" + std::string(hide_group) + "}\n";
		}

		constexpr auto hide_group_server = R"(
	HideMiscModels( name );
	entities = GetEntArray( name, "targetname" );
	for ( i = 0; i < entities.size; i++ )
	{
		entities[ i ] Delete();
	}
)";

		constexpr auto hide_group_client = R"(
	decals = FindVolumeDecalIndexArray( name );
	for ( i = 0; i < decals.size; i++ )
	{
		HideVolumeDecal( decals[ i ] );
	}
)";

		constexpr auto train_includes = R"(#using scripts\shared\clientfield_shared;
#using scripts\shared\gameobjects_shared;
#using scripts\mp\gametypes\_globallogic_audio;
#using scripts\mp\gametypes\_globallogic_utils;
#using scripts\mp\killstreaks\_supplydrop;
)";
		constexpr auto train_field = "\tclientfield::register( \"scriptmover\", \"train_dust\", 1, 1, \"int\" );\n\tclientfield::register( \"scriptmover\", \"train_move\", 1, 1, \"int\" );\n";
		constexpr auto train_field_client = "\tclientfield::register( \"scriptmover\", \"train_dust\", 1, 1, \"int\", &set_train_dust, false, false );\n\tclientfield::register( \"scriptmover\", \"train_move\", 1, 1, \"int\", &set_train_rumble, false, false );\n";

		constexpr auto event_field = "\tclientfield::register( \"world\", \"scene_event\", 1, 2, \"int\" );\n";
		constexpr auto event_field_client = "\tclientfield::register( \"world\", \"scene_event\", 1, 2, \"int\", &set_scene_event, false, false );\n";
		constexpr auto event_script_server = R"(
function run_scene_event()
{
	if ( !util::isFirstRound() )
	{
		return;
	}

	level clientfield::set( "scene_event", 1 );
	level waittill( "prematch_over" );
	level clientfield::set( "scene_event", 2 );
}
)";

		std::string make_event_script_client(const scene_props::event_script& event)
		{
			std::string scenes;
			for (const auto& name : event.bundles)
			{
				scenes += std::format("\n\tstart_scene_event( \"{}\", plays );", name);
			}

			std::string rumbles;
			auto last = 0.0f;
			for (const auto seconds : event.rumble.empty() ? std::vector<float>{} : event.rumble_seconds)
			{
				rumbles += std::format("\twait {:.2f};\n\tGetLocalPlayer( client ) PlayRumbleOnEntity( client, \"{}\" );\n", seconds - last, event.rumble);
				last = seconds;
			}

			return std::format(R"(
function set_scene_event( client, old_value, new_value, is_new, is_first, field, was_jump )
{{
	if ( new_value == 0 || ( new_value == 2 && old_value != 1 ) )
	{{
		return;
	}}

	plays = new_value == 2;{}
	if ( plays )
	{{
		level thread rumble_scene_event( client );
	}}
}}

function start_scene_event( name, plays )
{{
	if ( plays )
	{{
		level thread scene::play( name );
	}}
	else
	{{
		level thread scene::init( name );
	}}
}}

function rumble_scene_event( client )
{{
{}}}
)", scenes, rumbles);
		}

		std::string make_flag_script(const std::map<std::string, int>& flag_rings) // same as the scripts of the stock maps
		{
			std::string text = "\nfunction set_flag_rings()\n{\n\tlevel.map_flag_rings = [];\n";
			for (const auto& [flag, radius] : flag_rings)
			{
				text += std::format("\tlevel.map_flag_rings[ \"{}\" ] = \"_r{}\";\n", flag, radius);
				for (const auto* kind : {"marker", "cap_indicator"})
				{
					for (const auto* team : {"neutral", "team"})
					{
						add_run_time_asset(target::BGCACHE_CLIENT_FX, std::format("ui/fx_dom_{}_{}_r{}", kind, team, radius));
					}
				}
			}

			return text + R"(	level.domFlagBaseFxOverride = &get_flag_marker;
	level.domFlagCapFxOverride = &get_flag_cap_indicator;
}

function get_flag_fx( kind, flag, team )
{
	if ( !isdefined( level.map_flag_rings[ flag.name ] ) )
	{
		return undefined;
	}

	if ( team != "neutral" )
	{
		team = "team";
	}

	return "ui/fx_dom_" + kind + "_" + team + level.map_flag_rings[ flag.name ];
}

function get_flag_marker( flag, team )
{
	return get_flag_fx( "marker", flag, team );
}

function get_flag_cap_indicator( flag, team )
{
	return get_flag_fx( "cap_indicator", flag, team );
}
)";
		}
	}

	std::string dump_healing(const std::string& weapon_name, const std::int32_t heal_time)
	{
		const auto source = std::format(R"(#using scripts\codescripts\struct;
#using scripts\shared\callbacks_shared;
#using scripts\shared\system_shared;

#namespace {0};

function autoexec __init__sytem__()
{{
	system::register( "{0}", &__init__, undefined, undefined );
}}

function __init__()
{{
	level.{0}_weapon = GetWeapon( "{0}" );
	callback::on_spawned( &watch_use );
}}

function watch_use()
{{
	self endon( "disconnect" );
	self endon( "death" );
	self notify( "{0}_watch" );
	self endon( "{0}_watch" );
	while ( true )
	{{
		self waittill( "grenade_fire", item, weapon );
		if ( weapon != level.{0}_weapon )
		{{
			continue;
		}}

		if ( isdefined( item ) )
		{{
			item Delete();
		}}

		self thread heal( {1} );
	}}
}}

function stop_on_damage()
{{
	self endon( "disconnect" );
	self endon( "death" );
	self endon( "{0}_end" );
	self waittill( "damage" );
	self notify( "{0}_end" );
}}

function heal( seconds )
{{
	self endon( "disconnect" );
	self endon( "death" );
	self notify( "{0}_end" );
	self endon( "{0}_end" );
	self thread stop_on_damage();
	rate = self.maxhealth / seconds;
	health = self.health;
	while ( self.health < self.maxhealth )
	{{
		wait 0.05;
		health = Max( health, self.health ) + rate * 0.05;
		self.health = Int( Min( health, self.maxhealth ) );
	}}

	self notify( "{0}_end" );
}}
)", weapon_name, static_cast<float>(heal_time) / 1000.0f);

		const auto script = "scripts\\mp\\" + weapon_name;
		try
		{
			write_script(std::format("scripts/mp/{}.gsc", weapon_name), source, xsk::arc::instance::server);
			return script;
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("weapon script \"%s\": %s", weapon_name.data(), e.what());
			return {};
		}
	}

	std::string write_shared(const std::string& name, const std::string& source)
	{
		try
		{
			write_script(std::format("scripts/mp/{}.gsc", name), source, xsk::arc::instance::server);
			write_script(std::format("scripts/mp/{}.csc", name), source, xsk::arc::instance::client);
			return "scripts\\mp\\" + name;
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("script \"%s\": %s", name.data(), e.what());
			return {};
		}
	}

	void dump(const std::vector<clipmap::ladder>& ladders, const std::map<std::string, int>& flag_rings, const std::string& end_camera,
		const bool has_vehicles, const train::scripts& train, const scene_props::event_script& event, const std::vector<mapents::zip_line>& zip_lines,
		const std::vector<std::string>& scripts, const std::string& shared_script, const std::string& map_name)
	{
		const auto groups = map_rules::find_used_groups();
		const auto disabled_zones = map_rules::find_disabled_zones(map_name);
		std::string zones = disabled_zones.empty() ? "" : "\tlevel.levelkothdisable = [];\n";
		for (const auto& zone : disabled_zones)
		{
			zones += std::format("\tlevel.levelkothdisable[ level.levelkothdisable.size ] = Spawn( \"trigger_radius\", ( {}, {}, {} ), 0, {}, {} );\n", zone.origin[0], zone.origin[1],
				zone.origin[2], zone.radius, zone.height);
		}

		std::string areas;
		for (const auto& area : map_rules::find_out_of_bounds_areas(map_name))
		{
			areas += std::format("\n\ttrigger = Spawn( \"trigger_radius\", ( {}, {}, {} ), 0, {}, {} );\n\ttrigger thread oob::run_oob_trigger();", area.origin[0], area.origin[1],
				area.origin[2], area.radius, area.height);
		}

		std::string includes = areas.empty() ? "" : "#using scripts\\shared\\_oob;\n";
		for (const auto& script : scripts)
		{
			includes += std::format("#using {};\n", script);
		}

		const auto shared_include = shared_script.empty() ? std::string{} : std::format("#using {};\n", shared_script);
		includes += shared_include;
		auto server = std::format(R"({6}#using scripts\codescripts\struct;
#using scripts\shared\util_shared;
#using scripts\mp\_load;
#using scripts\mp\_util;
#using scripts\shared\compass;

#namespace {0};

function main()
{{
{4}	load::main();
	compass::setupMiniMap( "compass_map_{0}" );
	SetDvar( "compassmaxrange", "2100" );
	SetDvar( "doublejump_enabled", 0 );
	SetDvar( "wallrun_enabled", 0 );{1}{2}{3}{5}
}}
)", map_name, ladders.empty() ? "" : "\n\tlevel thread climb_ladders();", has_vehicles ? "\n\tlevel thread watch_vehicles();" : "",
			groups.empty() ? "" : "\n\thide_prop_groups();", (train.server.empty() ? "" : train_field) + std::string(event.bundles.empty() ? "" : event_field) + zones,
			areas + (zip_lines.empty() ? "" : "\n\trun_zip_lines();") + (train.server.empty() ? "" : "\n\tlevel thread run_train();") + (event.bundles.empty() ? "" : "\n\tlevel thread run_scene_event();"),
			includes + (train.server.empty() ? event.bundles.empty() ? "" : "#using scripts\\shared\\clientfield_shared;\n" : train_includes));
		server += train.server;
		if (!event.bundles.empty())
		{
			server += event_script_server;
		}

		if (!groups.empty())
		{
			server += make_group_script(groups, hide_group_server);
		}

		if (!ladders.empty())
		{
			server += make_ladder_script(ladders);
			ZONETOOL_INFO("map script \"%s\": %zu ladders", map_name.data(), ladders.size());
		}

		if (!zip_lines.empty())
		{
			server += make_zip_line_script(zip_lines);
			ZONETOOL_INFO("map script \"%s\": %zu zip line starts", map_name.data(), zip_lines.size());
		}

		if (has_vehicles)
		{
			server += vehicle_script;
		}

		auto client = shared_include + std::format(R"({4}#using scripts\codescripts\struct;
#using scripts\shared\util_shared;
#using scripts\mp\_load;
#using scripts\mp\_util;

#namespace {0};

function main()
{{
{5}	load::main();{1}{2}{3}{6}
}}
)", map_name, flag_rings.empty() ? "" : "\n\tset_flag_rings();", end_camera.empty() ? "" : std::format("\n\tlevel.endGameXCamName = \"{}\";", end_camera), groups.empty() ? "" : "\n\thide_prop_groups();",
			std::string(train.client.empty() && event.bundles.empty() ? "" : "#using scripts\\shared\\clientfield_shared;\n") + (event.bundles.empty() ? "" : "#using scripts\\shared\\scene_shared;\n"),
			std::string(train.client.empty() ? "" : train_field_client) + (event.bundles.empty() ? "" : event_field_client), train.client.empty() ? "" : "\n\trun_train();");
		client += train.client;
		if (!event.bundles.empty())
		{
			client += make_event_script_client(event);
		}

		if (!groups.empty())
		{
			client += make_group_script(groups, hide_group_client);
		}

		if (!flag_rings.empty())
		{
			client += make_flag_script(flag_rings);
		}

		try
		{
			write_script(std::format("scripts/mp/{}.gsc", map_name), server, xsk::arc::instance::server);
			write_script(std::format("scripts/mp/{}.csc", map_name), client, xsk::arc::instance::client);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("map script \"%s\": %s", map_name.data(), e.what());
		}
	}
}
