#include <std_include.hpp>
#include "maps.hpp"
#include "../../effects.hpp"
#include "../../mapents.hpp"
#include "../../sound.hpp"
#include "../../xanim.hpp"
#include "../../xmodel.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/xanim.hpp>

namespace zonetool::t7::converter::h1::scripts::map_module
{
	namespace
	{
		constexpr auto functions = R"(
digit_model( name, digit )
{
    if ( digit == 0 )
        return name;

    return name + "_digit_" + digit;
}

count_population( tens, ones )
{
    tens_model = tens.model;
    ones_model = ones.model;
    shown = 0;

    for (;;)
    {
        count = level.walking_mannequins;

        if ( isdefined( level.players ) )
        {
            foreach ( player in level.players )
            {
                if ( maps\mp\_utility::isreallyalive( player ) )
                    count++;
            }
        }

        if ( count != shown && count < 100 )
        {
            tens setmodel( digit_model( tens_model, int( count / 10 ) ) );
            ones setmodel( digit_model( ones_model, count % 10 ) );
            shown = count;
        }

        wait( 0.05 );
    }
}

find_mannequins()
{
    mannequins = [];

    foreach ( ent in getentarray( "t7_destructible", "targetname" ) )
    {
        if ( issubstr( ent.model, "_mannequin_" ) )
            mannequins[mannequins.size] = ent;
    }

    return mannequins;
}

delete_mannequin()
{
    if ( isdefined( self.target ) )
    {
        clip = getent( self.target, "targetname" );

        if ( isdefined( clip ) )
            clip delete();
    }

    self delete();
}

is_left_out()
{
    if ( self.model == "p7_dest_ntx_mannequin_female_04_purple" )
        return 1;

    if ( level.gametype != "dom" && level.gametype != "dd" )
        return 0;

    return isdefined( self.target ) && ( self.target == "pf1160_auto1" || self.target == "pf1179_auto1" );
}

place_mannequins()
{
    left = [];

    foreach ( mannequin in find_mannequins() )
    {
        if ( mannequin is_left_out() )
            mannequin delete_mannequin();
        else
            left[left.size] = mannequin;
    }

    left = common_scripts\utility::array_randomize( left );

    for ( i = 28; i < left.size; i++ )
        left[i] delete_mannequin();

    level waittill( "prematch_over" );
    level.mannequin_time = gettime();
    level.mannequin_spots = [];

    foreach ( mannequin in find_mannequins() )
    {
        spot = spawnstruct();
        spot.origin = mannequin.origin;
        spot.angles = mannequin.angles;
        level.mannequin_spots[level.mannequin_spots.size] = spot;
    }
}

is_in_time()
{
    return isdefined( level.mannequin_time ) && gettime() < level.mannequin_time + getdvarint( "mannequin_timelimit", 120 ) * 1000;
}

lose_head( attacker )
{
    if ( !is_in_time() )
        return;

    level.lost_heads++;

    if ( level.lost_heads == getdvarint( "mannequin_headless_count", 28 ) )
        level thread start_mannequins( 0 );
}

lose_arm( attacker )
{
    if ( !is_in_time() )
        return;

    level.lost_arms++;

    if ( level.lost_arms == getdvarint( "mannequin_limbless_count", 56 ) )
        level thread start_mannequins( 1 );
}

start_mannequins( frozen_when_seen )
{
    level endon( "game_ended" );
    wait( 1 );

    if ( !getdvarint( "nuketown_mannequin", 1 ) || isdefined( level.mannequins_walk ) )
        return;

    level.mannequins_walk = 1;
    level thread play_mannequin_music();

    foreach ( mannequin in find_mannequins() )
        mannequin delete_mannequin();

    foreach ( spot in level.mannequin_spots )
    {
        spawn_mannequin( spot, frozen_when_seen );
        wait( 0.05 );
    }

    while ( level.players.size <= 12 )
    {
        if ( level.walking_mannequins < level.mannequin_spots.size )
            spawn_mannequin( common_scripts\utility::random( level.mannequin_spots ), frozen_when_seen );

        wait( 0.1 );
    }

    level notify( "stop_mannequins" );
}

add_gait( gait, anim_name, speed )
{
    entry = spawnstruct();
    entry.anim_name = anim_name;
    entry.speed = speed;

    if ( !isdefined( level.mannequin_gaits[gait] ) )
        level.mannequin_gaits[gait] = [];

    level.mannequin_gaits[gait][level.mannequin_gaits[gait].size] = entry;
}

add_action( action, anim_name, seconds )
{
    entry = spawnstruct();
    entry.anim_name = anim_name;
    entry.seconds = seconds;

    if ( !isdefined( level.mannequin_actions[action] ) )
        level.mannequin_actions[action] = [];

    level.mannequin_actions[action][level.mannequin_actions[action].size] = entry;
}

spawn_mannequin( spot, frozen_when_seen )
{
    ent = spawn( "script_model", spot.origin );
    ent.angles = spot.angles;
    ent setmodel( common_scripts\utility::random( level.mannequin_bodies ) );
    chance = randomint( 100 );
    gait = "sprint";

    if ( chance <= 35 )
        gait = "walk";
    else if ( chance <= 70 )
        gait = "run";

    ent.gait = common_scripts\utility::random( level.mannequin_gaits[gait] );
    ent.life = 100;
    ent.target_body = spawn( "script_model", spot.origin );
    ent.target_body.angles = spot.angles;
    ent.target_body setmodel( level.mannequin_target );
    ent.target_body hide();
    ent.target_body linkto( ent );
    ent.target_body setcandamage( 1 );
    level.walking_mannequins++;
    start_mannequin_effect( spot );
    ent thread take_damage();
    ent thread stop_with_the_rest();
    ent thread walk_to_players( frozen_when_seen );
}

take_damage()
{
    self endon( "stopped" );

    while ( self.life > 0 )
    {
        self.target_body waittill( "damage", amount, attacker );

        if ( isdefined( attacker ) && isplayer( attacker ) )
            attacker maps\mp\gametypes\_damagefeedback::updatedamagefeedback( "standard" );

        self.life -= amount;
    }

    self thread fall_down();
}

stop_with_the_rest()
{
    self endon( "stopped" );
    level common_scripts\utility::waittill_any( "stop_mannequins", "game_ended" );
    self thread fall_down();
}

fall_down()
{
    level.walking_mannequins--;
    self notify( "stopped" );
    self.target_body delete();
    self moveto( self.origin, 0.05 );
    death = common_scripts\utility::random( level.mannequin_actions["death"] );
    self scriptmodelclearanim();
    self scriptmodelplayanim( death.anim_name );
    wait( max( 0.05, death.seconds - 0.1 ) );
    self delete();
}

find_closest_player()
{
    closest = undefined;
    closest_distance = 0;

    foreach ( player in level.players )
    {
        if ( !maps\mp\_utility::isreallyalive( player ) || isdefined( player.ignoreme ) && player.ignoreme )
            continue;

        player_distance = distancesquared( player.origin, self.origin );

        if ( !isdefined( closest ) || player_distance < closest_distance )
        {
            closest = player;
            closest_distance = player_distance;
        }
    }

    return closest;
}

is_seen()
{
    foreach ( player in level.players )
    {
        if ( !maps\mp\_utility::isreallyalive( player ) )
            continue;

        eye = player geteye();
        middle = self.origin + ( 0, 0, 40 );

        if ( vectordot( anglestoforward( player getplayerangles() ), vectornormalize( middle - eye ) ) > 0.67 && sighttracepassed( eye, middle, 0, self.target_body ) )
            return 1;
    }

    return 0;
}

play_looped( anim_name )
{
    if ( isdefined( self.playing ) && self.playing == anim_name )
        return;

    self.playing = anim_name;
    self scriptmodelclearanim();
    self scriptmodelplayanim( anim_name );
}

walk_to_players( frozen_when_seen )
{
    self endon( "stopped" );
    self.is_frozen = 0;
    self play_looped( self.gait.anim_name );
    wait( randomfloatrange( 0.05, 0.15 ) );

    for (;;)
    {
        player = self find_closest_player();

        if ( !isdefined( player ) )
        {
            self play_looped( level.mannequin_actions["idle"][0].anim_name );
            wait( 0.5 );
            continue;
        }

        if ( frozen_when_seen )
        {
            frozen = self is_seen();

            if ( frozen != self.is_frozen )
                self scriptmodelpauseanim( frozen );

            self.is_frozen = frozen;

            if ( frozen )
            {
                wait( 0.1 );
                continue;
            }
        }

        if ( self is_near( player, 64 ) )
        {
            self hit_player( player );
            continue;
        }

        self play_looped( self.gait.anim_name );
        self step_to( self find_way( player ) );
    }
}

is_near( player, range )
{
    return distance2d( player.origin, self.origin ) < range && abs( player.origin[2] - self.origin[2] ) < 72;
}

hit_player( player )
{
    attack = common_scripts\utility::random( level.mannequin_actions["attack"] );
    self rotateto( ( 0, vectortoyaw( player.origin - self.origin ), 0 ), 0.1 );
    self play_looped( attack.anim_name );
    wait( level.mannequin_hit_time );

    if ( isdefined( player ) && maps\mp\_utility::isreallyalive( player ) && self is_near( player, 80 ) )
        player dodamage( 45, self.origin + ( 0, 0, 50 ), undefined, undefined, "MOD_UNKNOWN", "none", "none" );

    wait( attack.seconds - level.mannequin_hit_time );
}

find_way( player )
{
    if ( distancesquared( player.origin, self.origin ) < 65536 && abs( player.origin[2] - self.origin[2] ) < 24
        && bullettracepassed( self.origin + ( 0, 0, 30 ), player.origin + ( 0, 0, 30 ), 0, self.target_body ) )
        return player.origin;

    if ( !isdefined( self.way ) || gettime() > self.way_until )
    {
        self.way = getnodesonpath( self.origin, player.origin );
        self.way_until = gettime() + randomintrange( 1500, 2500 );
        self.way_index = 0;

        if ( isdefined( self.way ) && self.way.size > 1 && distancesquared( self.way[1].origin, self.origin ) < distancesquared( self.way[1].origin, self.way[0].origin ) )
            self.way_index = 1;
    }

    if ( !isdefined( self.way ) )
        return player.origin;

    while ( self.way_index < self.way.size && distance2d( self.way[self.way_index].origin, self.origin ) < 20 )
        self.way_index++;

    if ( self.way_index >= self.way.size )
        return player.origin;

    return self.way[self.way_index].origin;
}

step_to( goal )
{
    way = goal - self.origin;
    way_length = length( ( way[0], way[1], 0 ) );

    if ( way_length > 1 )
    {
        step = min( way_length, self.gait.speed * 0.1 ) / way_length;
        next = self.origin + ( way[0] * step, way[1] * step, 0 );
        floor_spot = physicstrace( next + ( 0, 0, 40 ), next - ( 0, 0, 80 ) );
        self moveto( floor_spot, 0.1 );
        self rotateto( ( 0, vectortoyaw( way ), 0 ), 0.1 );
    }

    wait( 0.1 );
}
)";

		const XAnimParts* find_anim(const std::string& name)
		{
			return iw7::find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, name.data());
		}

		float get_length(const XAnimParts* anim)
		{
			return static_cast<float>(anim->numframes) / anim->framerate;
		}

		float get_speed(const XAnimParts* anim)
		{
			const auto start = iw7::xanim::root_at(anim, 0.0f);
			const auto end = iw7::xanim::root_at(anim, static_cast<float>(anim->numframes));
			return std::hypot(end.origin[0] - start.origin[0], end.origin[1] - start.origin[1]) / get_length(anim);
		}

		float get_hit_time(const XAnimParts* anim)
		{
			for (const auto& note : std::span(anim->notify, anim->notifyCount))
			{
				for (const auto id : {note.type, note.param1, note.param2})
				{
					if (const auto* text = SL_ConvertToString(id); text && std::string_view(text) == "zombie_melee")
					{
						return note.time * get_length(anim);
					}
				}
			}

			throw std::runtime_error(std::format("\"{}\" has no hit note", anim->name));
		}

		void add_digits(const map_source& source, output& result)
		{
			auto complete = true;
			for (const auto* targetname : {"counter_tens", "counter_ones"})
			{
				const auto entities = mapents::read_source(source);
				const auto counter = std::ranges::find_if(entities, [&](const mapents::entity& ent) { return ent.is("targetname", targetname); });
				const auto* model = counter == entities.end() ? nullptr : counter->get("model");
				const auto digits = model ? xmodel::use_digits(iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, model->data())) : std::vector<std::string>{};
				complete = complete && !digits.empty();
				result.models.insert(result.models.end(), digits.begin(), digits.end());
			}

			if (!complete)
			{
				ZONETOOL_WARNING("nuketown: the population counter has no digits, it stays at 0");
				return;
			}

			result.start += R"(    level thread count_population( getent( "counter_tens", "targetname" ), getent( "counter_ones", "targetname" ) );
)";
		}

		void add_anims(output& result)
		{
			static const std::vector<std::pair<std::string, std::string>> gaits
			{
				{"walk", "ai_zombie_base_walk_ad_v1"},
				{"walk", "ai_zombie_base_walk_ad_v2"},
				{"run", "ai_zombie_base_run_ad_v1"},
				{"run", "ai_zombie_base_run_ad_v2"},
				{"sprint", "ai_zombie_base_sprint_ad_v1"},
				{"sprint", "ai_zombie_base_sprint_ad_v2"},
			};
			static const std::vector<std::pair<std::string, std::string>> actions
			{
				{"idle", "ai_zombie_base_idle_ad_v1"},
				{"attack", "ai_zombie_base_ad_attack_v1"},
				{"death", "ai_zombie_base_death_v1"},
				{"death", "ai_zombie_base_death_v2"},
			};

			for (const auto& [list, call] : {std::pair(&gaits, "add_gait"), std::pair(&actions, "add_action")})
			{
				for (const auto& [kind, source_name] : *list)
				{
					const auto* anim = find_anim(source_name);
					const auto name = xanim::use(anim, list == &gaits || kind == "idle");
					if (name.empty())
					{
						throw std::runtime_error("\"" + source_name + "\" is not converted");
					}

					result.anims.push_back(name);
					result.start += std::format("    {}( \"{}\", \"{}\", {:.3f} );\n", call, kind, name, list == &gaits ? get_speed(anim) : get_length(anim));
					if (kind == "attack")
					{
						result.start += std::format("    level.mannequin_hit_time = {:.3f};\n", get_hit_time(anim));
					}
				}
			}
		}

		std::string use_model(const char* source_name, output& result)
		{
			const auto name = xmodel::use(iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, source_name));
			if (name.empty())
			{
				throw std::runtime_error(std::format("\"{}\" is not converted", source_name));
			}

			result.models.push_back(name);
			return name;
		}

		std::string make_effect(output& result)
		{
			const auto effect = effects::use("dlc0/nuketown/fx_de_rez_man_spawn");
			if (effect.empty())
			{
				return "\nstart_mannequin_effect( spot )\n{\n}\n";
			}

			result.effects.insert(effect);
			return std::format("\nstart_mannequin_effect( spot )\n{{\n    playfx( level._effect[\"{}\"], spot.origin, anglestoforward( spot.angles ) );\n}}\n", effect);
		}

		std::string make_music()
		{
			const auto intro = sound::use("mus_mann_intro");
			const auto loop = sound::use("mus_mann_loop_0", true);
			std::string body = "\nplay_mannequin_music()\n{\n    level endon( \"game_ended\" );\n";
			if (!intro.empty())
			{
				body += std::format("\n    foreach ( player in level.players )\n        player playlocalsound( \"{}\" );\n", intro);
			}

			if (loop)
			{
				body += std::format("\n    ent = spawn( \"script_origin\", ( 0, 0, 0 ) );\n    ent playloopsound( \"{}\" );\n    level waittill( \"stop_mannequins\" );\n"
					"    ent stoploopsound();\n    wait( 0.05 );\n    ent delete();\n", loop->name);
			}

			return body + "}\n";
		}

		output make(const map_source& source)
		{
			output result;
			result.start = "    level.walking_mannequins = 0;\n    level.lost_heads = 0;\n    level.lost_arms = 0;\n";
			add_digits(source, result);
			result.start += "    level thread place_mannequins();\n";
			result.functions = functions;

			output walkers;
			try
			{
				walkers.start = std::format("    level.mannequin_bodies = [ \"{}\", \"{}\" ];\n", use_model("c_t7_mannequin_male_body1_fb", walkers),
					use_model("c_t7_mannequin_female_body1_fb", walkers));
				walkers.start += std::format("    level.mannequin_target = \"{}\";\n    level.mannequin_gaits = [];\n    level.mannequin_actions = [];\n",
					use_model("p7_dest_ntx_mannequin_male_01_black", walkers));
				add_anims(walkers);
				walkers.start += R"(    level.destructible_callbacks["headless"] = ::lose_head;
    level.destructible_callbacks["left_arm_upper"] = ::lose_arm;
    level.destructible_callbacks["right_arm_upper"] = ::lose_arm;
)";
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("nuketown: the mannequins never walk: %s", e.what());
				walkers = {};
			}

			result.functions += make_effect(result) + make_music();
			result.start += walkers.start;
			std::ranges::move(walkers.models, std::back_inserter(result.models));
			std::ranges::move(walkers.anims, std::back_inserter(result.anims));
			return result;
		}
	}

	const map_module nuketown_x
	{
		.script = "scripts/mp/mp_nuketown_x.gsc",
		.replaced =
		{
			"mp_nuketown_x.gsc::_id_8D1F7BC9", // population
			"mp_nuketown_x.csc::_id_A3FC1001",
			"mp_nuketown_x.gsc::nuked_mannequin_init",
			"mp_nuketown_x.gsc::mannequin_headless",
			"mp_nuketown_x.gsc::_id_0033CFA2",
			"mp_nuketown_x.gsc::_id_952DB647",
			"_nuketown_mannequin.gsc::spawnmannequin",
		},
		.make = make,
	};
}
