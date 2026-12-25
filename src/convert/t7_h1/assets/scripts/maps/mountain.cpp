#include <std_include.hpp>
#include "maps.hpp"
#include "../../mapents.hpp"
#include "../../sound.hpp"

namespace zonetool::t7::converter::h1::scripts::map_module
{
	namespace
	{
		constexpr auto functions = R"(
turn_to( angles, seconds, alias )
{
    self rotateto( angles, seconds, seconds * 0.3, seconds * 0.3 );

    if ( alias != "" )
        self playsound( alias );

    wait( seconds );
}

sway_cabin( sound_there, sound_back )
{
    base = self.angles[1];

    for (;;)
    {
        angle = randomfloatrange( 2, 5 );
        seconds = randomfloatrange( 2, 3 );
        self turn_to( ( angle * 0.5, angle * 0.6 + base, angle * 0.8 ), seconds, sound_there );
        self turn_to( ( angle * -0.5, angle * -0.6 + base, angle * -0.8 ), seconds, sound_back );
    }
}

sway_far_cabin()
{
    for (;;)
    {
        angle = randomfloatrange( 2, 5 );
        seconds = randomfloatrange( 1.7, 3.2 );
        roll = angle * randomfloatrange( 1.1, 2.3 );
        self turn_to( ( angle * 0.5, angle * 0.6, roll ), seconds, "" );
        self turn_to( ( angle * -0.5, angle * -0.6, roll * -1 ), seconds, "" );
    }
}

break_glass( origins )
{
    wait( 0.05 );

    foreach ( origin in origins )
    {
        radiusdamage( origin, 32, 101, 100 );
        wait( 0.05 );
    }
}
)";

		output make(const map_source& source)
		{
			output result;
			const auto& entities = mapents::read_source(source);
			const auto has = [&](const char* targetname)
			{
				const auto found = std::ranges::any_of(entities, [&](const mapents::entity& ent) { return ent.is("targetname", targetname) && ent.is("classname", "script_model"); });
				if (!found)
				{
					ZONETOOL_WARNING("mountain: the map has no \"%s\"", targetname);
				}

				return found;
			};

			if (has("gondola_cab"))
			{
				result.start += std::format("    getent( \"gondola_cab\", \"targetname\" ) thread sway_cabin( \"{}\", \"{}\" );\n", sound::use("amb_gondola_swing"),
					sound::use("amb_gondola_swing_back"));
			}

			if (has("gondola_vista"))
			{
				result.start += "    getent( \"gondola_vista\", \"targetname\" ) thread sway_far_cabin();\n";
			}

			std::string origins;
			for (const auto& ent : entities)
			{
				if (const auto* origin = ent.is("targetname", "glass_shatter_on_spawn") ? ent.get("origin") : nullptr)
				{
					float point[3]{};
					std::sscanf(origin->data(), "%f %f %f", &point[0], &point[1], &point[2]);
					origins += std::format("{}( {:g}, {:g}, {:g} )", origins.empty() ? "" : ", ", point[0], point[1], point[2]);
				}
			}

			if (!origins.empty())
			{
				result.start += "    level thread break_glass( [ " + origins + " ] );\n";
			}

			result.functions = functions;
			return result;
		}
	}

	const map_module mountain
	{
		.script = "scripts/mp/mp_mountain.gsc",
		.replaced =
		{
			"mp_mountain.gsc::gondola_sway",
			"mp_mountain.gsc::_id_823E2476", // far cabin
		},
		.make = make,
	};
}
