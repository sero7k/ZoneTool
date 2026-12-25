#include <std_include.hpp>
#include "map_script.hpp"
#include "submodels.hpp"
#include "../mapents.hpp"
#include "../mapents/entities.hpp"
#include "../sound.hpp"

namespace zonetool::t7::converter::h1::scripts::map_script
{
	namespace
	{
		constexpr auto emitter_functions = R"(
loop_sound( alias, origin )
{
    ent = spawn( "script_origin", origin );
    ent playloopsound( alias );
    ent willneverchange();
}

random_sound( alias, origin, wait_min, wait_max, range )
{
    level endon( "game_ended" );

    for (;;)
    {
        wait( randomfloatrange( wait_min, wait_max ) );

        if ( !isdefined( level.players ) )
            continue;

        foreach ( player in level.players )
        {
            if ( distancesquared( player.origin, origin ) < range * range )
            {
                playsoundatpos( origin, alias );
                break;
            }
        }
    }
}
)";

		constexpr auto scene_functions = R"(
play_scene( moving )
{
    delay = 0;

    if ( isdefined( self.script_delay_min ) )
        delay = float( self.script_delay_min );

    if ( isdefined( self.script_delay_max ) && float( self.script_delay_max ) > delay )
        delay += randomfloat( float( self.script_delay_max ) - delay );

    if ( delay > 0 )
    {
        self hide();
        wait( delay );
        self show();
    }

    if ( moving )
    {
        self notsolid();
        self scriptmodelplayanimdeltamotion( self.script_noteworthy );
    }
    else
        self scriptmodelplayanim( self.script_noteworthy );

    self show_submodels();
    self thread play_scene_sounds();
    self play_scene_effects();
}

play_effect( effect, tag, time, period )
{
    for ( next = gettime() + time * 1000; ; next += period * 1000 )
    {
        wait( max( 0.05, ( next - gettime() ) / 1000 ) );
        playfxontag( level._effect[effect], self, tag );
    }
}

play_effect_for_time( effect, tag, time, seconds, period )
{
    for ( next = gettime() + time * 1000; ; next += period * 1000 )
    {
        wait( max( 0.05, ( next - gettime() ) / 1000 ) );
        playfxontag( level._effect[effect], self, tag );
        wait( max( 0.05, ( next - gettime() ) / 1000 + seconds ) );
        stopfxontag( level._effect[effect], self, tag );
    }
}

play_exploder( id, time )
{
    wait( max( 0.05, time ) );
    common_scripts\_exploder::exploder( id );
}

play_exploder_for( id, time, seconds, period )
{
    for ( next = gettime() + time * 1000; ; next += period * 1000 )
    {
        wait( max( 0.05, ( next - gettime() ) / 1000 ) );
        common_scripts\_exploder::exploder( id );
        wait( max( 0.05, ( next - gettime() ) / 1000 + seconds ) );
        common_scripts\_exploder::stop_exploder_proc( id );
        common_scripts\_exploder::deactivate_clientside_exploder( id );
    }
}

play_endless_effect( effect, tag )
{
    if ( isdefined( level.players ) )
    {
        foreach ( player in level.players )
            self thread play_effect_for( effect, tag, player );
    }

    for (;;)
    {
        level waittill( "connected", player );
        self thread play_effect_for( effect, tag, player );
    }
}

play_effect_for( effect, tag, player )
{
    player endon( "disconnect" );
    player waittill( "spawned_player" );
    playfxontagforclients( level._effect[effect], self, tag, player );
}

sound_origin( tag )
{
    ent = spawn( "script_origin", self.origin );

    if ( tag == "" )
        ent linkto( self );
    else
        ent linkto( self, tag, ( 0, 0, 0 ), ( 0, 0, 0 ) );

    return ent;
}

play_loop_sound( alias, tag, time )
{
    ent = self sound_origin( tag );

    if ( time > 0 )
        wait( time );

    ent playloopsound( alias );
}

play_loop_sound_for( alias, tag, time, seconds, period )
{
    ent = self sound_origin( tag );

    for ( next = gettime() + time * 1000; ; next += period * 1000 )
    {
        wait( max( 0.05, ( next - gettime() ) / 1000 ) );
        ent playloopsound( alias );
        wait( max( 0.05, ( next - gettime() ) / 1000 + seconds ) );
        ent stoploopsound();
    }
}

play_sound( alias, tag, time, period )
{
    ent = self sound_origin( tag );

    for ( next = gettime() + time * 1000; ; next += period * 1000 )
    {
        wait( max( 0.05, ( next - gettime() ) / 1000 ) );
        ent playsoundonmovingent( alias );
    }
}

play_script_sound( alias, origin, time, seconds )
{
    wait( time );
    ent = spawn( "script_origin", origin );
    ent playloopsound( alias );
    wait( seconds );
    ent stoploopsound();
    wait( 0.05 );
    ent delete();
}
)";

		constexpr auto rotate_function = R"(
rotate_object()
{
    axis = "yaw";
    angle = 36000;
    seconds = 1200;
    start_angles = self.angles;

    if ( isdefined( self.script_noteworthy ) )
        axis = self.script_noteworthy;

    if ( isdefined( self.script_duration ) && float( self.script_duration ) != 0 )
        seconds = float( self.script_duration ) * 100;

    if ( seconds < 0 )
    {
        angle *= -1;
        seconds *= -1;
    }

    for (;;)
    {
        if ( axis == "roll" )
            self rotateroll( angle, seconds );
        else if ( axis == "pitch" )
            self rotatepitch( angle, seconds );
        else
            self rotateyaw( angle, seconds );

        self waittill( "rotatedone" );
        self.angles = start_angles;
    }
}
)";

		constexpr auto bump_functions = R"(
watch_bump( alias )
{
    level endon( "game_ended" );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.bump_trigger ) )
            player thread play_bump( self, alias );
    }
}

play_bump( trigger, alias )
{
    self endon( "disconnect" );
    self.bump_trigger = trigger;
    self playsound( alias );

    while ( self istouching( trigger ) && maps\mp\_utility::isreallyalive( self ) )
        wait( 0.1 );

    self.bump_trigger = undefined;
}
)";

		constexpr auto step_functions = R"(
watch_steps( own, other )
{
    level endon( "game_ended" );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.step_trigger ) )
            player thread play_steps( self, own, other );
    }
}

play_steps( trigger, own, other )
{
    self endon( "disconnect" );
    self.step_trigger = trigger;
    last = self.origin;

    while ( maps\mp\_utility::isreallyalive( self ) && self istouching( trigger ) )
    {
        wait( 0.05 );

        if ( distance2dsquared( self.origin, last ) < 77 * 77 )
            continue;

        last = self.origin;

        if ( !self isonground() )
            continue;

        foreach ( player in level.players )
        {
            if ( player == self )
                self playsoundtoplayer( own, player );
            else if ( other != "" && !isbot( player ) )
                self playsoundtoplayer( other, player );
        }
    }

    self.step_trigger = undefined;
}
)";

		constexpr auto out_of_bounds_functions = R"(
watch_out_of_bounds()
{
    level endon( "game_ended" );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.out_of_bounds ) && maps\mp\_utility::isreallyalive( player ) )
            player thread count_out_of_bounds( self );
    }
}

count_out_of_bounds( trigger )
{
    self endon( "disconnect" );
    level endon( "game_ended" );
    self notify( "out_of_bounds" );
    self.out_of_bounds = 1;

    if ( !isdefined( self.out_of_bounds_time ) )
        self.out_of_bounds_time = 3;

    timer = self maps\mp\gametypes\_hud_util::createtimer( "objective", 1.4 );
    timer maps\mp\gametypes\_hud_util::setpoint( "CENTER", "CENTER", 0, -80 );
    timer settimer( self.out_of_bounds_time );

    while ( self.out_of_bounds_time > 0 && self istouching( trigger ) && maps\mp\_utility::isreallyalive( self ) )
    {
        wait( 0.05 );
        self.out_of_bounds_time = self.out_of_bounds_time - 0.05;
    }

    timer maps\mp\gametypes\_hud_util::destroyelem();
    self.out_of_bounds = undefined;

    if ( self.out_of_bounds_time > 0 )
    {
        self thread forget_out_of_bounds();
        return;
    }

    self.out_of_bounds_time = undefined;
    self maps\mp\_utility::_suicide();
}

forget_out_of_bounds()
{
    self endon( "disconnect" );
    self endon( "out_of_bounds" );
    wait( 3 );
    self.out_of_bounds_time = undefined;
}
)";

		constexpr auto spawn_functions = R"(
free_blocked_spawns()
{
    level.moved_spawns = [];
    wait( 0.05 );

    foreach ( points in level.spawnpointarray )
    {
        foreach ( point in points )
        {
            if ( !canspawn( point.origin + ( 0, 0, 1 ) ) )
                point move_to_free_place();
        }
    }
}

move_to_free_place()
{
    for ( away = 4; away <= 48; away += 4 )
    {
        for ( i = 0; i < 16; i++ )
        {
            place = self.origin + anglestoforward( ( 0, i * 22.5, 0 ) ) * away;
            ground = playerphysicstrace( place + ( 0, 0, 18 ), place - ( 0, 0, 18 ) );

            if ( ground[2] < place[2] - 17 || !canspawn( ground + ( 0, 0, 1 ) ) || !bullettracepassed( self.origin + ( 0, 0, 40 ), ground + ( 0, 0, 40 ), 0, undefined ) )
                continue;

            level.moved_spawns[level.moved_spawns.size] = self;
            self.origin = ground;
            self.sighttracepoint = ground + ( 0, 0, 50 );
            return;
        }
    }
}
)";

		constexpr auto water_functions = R"(
watch_water()
{
    level endon( "game_ended" );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.in_water ) && maps\mp\_utility::isreallyalive( player ) )
            player thread stay_in_water( self );
    }
}

stay_in_water( water )
{
    self endon( "disconnect" );
    self.in_water = 1;
    slow = 0;
    breath = 13;

    while ( maps\mp\_utility::isreallyalive( self ) && self istouching( water ) )
    {
        deep = ispointinvolume( self.origin + ( 0, 0, 32 ), water );

        if ( deep != slow )
        {
            slow = deep;
            self set_water_speed( slow );
        }

        if ( !ispointinvolume( self geteye(), water ) )
            breath = 13;
        else if ( breath > 0 )
            breath -= 0.1;
        else
        {
            breath = 1;
            self dodamage( 20, self.origin, undefined, undefined, "MOD_TRIGGER_HURT", "none", "none" );
        }

        wait( 0.1 );
    }

    self.in_water = undefined;

    if ( slow )
        self set_water_speed( 0 );
}

set_water_speed( slow )
{
    if ( slow )
        self.movespeedscaler = 0.7 * level.baseplayermovescale;
    else
        self.movespeedscaler = level.baseplayermovescale;

    self maps\mp\gametypes\_weapons::updatemovespeedscale();
}
)";

		constexpr auto waterfall_functions = R"(
watch_waterfall( sound )
{
    level endon( "game_ended" );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.in_waterfall ) && maps\mp\_utility::isreallyalive( player ) )
            player thread stand_in_waterfall( self, sound );
    }
}

stand_in_waterfall( waterfall, sound )
{
    self endon( "disconnect" );
    self.in_waterfall = 1;
    self setwatersheeting( 1 );

    if ( sound != "" )
        self playlocalsound( sound );

    while ( maps\mp\_utility::isreallyalive( self ) && self istouching( waterfall ) )
        wait( 0.05 );

    self.in_waterfall = undefined;
    self setwatersheeting( 1, 2 );
}
)";

		constexpr auto undertow_functions = R"(
watch_undertow()
{
    level endon( "game_ended" );
    parts = strtok( self.script_parameters, " " );
    force = ( float( parts[0] ), float( parts[1] ), float( parts[2] ) );

    for (;;)
    {
        self waittill( "trigger", player );

        if ( isplayer( player ) && !isdefined( player.undertow ) )
            player thread push_in_undertow( self, vectornormalize( force ), length( force ) );
    }
}

push_in_undertow( volume, direction, speed )
{
    self endon( "disconnect" );
    self.undertow = volume;

    while ( maps\mp\_utility::isreallyalive( self ) && self istouching( volume ) )
    {
        velocity = self getvelocity();
        missing = speed - vectordot( velocity, direction );

        if ( missing > 0 && ispointinvolume( self.origin, volume ) )
            self setvelocity( velocity + direction * min( missing, 2 * 0.05 * max( speed, 100 ) ) );

        wait( 0.05 );
    }

    self.undertow = undefined;
}
)";

		std::string make_switch(const std::string& name, const std::string& cases)
		{
			return std::format("\n{}()\n{{\n{}}}\n", name, cases.empty() ? "" : "    switch ( self.script_noteworthy )\n    {\n" + cases + "    }\n");
		}

		std::string make_threads(const std::string& targetname, const std::string& call)
		{
			return std::format("\n    foreach ( ent in getentarray( \"{}\", \"targetname\" ) )\n        ent thread {};\n", targetname, call);
		}

		std::string gsc_vector(const std::array<float, 3>& v)
		{
			return std::format("( {:.1f}, {:.1f}, {:.1f} )", v[0], v[1], v[2]);
		}

		float read_float(const std::string* text, const float fallback)
		{
			return text ? std::strtof(text->data(), nullptr) : fallback;
		}

		std::string make_line(const std::string& name, const std::array<float, 3>& start, const std::array<float, 3>& end, const float range)
		{
			const auto length = std::hypot(end[0] - start[0], end[1] - start[1], end[2] - start[2]);
			const auto count = std::max(1, static_cast<int>(std::ceil(length / std::max(range * 0.5f, 1.0f))));
			std::string body;
			for (auto i = 0; i < count; i++)
			{
				std::array<float, 3> point{};
				for (auto axis = 0; axis < 3; axis++)
				{
					point[axis] = std::lerp(start[axis], end[axis], (static_cast<float>(i) + 0.5f) / static_cast<float>(count));
				}

				body += std::format("    loop_sound( \"{}\", {} );\n", name, gsc_vector(point));
			}

			return body;
		}
	}

	std::string make_emitters(const map_source& source)
	{
		std::string body;
		std::map<std::pair<std::string, bool>, std::optional<sound::played_sound>> known;
		std::map<std::string, unsigned int> unknown;
		for (const auto& ent : mapents::read_source(source))
		{
			const auto* alias = ent.get("script_sound");
			const auto line = ent.is("script_label", "line_emitter") && ent.get("targetOrigin");
			const auto random = ent.is("script_label", "random");
			if (!alias || !ent.get("origin") || !ent.is("classname", "script_struct") || !(line || random || ent.is("script_label", "looper")))
			{
				const auto line_without_end = alias && ent.is("script_label", "line_emitter") && !ent.get("targetOrigin");
				const auto is_bump = ent.is("targetname", "audio_bump_trigger"); // watch_bump, sound::use reports a missing sound
				if (line_without_end)
				{
					ZONETOOL_INFO("sound \"%s\" at %s is a line without an end, BO3 has no place for it either", alias->data(), ent.get("origin") ? ent.get("origin")->data() : "");
				}
				else if (alias && !is_bump && !ent.is("script_label", "sound_rattle") && !ent.is("targetname", "audio_step_trigger"))
				{
					const auto* label = ent.get("script_label");
					const auto* trigger = ent.is("classname", "script_struct") ? nullptr : ent.get("targetname");
					unknown[trigger ? *trigger : label ? *label : ""]++;
				}

				continue;
			}

			if (ent.get("script_string") || ent.is("script_int", "0"))
			{
				ZONETOOL_WARNING("sound \"%s\" at %s waits for a script notify, it plays from the start", alias->data(), ent.get("origin")->data());
			}

			const auto [entry, inserted] = known.try_emplace({*alias, !random});
			if (inserted)
			{
				entry->second = sound::use(*alias, !random);
			}

			const auto& played = entry->second;
			if (!played)
			{
				continue;
			}

			const auto origin = mapents::read_vector(ent.get("origin"));
			if (line)
			{
				body += make_line(played->name, origin, mapents::read_vector(ent.get("targetOrigin")), played->range);
			}
			else if (played->loop)
			{
				body += std::format("    loop_sound( \"{}\", {} );\n", played->name, gsc_vector(origin));
			}
			else
			{
				const auto wait_min = std::max(0.05f, read_float(ent.get("script_wait_min"), 1.0f));
				const auto wait_max = std::max(wait_min + 0.05f, read_float(ent.get("script_wait_max"), 3.0f));
				body += std::format("    thread random_sound( \"{}\", {}, {:.2f}, {:.2f}, {:.0f} );\n", played->name, gsc_vector(origin), wait_min, wait_max,
					played->range);
			}
		}

		for (const auto& [label, count] : unknown)
		{
			ZONETOOL_WARNING("sound: %u entities \"%s\" are left out, no script of the converter plays them", count, label.data());
		}

		return body;
	}

	std::string make_sound_script(const std::string& emitters)
	{
		return "main()\n{\n" + emitters + "}\n" + emitter_functions;
	}

	std::string make(const std::string& map, const map_features& features, const std::vector<std::string>& sounds)
	{
		const auto& scenes = features.scenes;
		std::string script = "main()\n{\n";
		for (const auto& anim : scenes.anims)
		{
			script += std::format("    precachempanim( \"{}\" );\n", anim);
		}

		for (const auto& name : sounds)
		{
			script += std::format("    precachesound( \"{}\" );\n", name);
		}

		script += std::format("    maps\\createart\\{0}_art::main();\n    maps\\mp\\{0}_fx::main();\n    maps\\mp\\_load::main();\n", map);
		if (!features.compass.empty())
		{
			script += std::format("    maps\\mp\\_compass::setupminimap( \"{}\" );\n", features.compass);
		}

		if (!features.compass_range.empty())
		{
			script += std::format("    setdvar( \"compassmaxrange\", \"{}\" );\n", features.compass_range);
		}

		script += "    game[\"attackers\"] = \"allies\";\n    game[\"defenders\"] = \"axis\";\n";
		for (const auto& effect : scenes.effects)
		{
			script += std::format("    level._effect[\"{0}\"] = loadfx( \"{0}\" );\n", effect);
		}

		if (!features.emitters.empty())
		{
			script += std::format("    maps\\mp\\{}_sound::main();\n", map);
		}

		script += "    level thread free_blocked_spawns();\n"; // the hull of H1 is a box
		std::string functions = spawn_functions;
		if (!features.submodels.empty() || !scenes.anims.empty())
		{
			script += "    level.submodels = [];\n" + features.submodels;
			functions += submodels::functions();
		}

		if (!features.submodels.empty())
		{
			script += std::format("\n    foreach ( ent in getentarray( \"script_model\", \"classname\" ) )\n    {{\n        targetname = \"\";\n\n"
				"        if ( isdefined( ent.targetname ) )\n            targetname = ent.targetname;\n\n"
				"        if ( targetname != \"{}\" && targetname != \"{}\" )\n            ent show_submodels();\n    }}\n", mapents::scene_name,
				mapents::moving_scene_name);
		}

		if (!scenes.anims.empty())
		{
			script += make_threads(mapents::scene_name, "play_scene( 0 )") + make_threads(mapents::moving_scene_name, "play_scene( 1 )");
			functions += scene_functions + make_switch("play_scene_effects", scenes.effect_cases) + make_switch("play_scene_sounds", scenes.sound_cases);
		}

		if (features.destructibles)
		{
			script += std::format("    maps\\mp\\{}_destructibles::main();\n", map);
		}

		if (features.events)
		{
			script += std::format("    maps\\mp\\{}_events::main();\n", map);
		}

		if (features.rattles)
		{
			script += std::format("    maps\\mp\\{}_rattles::main();\n", map);
		}

		if (features.rotating_objects)
		{
			script += make_threads("rotating_object", "rotate_object()");
			functions += rotate_function;
		}

		if (!features.bumps.empty())
		{
			script += "\n    foreach ( ent in getentarray( \"audio_bump_trigger\", \"targetname\" ) )\n    {\n";
			for (const auto& bump : features.bumps)
			{
				script += std::format("        if ( isdefined( ent.script_sound ) && ent.script_sound == \"{}\" )\n            ent thread watch_bump( \"{}\" );\n",
					bump.trigger, bump.sound);
			}

			script += "    }\n";
			functions += bump_functions;
		}

		if (!features.steps.empty())
		{
			script += "\n    foreach ( ent in getentarray( \"audio_step_trigger\", \"targetname\" ) )\n    {\n";
			for (const auto& step : features.steps)
			{
				script += std::format("        if ( isdefined( ent.script_label ) && ent.script_label == \"{}\" )\n            ent thread watch_steps( \"{}\", \"{}\" );\n",
					step.label, step.own, step.other);
			}

			script += "    }\n";
			functions += step_functions;
		}

		if (features.out_of_bounds)
		{
			script += make_threads(mapents::out_of_bounds_name, "watch_out_of_bounds()");
			functions += out_of_bounds_functions;
		}

		if (features.water)
		{
			script += make_threads(mapents::water_name, "watch_water()");
			functions += water_functions;
		}

		if (features.undertow)
		{
			script += make_threads(mapents::undertow_name, "watch_undertow()");
			functions += undertow_functions;
		}

		if (features.waterfall)
		{
			script += make_threads(mapents::waterfall_name, std::format("watch_waterfall( \"{}\" )", *features.waterfall));
			functions += waterfall_functions;
		}

		return script + "}\n" + functions;
	}
}
