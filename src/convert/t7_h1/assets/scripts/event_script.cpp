#include <std_include.hpp>
#include "event_script.hpp"
#include "map_events.hpp"
#include "../effects/createfx.hpp"
#include "../mapents/entities.hpp"
#include "../sound.hpp"

namespace zonetool::t7::converter::h1::scripts::event_script
{
	namespace
	{
		constexpr auto kill_functions = R"(
watch_kill_trigger( origin, radius, height )
{
    level endon( "game_ended" );
    trigger = spawn( "trigger_radius", origin, 0, radius, height );

    for (;;)
    {
        trigger waittill( "trigger", player );

        if ( isplayer( player ) && maps\mp\_utility::isreallyalive( player ) )
            player maps\mp\_utility::_suicide();
    }
}
)";

		constexpr auto out_of_bounds_functions = R"(
add_out_of_bounds( origin, radius, height )
{
    trigger = spawn( "trigger_radius", origin, 0, radius, height );
    trigger.targetname = out_of_bounds_name();
}
)";

		constexpr auto sound_functions = R"(
watch_sound_trigger( name, alias, seconds )
{
    trigger = getent( name, "targetname" );

    if ( !isdefined( trigger ) )
        return;

    for (;;)
    {
        trigger waittill( "trigger", player );

        if ( isplayer( player ) )
        {
            trigger playsound( alias );
            wait( seconds );
        }
    }
}
)";

		constexpr auto exploder_functions = R"(
start_exploder( id )
{
    wait( 0.05 );
    common_scripts\_exploder::exploder( id );
}
)";

		std::string make_trigger(const std::string_view call, const map_events::script_trigger& trigger)
		{
			return std::format("    {}( ( {:g}, {:g}, {:g} ), {:g}, {:g} );\n", call, trigger.origin[0], trigger.origin[1], trigger.origin[2], trigger.radius,
				trigger.height);
		}

		std::string make_sounds(const map_source& source, const std::vector<map_events::trigger_sound>& sounds)
		{
			std::string lines;
			const auto& entities = mapents::get_entities(source);
			for (const auto& sound : sounds)
			{
				const auto has_trigger = std::ranges::any_of(entities, [&](const mapents::entity& ent) { return ent.is("targetname", sound.targetname); });
				const auto name = has_trigger ? sound::use(sound.alias) : "";
				if (name.empty())
				{
					ZONETOOL_WARNING("map script: sound \"%s\" of trigger \"%s\" is left out", sound.alias.data(), sound.targetname.data());
					continue;
				}

				lines += std::format("    level thread watch_sound_trigger( \"{}\", \"{}\", {:g} );\n", sound.targetname, name, std::max(sound.wait, 0.05f));
			}

			return lines;
		}

		std::string make_exploders(const map_source& source, const std::set<std::string>& names)
		{
			std::string lines;
			const auto ids = names.empty() ? std::map<std::string, unsigned int>{} : effects::exploder_ids(effects::read_placements(source));
			for (const auto& name : names)
			{
				const auto id = ids.find(name);
				if (id != ids.end())
				{
					lines += std::format("    level thread start_exploder( {} );\n", id->second);
				}
			}

			return lines;
		}
	}

	std::string make(const map_source& source)
	{
		const auto& events = map_events::get(source);
		const auto& module = map_module::get(source);
		std::string start;
		std::string functions;
		for (const auto& name : module.models)
		{
			start += std::format("    precachemodel( \"{}\" );\n", name);
		}

		for (const auto& name : module.anims)
		{
			start += std::format("    precachempanim( \"{}\" );\n", name);
		}

		for (const auto& name : module.effects)
		{
			start += std::format("    level._effect[\"{0}\"] = loadfx( \"{0}\" );\n", name);
		}

		for (const auto& trigger : events.kill_triggers)
		{
			start += make_trigger("level thread watch_kill_trigger", trigger);
		}

		for (const auto& trigger : events.out_of_bounds)
		{
			start += make_trigger("add_out_of_bounds", trigger);
		}

		const auto sounds = make_sounds(source, events.sounds);
		const auto exploders = make_exploders(source, events.exploders);
		functions += events.kill_triggers.empty() ? "" : kill_functions;
		if (!events.out_of_bounds.empty())
		{
			functions += out_of_bounds_functions;
			functions += std::format("\nout_of_bounds_name()\n{{\n    return \"{}\";\n}}\n", mapents::out_of_bounds_name);
		}

		functions += sounds.empty() ? "" : sound_functions;
		functions += exploders.empty() ? "" : exploder_functions;
		start += sounds + exploders + module.start;
		return start.empty() ? "" : "main()\n{\n" + start + "}\n" + functions + module.functions;
	}
}
