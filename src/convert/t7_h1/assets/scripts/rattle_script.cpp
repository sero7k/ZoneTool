#include <std_include.hpp>
#include "rattle_script.hpp"
#include "../effects.hpp"
#include "../mapents.hpp"
#include "../mapents/entities.hpp"
#include "../sound.hpp"

namespace zonetool::t7::converter::h1::scripts::rattle_script
{
	namespace
	{
		constexpr auto functions = R"(
watch_players()
{
    for (;;)
    {
        level waittill( "connected", player );
        player thread watch_weapon( "grenade_fire" );
        player thread watch_weapon( "missile_fire" );
    }
}

watch_weapon( event )
{
    self endon( "disconnect" );

    for (;;)
    {
        self waittill( event, shot, weapon );

        if ( isdefined( shot ) && isdefined( weapon ) )
            shot thread watch_explosion( get_radius( weapon ) );
    }
}

get_radius( weapon )
{
    if ( issubstr( weapon, "rpg" ) )
        return 300;

    if ( issubstr( weapon, "concussion" ) )
        return 512;

    if ( issubstr( weapon, "flash" ) )
        return 800;

    if ( issubstr( weapon, "smoke" ) )
        return 0;

    return 256;
}

watch_explosion( radius )
{
    self endon( "end_explode" );
    self waittill( "explode", origin );
    rattle( origin, radius );
}

rattle( origin, radius )
{
    foreach ( thing in level.rattle_effects )
    {
        if ( distancesquared( origin, thing.origin ) < radius * radius )
            playfx( level._effect[thing.effect], thing.origin, thing.forward, thing.up );
    }

    foreach ( thing in level.rattle_sounds )
    {
        if ( distancesquared( origin, thing.origin ) < radius * radius )
            playsoundatpos( thing.origin, thing.sound );
    }
}

add_effect( effect, origin, forward, up )
{
    thing = spawnstruct();
    thing.effect = effect;
    thing.origin = origin;
    thing.forward = forward;
    thing.up = up;
    level.rattle_effects[level.rattle_effects.size] = thing;
}

add_sound( sound, origin )
{
    thing = spawnstruct();
    thing.sound = sound;
    thing.origin = origin;
    level.rattle_sounds[level.rattle_sounds.size] = thing;
}
)";

		std::string write_vector(const std::array<float, 3>& v)
		{
			return std::format("( {:.3f}, {:.3f}, {:.3f} )", v[0], v[1], v[2]);
		}

		std::string make_effects(const clipMap_t* clip_map, std::set<std::string>& used)
		{
			std::string calls;
			auto silent = 0u;
			auto missing = 0u;
			for (auto list = 0; clip_map && list < 2; list++)
			{
				for (const auto& def : std::span(clip_map->dynEntDefList[list], clip_map->dynEntCount[list]))
				{
					silent += def.rattleSound ? 1 : 0;
					if (!def.rattleFx)
					{
						continue;
					}

					const auto effect = effects::use(def.rattleFx);
					if (effect.empty())
					{
						missing++;
						continue;
					}

					used.insert(effect);
					const auto& q = def.pose.quat;
					const std::array forward{1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[0] * q[1] + q[2] * q[3]), 2.0f * (q[0] * q[2] - q[1] * q[3])};
					const std::array up{2.0f * (q[0] * q[2] + q[1] * q[3]), 2.0f * (q[1] * q[2] - q[0] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1])};
					calls += std::format("    add_effect( \"{}\", {}, {}, {} );\n", effect,
						write_vector({def.pose.origin[0], def.pose.origin[1], def.pose.origin[2]}), write_vector(forward), write_vector(up));
				}
			}

			if (missing)
			{
				ZONETOOL_WARNING("rattles: %u effects are left out, they are not loaded", missing);
			}

			if (silent)
			{
				ZONETOOL_WARNING("rattles: %u dynents rattle without their sound, the zone has only its hash", silent);
			}

			return calls;
		}

		std::string make_sounds(const map_source& source)
		{
			std::string calls;
			for (const auto& ent : mapents::read_source(source))
			{
				const auto* alias = ent.get("script_sound");
				const auto* origin = ent.get("origin");
				if (!alias || !origin || !ent.is("script_label", "sound_rattle"))
				{
					continue;
				}

				if (const auto sound = sound::use(*alias); !sound.empty())
				{
					calls += std::format("    add_sound( \"{}\", {} );\n", sound, write_vector(mapents::read_vector(origin)));
				}
			}

			return calls;
		}
	}

	std::string make(const map_source& source)
	{
		std::set<std::string> used;
		const auto calls = make_effects(source.clip_map, used) + make_sounds(source);
		if (calls.empty())
		{
			return {};
		}

		std::string script = "main()\n{\n    level.rattle_effects = [];\n    level.rattle_sounds = [];\n    level.rattle = ::rattle;\n";
		for (const auto& effect : used)
		{
			script += std::format("    level._effect[\"{0}\"] = loadfx( \"{0}\" );\n", effect);
		}

		return script + calls + "    level thread watch_players();\n}\n" + functions;
	}
}
