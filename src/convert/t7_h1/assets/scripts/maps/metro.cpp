#include <std_include.hpp>
#include "maps.hpp"
#include "../../effects.hpp"
#include "../../effects/createfx.hpp"
#include "../../mapents.hpp"
#include "../../mapents/entities.hpp"
#include "../../sound.hpp"
#include "../../xmodel.hpp"

#include <t7_iw7/map_common.hpp>

#include <numbers>

namespace zonetool::t7::converter::h1::scripts::map_module
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		constexpr auto functions = R"(
add_point( origin, yaw, seconds )
{
    point = spawnstruct();
    point.origin = origin;
    point.angles = ( 0, yaw, 0 );
    point.seconds = seconds;
    self.points[self.points.size] = point;
}

new_track( side, opposite, gate_angle )
{
    track = spawnstruct();
    track.points = [];
    track.dust = [];
    track.gates = [];
    track.gates[0] = get_gates( "metro_doors_inside_" + opposite );
    track.gates[1] = get_gates( "metro_doors_outside_" + opposite );
    track.end_gates = get_gates( "metro_doors_end_" + opposite );
    track.barriers = getentarray( "mp_metro_platform_edge_" + opposite, "targetname" );
    track.speakers = common_scripts\utility::getstructarray( "metro_train_track_vox_" + side, "targetname" );
    track.kill_trigger = getent( "train_killtrigger_" + side, "targetname" );
    track.gate_angle = gate_angle;
    return track;
}

get_gates( name )
{
    gates = getentarray( name, "targetname" );

    foreach ( gate in gates )
        gate.closed_angles = gate.angles;

    return gates;
}

play_on_first( ents, sound )
{
    if ( ents.size > 0 && level.train_sounds[sound] != "" )
        ents[0] playsound( level.train_sounds[sound] );
}

play_on_speakers( sound )
{
    if ( level.train_sounds[sound] == "" )
        return;

    foreach ( speaker in self.speakers )
        playsoundatpos( speaker.origin, level.train_sounds[sound] );
}

run_track( share )
{
    level endon( "game_ended" );
    level waittill( "prematch_over" );
    wait_for_share( share );
    self run_train();
}

wait_for_share( share )
{
    seconds = maps\mp\_utility::gettimelimit() * 60;

    for (;;)
    {
        wait( 0.5 );

        if ( seconds > 0 )
        {
            if ( maps\mp\gametypes\_gamelogic::gettimeremaining() / 1000 <= seconds * share )
                return;

            continue;
        }

        limit = maps\mp\_utility::getwatcheddvar( "scorelimit" );

        if ( !isdefined( limit ) || limit <= 0 )
            continue;

        foreach ( player in level.players )
        {
            score = player.score;

            if ( level.teambased )
                score = getteamscore( player.team );

            if ( isdefined( score ) && score >= limit * share )
                return;
        }
    }
}

run_train()
{
    self play_on_speakers( "approaching" );
    wait( 4 );

    foreach ( gates in self.gates )
    {
        if ( gates.size > 0 && level.train_sounds["alarm"] != "" )
            gates[0] playloopsound( level.train_sounds["alarm"] );
    }

    foreach ( barrier in self.barriers )
        barrier moveto( barrier.origin + ( 0, 0, 30 ), 2 );

    play_on_first( self.barriers, "wall_up" );
    wait( 5 );
    self thread kick_dust();

    for ( i = 0; i < 19; i++ )
        self thread run_car( i );

    wait( 5.4 );
    self play_on_speakers( "gap" );
    level thread turn_gates( self.end_gates, 1, 1, self.gate_angle * -1, 0 );
    play_on_first( self.end_gates, "gate_open" );
    wait( 1 );
    self turn_platform_gates( self.gate_angle, "gate_open" );
    wait( 10 );
    level thread turn_gates( self.end_gates, 1, 2, 0, 0 );
    play_on_first( self.end_gates, "gate_close" );
    wait( 6 );
    self turn_platform_gates( 0, "gate_close" );
    wait( 4 );
    self crush_players();

    foreach ( barrier in self.barriers )
        barrier moveto( barrier.origin - ( 0, 0, 30 ), 2 );

    play_on_first( self.barriers, "wall_down" );

    foreach ( gates in self.gates )
    {
        if ( gates.size > 0 )
            gates[0] stoploopsound();
    }
}

turn_platform_gates( angle, sound )
{
    foreach ( first, gates in self.gates )
    {
        level thread turn_gates( gates, 0.3, 2, angle, first );
        play_on_first( gates, sound );
    }
}

turn_gates( gates, pause, seconds, angle, first )
{
    for ( pass = 0; pass < 2; pass++ )
    {
        for ( i = ( first + pass ) % 2; i < gates.size; i += 2 )
        {
            gates[i] rotateto( gates[i].closed_angles + ( 0, angle, 0 ), seconds );
            wait( pause );
        }
    }
}

crush_players()
{
    if ( !isdefined( self.kill_trigger ) )
        return;

    foreach ( player in level.players )
    {
        if ( maps\mp\_utility::isreallyalive( player ) && player istouching( self.kill_trigger ) )
            player maps\mp\_utility::_suicide();
    }
}

run_car( index )
{
    car = spawn( "script_model", self.points[0].origin );
    car hide();
    model = level.train_car;
    turn = ( 0, 0, 0 );

    if ( index % 2 )
        model = level.train_divider;
    else if ( index == 0 || index == 18 )
        model = level.train_cab;

    if ( index == 18 )
        turn = ( 0, 180, 0 );

    car setmodel( model );
    car.angles = self.points[0].angles + turn;
    wait( 0.05 + index * 0.3 );

    if ( index % 2 == 0 && level.train_sounds["train"] != "" )
        car playloopsound( level.train_sounds["train"] );

    car thread hit_players();
    car thread show_car();

    for ( i = 1; i < self.points.size; i++ )
    {
        car moveto( self.points[i].origin, self.points[i].seconds );
        car rotateto( self.points[i].angles + turn, self.points[i].seconds );
        wait( self.points[i].seconds );
    }

    car notify( "gone" );
    car stoploopsound();
    wait( 0.05 );
    car delete();
}

show_car()
{
    self endon( "gone" );
    wait( 0.2 );
    self show();

    if ( !isdefined( level.train_mist ) )
        return;

    wait( 10 );
    playfxontag( level._effect[level.train_mist], self, "tag_origin" );
}

hit_players()
{
    self endon( "gone" );

    for (;;)
    {
        ahead = anglestoforward( self.angles );
        aside = anglestoright( self.angles );

        foreach ( player in level.players )
        {
            way = player.origin - self.origin;
            is_hit = abs( vectordot( way, ahead ) ) < level.train_size[0] && abs( vectordot( way, aside ) ) < level.train_size[1] && abs( way[2] ) < level.train_size[2];

            if ( is_hit && maps\mp\_utility::isreallyalive( player ) )
                player maps\mp\_utility::_suicide();
        }

        wait( 0.05 );
    }
}

kick_dust()
{
    wait( 7.5 );

    foreach ( id in self.dust )
    {
        level thread play_dust( id );
        wait( 1.25 );
    }
}

play_dust( id )
{
    common_scripts\_exploder::exploder( id );
    wait( 5.5 );
    common_scripts\_exploder::stop_exploder_proc( id );
    common_scripts\_exploder::deactivate_clientside_exploder( id );
}
)";

		struct track
		{
			const char* start;
			const char* side;
			const char* opposite;
			int gate_angle;
			float share; // of the time that is left
		};

		float get_yaw(const vec3& from, const vec3& to)
		{
			return std::atan2(to[1] - from[1], to[0] - from[0]) * 180.0f / std::numbers::pi_v<float>;
		}

		std::vector<const mapents::entity*> find_path(const std::vector<mapents::entity>& entities, const std::string& start)
		{
			std::vector<const mapents::entity*> path;
			for (const auto* name = &start; name && path.size() < entities.size();)
			{
				const auto node = std::ranges::find_if(entities, [&](const mapents::entity& ent)
				{
					const auto* classname = ent.get("classname");
					return ent.is("targetname", *name) && classname && classname->starts_with("info_vehicle_node");
				});
				if (node == entities.end())
				{
					break;
				}

				path.push_back(&*node);
				name = node->get("target");
			}

			return path;
		}

		std::string make_points(const std::vector<const mapents::entity*>& path)
		{
			constexpr auto units_per_mile_an_hour = 17.6f;
			std::string lines;
			auto yaw = 0.0f;
			for (std::size_t i = 0; i < path.size(); i++)
			{
				const auto origin = mapents::read_vector(path[i]->get("origin"));
				const auto last = i ? mapents::read_vector(path[i - 1]->get("origin")) : origin;
				const auto* speed = path[i ? i - 1 : 0]->get("speed");
				const auto velocity = std::max(speed ? std::strtof(speed->data(), nullptr) : 0.0f, 1.0f) * units_per_mile_an_hour;
				const auto next = i + 1 < path.size() ? get_yaw(origin, mapents::read_vector(path[i + 1]->get("origin"))) : yaw;
				yaw = i ? yaw + std::remainder(next - yaw, 360.0f) : next;
				const auto seconds = std::max(std::hypot(origin[0] - last[0], origin[1] - last[1], origin[2] - last[2]) / velocity, 0.05f);
				lines += std::format("    track add_point( ( {:.1f}, {:.1f}, {:.1f} ), {:.2f}, {:.3f} );\n", origin[0], origin[1], origin[2], yaw, seconds);
			}

			return lines;
		}

		const XModel* use_model(const char* variable, const char* source_name, output& result)
		{
			const auto* model = iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, source_name);
			const auto name = xmodel::use(model);
			if (name.empty())
			{
				throw std::runtime_error(std::format("\"{}\" is not converted", source_name));
			}

			result.models.push_back(name);
			result.start += std::format("    level.{} = \"{}\";\n", variable, name);
			return model;
		}

		std::string make_sounds()
		{
			static const std::vector<std::tuple<const char*, const char*, bool>> sounds
			{
				{"approaching", "vox_metr_metro_approaching", false},
				{"gap", "vox_metr_metro_gap", false},
				{"alarm", "amb_train_alarm", true},
				{"train", "amb_train_by", true},
				{"wall_up", "evt_wall_up", false},
				{"wall_down", "evt_wall_down", false},
				{"gate_open", "evt_gate_open", false},
				{"gate_close", "evt_gate_close", false},
			};
			std::string lines = "    level.train_sounds = [];\n";
			for (const auto& [key, alias, loop] : sounds)
			{
				const auto sound = sound::use(alias, loop);
				lines += std::format("    level.train_sounds[\"{}\"] = \"{}\";\n", key, sound ? sound->name : "");
			}

			return lines;
		}

		void add_track(const std::vector<mapents::entity>& entities, const std::map<std::string, unsigned int>& exploders, const track& track, output& result)
		{
			const auto path = find_path(entities, track.start);
			if (path.size() < 2)
			{
				throw std::runtime_error(std::format("\"{}\" has no path", track.start));
			}

			result.start += std::format("    track = new_track( \"{}\", \"{}\", {} );\n", track.side, track.opposite, track.gate_angle) + make_points(path);
			for (auto i = 1; i <= 3; i++)
			{
				if (const auto id = exploders.find(std::format("train_dust_kickup_{}_{}", i, track.side)); id != exploders.end())
				{
					result.start += std::format("    track.dust[track.dust.size] = {};\n", id->second);
				}
			}

			result.start += std::format("    track thread run_track( {} );\n", track.share);
		}

		output make(const map_source& source)
		{
			output result;
			try
			{
				use_model("train_cab", "p7_zur_metro_train_cab_module", result);
				use_model("train_divider", "p7_zur_metro_train_divider", result);
				const auto* car = use_model("train_car", "p7_zur_metro_train_car_module", result);
				result.start += std::format("    level.train_size = ( {:.0f}, {:.0f}, {:.0f} );\n", std::max(-car->mins[0], car->maxs[0]),
					std::max(-car->mins[1], car->maxs[1]), std::max(-car->mins[2], car->maxs[2])) + make_sounds();
				if (const auto mist = effects::use("water/fx_water_train_mist_kick_up_metro"); !mist.empty())
				{
					result.effects.insert(mist);
					result.start += std::format("    level.train_mist = \"{}\";\n", mist);
				}

				const auto entities = mapents::read_source(source);
				const auto exploders = effects::exploder_ids(effects::read_placements(source));
				add_track(entities, exploders, {"train_start_1", "right", "left", 90, 0.25f}, result);
				add_track(entities, exploders, {"train_start_2", "left", "right", -90, 0.75f}, result);
				result.functions = functions;
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("metro: the trains do not run: %s", e.what());
				return {};
			}

			return result;
		}
	}

	const map_module metro
	{
		.script = "scripts/mp/mp_metro.gsc",
		.replaced =
		{
			"mp_metro_train.gsc::init",
			"mp_metro.csc::_id_0272A236", // clock digits, no BO3 script starts them
		},
		.make = make,
	};
}
