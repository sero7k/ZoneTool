#include <std_include.hpp>

#include "../include.hpp"
#include "scriptfile.hpp"
#include "clipmap.hpp"
#include "map_art.hpp"
#include "material.hpp"
#include "particle_system.hpp"
#include "script_translator.hpp"
#include "sound.hpp"
#include "vision.hpp"
#include "xanim.hpp"

#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::scriptfile
{
	namespace
	{
		std::string fx_source;
		std::string createfx_source;
		std::string sound_source;
		bool has_map = false;
		std::optional<script_translator::translation> map_scripts;

		const script_translator::translation& translated_scripts()
		{
			if (!map_scripts)
			{
				map_scripts = script_translator::translate(filesystem::get_fastfile());
			}

			return *map_scripts;
		}

		std::string make_anim_effect_threads(const std::vector<std::string>& animations, std::string& dispatch)
		{
			std::string threads;
			auto thread_index = 0u;
			for (const auto& animation : animations)
			{
				const auto& entries = xanim::get_notetrack_fx(animation);
				if (entries.empty())
				{
					continue;
				}

				const auto thread = std::format("play_anim_fx_{}", thread_index++);
				dispatch += std::format("        if ( model.script_noteworthy == \"{}\" )\n            model thread {}();\n", animation, thread);

				std::unordered_map<std::string, std::string> variables;
				std::string loads;
				std::string loop_body;
				auto cursor = 0.0f;
				for (const auto& entry : entries)
				{
					const auto [variable, inserted] = variables.try_emplace(entry.fx, std::format("fx_{}", variables.size()));
					if (inserted)
					{
						loads += std::format("    {} = loadfx( \"{}\" );\n", variable->second, entry.fx);
					}

					if (const auto delta = entry.time - cursor; delta >= 0.05f)
					{
						loop_body += std::format("        wait( {:.3f} );\n", delta);
						cursor = entry.time;
					}

					loop_body += std::format("        playfxontag( {}, self, \"{}\" );\n", variable->second, entry.tag);
				}

				loop_body += std::format("        wait( {:.3f} );\n", std::max(entries.front().duration - cursor, 0.05f));
				threads += std::format("\n{}()\n{{\n    level endon( \"game_ended\" );\n{}    for ( ;; )\n    {{\n{}    }}\n}}\n", thread, loads, loop_body);
			}

			return threads;
		}

		std::string make_anim_script(const std::vector<std::string>& animations)
		{
			std::string dispatch;
			const auto threads = make_anim_effect_threads(animations, dispatch);
			return
				"\nplay_scriptable_anims()\n"
				"{\n"
				"    foreach ( model in getentarray( \"iw7_scriptable_anim\", \"targetname\" ) )\n"
				"    {\n"
				"        model scriptmodelplayanim( model.script_noteworthy );\n"
				"        if ( isdefined( model.script_sound ) )\n"
				"            model playloopsound( model.script_sound );\n"
				+ dispatch +
				"    }\n"
				"}\n"
				+ threads;
		}

		std::string make_out_of_bounds_script()
		{
			return
				"\nwatch_out_of_bounds()\n"
				"{\n"
				"    foreach ( trigger in level.outofboundstriggers )\n"
				"        trigger thread watch_out_of_bounds_trigger();\n"
				"}\n"
				"\nwatch_out_of_bounds_trigger()\n"
				"{\n"
				"    level endon( \"game_ended\" );\n"
				"    for ( ;; )\n"
				"    {\n"
				"        self waittill( \"trigger\", player );\n"
				"        if ( isplayer( player ) && !isdefined( player.out_of_bounds ) && maps\\mp\\_utility::isreallyalive( player ) )\n"
				"            player thread count_out_of_bounds( self );\n"
				"    }\n"
				"}\n"
				"\ncount_out_of_bounds( trigger )\n"
				"{\n"
				"    self endon( \"disconnect\" );\n"
				"    level endon( \"game_ended\" );\n"
				"    self notify( \"out_of_bounds\" );\n"
				"    self.out_of_bounds = 1;\n"
				"    if ( !isdefined( self.out_of_bounds_time ) )\n"
				"        self.out_of_bounds_time = 3;\n"
				"    timer = self maps\\mp\\gametypes\\_hud_util::createtimer( \"objective\", 1.4 );\n"
				"    timer maps\\mp\\gametypes\\_hud_util::setpoint( \"CENTER\", \"CENTER\", 0, -80 );\n"
				"    timer settimer( self.out_of_bounds_time );\n"
				"    while ( self.out_of_bounds_time > 0 && self istouching( trigger ) && maps\\mp\\_utility::isreallyalive( self ) )\n"
				"    {\n"
				"        wait 0.05;\n"
				"        self.out_of_bounds_time = self.out_of_bounds_time - 0.05;\n"
				"    }\n"
				"    timer maps\\mp\\gametypes\\_hud_util::destroyelem();\n"
				"    self.out_of_bounds = undefined;\n"
				"    if ( self.out_of_bounds_time > 0 )\n"
				"    {\n"
				"        self thread forget_out_of_bounds();\n"
				"        return;\n"
				"    }\n"
				"    self.out_of_bounds_time = undefined;\n"
				"    self maps\\mp\\_utility::_suicide();\n"
				"}\n"
				"\nforget_out_of_bounds()\n"
				"{\n"
				"    self endon( \"disconnect\" );\n"
				"    self endon( \"out_of_bounds\" );\n"
				"    wait 3;\n"
				"    self.out_of_bounds_time = undefined;\n"
				"}\n";
		}

		std::string make_default_main(const std::string& map)
		{
			std::string script = "\nmap_main()\n{\n    maps\\mp\\_load::main();\n";
			if (const auto compass = "compass_map_" + map; db_find_asset(ASSET_TYPE_MATERIAL, compass))
			{
				material::dump_used(compass);
				script += std::format("    maps\\mp\\_compass::setupminimap( \"{}\" );\n", compass);
			}

			return script + "    game[\"attackers\"] = \"allies\";\n    game[\"defenders\"] = \"axis\";\n}\n";
		}

		std::string make_map_script(const std::string& map, const std::string& source)
		{
			const auto animations = clipmap::scriptable_animations();
			std::string script = "main()\n{\n";
			for (const auto& animation : animations)
			{
				script += std::format("    precachempanim( \"{}\" );\n", animation);
			}

			script += std::format("    maps\\createart\\{}_art::main();\n    maps\\mp\\{}_fx::main();\n    map_main();\n", map, map);

			std::string functions;
			if (!animations.empty())
			{
				script += "    thread play_scriptable_anims();\n";
				functions += make_anim_script(animations);
			}

			if (translated_scripts().has_out_of_bounds)
			{
				script += "    thread watch_out_of_bounds();\n";
				functions += make_out_of_bounds_script();
			}

			return script + "}\n" + (source.empty() ? make_default_main(filesystem::get_fastfile()) : "\n" + source) + functions;
		}

		void dump_script(const std::string& name, const std::string& source)
		{
			write_file(name, source);
			add_csv_row("rawfile", name);
		}

		void dump_map_scripts(const std::string& map)
		{
			const auto map_script = std::format("maps/mp/{}.gsc", map);
			std::string map_source;
			for (const auto& script : translated_scripts().scripts)
			{
				if (script.name == map_script)
				{
					map_source = script.source;
					continue;
				}

				script_translator::check(script);
				dump_script(script.name, script.source);
			}

			const script_translator::translated_script main{map_script, make_map_script(map, map_source)};
			script_translator::check(main);
			dump_script(main.name, main.source);
		}

		std::string strip_line(std::string line)
		{
			if (line.ends_with('\r'))
			{
				line.pop_back();
			}

			return line;
		}

		std::string make_fx_script(const std::string& map, std::unordered_set<std::string>& effect_ids)
		{
			static const std::regex loadfx_line(R"re(\s*level\._effect\[\s*"([^"]+)"\s*\]\s*=\s*loadfx\(\s*"([^"]+?)(\.vfx)?"\s*\);\s*)re", std::regex::icase);

			std::string script = "main()\n{\n";
			for (const auto& line : utils::string::split(fx_source, '\n'))
			{
				std::smatch match;
				const auto text = strip_line(line);
				if (!std::regex_match(text, match, loadfx_line))
				{
					continue;
				}

				if (match[1].length() > 63 || match[2].length() > 63) // buffer of the client parser (0x14020A510)
				{
					ZONETOOL_WARNING("effect \"%s\" is left out, H1 reads at most 63 characters", match[2].str().data());
					continue;
				}

				if (!particle_system::dump_used(match[2].str()))
				{
					continue;
				}

				effect_ids.insert(match[1].str());
				script += std::format("\tlevel._effect[ \"{}\" ] = loadfx( \"{}\" );\n", match[1].str(), match[2].str());
			}

			if (effect_ids.size() > 256) // client effect table (0x14020A150)
			{
				ZONETOOL_WARNING("%zu map effects, H1 keeps the first 256", effect_ids.size());
			}

			return script + std::format("\n/#\n    if ( getdvar( \"clientSideEffects\" ) != \"1\" )\n        maps\\createfx\\{}_fx::main();\n#/\n}}\n", map);
		}

		std::pair<int, std::string> make_sound_entities()
		{
			static const std::regex create_line(R"re(\s*ent = (createLoopSound|createIntervalSound|createReactiveEnt)\(\s*\);\s*)re");
			static const std::regex alias_line(R"re(\s*ent\.v\[\s*"soundalias"\s*\] = "([^"]+)";\s*)re");

			std::string body;
			std::string block;
			std::string alias;
			auto count = 0;
			auto dropped = 0;
			const auto flush = [&]
			{
				if (block.empty())
				{
					return;
				}

				if (!alias.empty() && sound::dump_used(alias))
				{
					body += "\n" + block;
					count++;
				}
				else
				{
					dropped++;
				}

				block.clear();
				alias.clear();
			};

			for (const auto& line : utils::string::split(sound_source, '\n'))
			{
				const auto text = strip_line(line);
				std::smatch match;
				if (std::regex_match(text, create_line))
				{
					flush();
					block = text + "\n";
				}
				else if (!block.empty() && (text.find("ent.v[") != std::string::npos || text.find("set_origin_and_angles") != std::string::npos))
				{
					if (std::regex_match(text, match, alias_line))
					{
						alias = match[1].str();
					}

					block += text + "\n";
				}
				else
				{
					flush();
				}
			}

			flush();
			if (dropped)
			{
				ZONETOOL_WARNING("createfx: %d placed sounds use sound aliases that are not converted", dropped);
			}

			return {count, body};
		}

		std::string make_createfx_script(const std::unordered_set<std::string>& effect_ids)
		{
			static const std::regex create_line(R"re(\s*ent = (create\w+)\(\s*"([^"]+)"\s*\);\s*)re");

			std::string body;
			auto count = 0;
			auto dropped = 0;
			auto keep = false;
			for (const auto& line : utils::string::split(createfx_source, '\n'))
			{
				const auto text = strip_line(line);
				std::smatch match;
				if (std::regex_match(text, match, create_line))
				{
					keep = effect_ids.contains(match[2].str());
					keep ? count++ : dropped++;
					if (keep)
					{
						body += "\n";
					}
				}
				else if (text.find("ent = ") != std::string::npos || text == "}")
				{
					keep = false;
				}

				if (keep)
				{
					body += text + "\n";
				}
			}

			if (dropped)
			{
				ZONETOOL_WARNING("createfx: %d placed effects use effects that are not converted", dropped);
			}

			const auto [sound_count, sound_body] = make_sound_entities();
			return std::format("//_createfx generated. Do not touch!!\n#include common_scripts\\utility;\n#include common_scripts\\_createfx;\n\n\nmain()\n{{\n\t// CreateFX fx entities placed: {}{}\n\t// CreateFX sound entities placed: {}{}}}\n",
				count, body, sound_count, sound_body);
		}

		std::string read_effect_script(const std::string& rawfile_source, const std::string& path)
		{
			return rawfile_source.empty() ? script_translator::read(path) : rawfile_source;
		}
	}

	std::string read_rawfile(const RawFile* asset)
	{
		if (asset->compressedLen > 0)
		{
			return utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
		}

		return {asset->buffer, static_cast<std::size_t>(asset->len)};
	}

	void dump(ScriptFile* asset)
	{
		const auto map = filesystem::get_fastfile();
		if (asset->name != std::format("scripts/mp/maps/{}/{}", map, map) || !asset->buffer || !asset->bytecode)
		{
			return;
		}

		has_map = true;
	}

	std::set<std::string> script_models()
	{
		return has_map ? translated_scripts().models : std::set<std::string>{};
	}

	std::array<float, 3> get_sky_color_scale()
	{
		const auto vision = vision::map_vision();
		return {vision.sky_intensity * vision.sky_tint[0], vision.sky_intensity * vision.sky_tint[1], vision.sky_intensity * vision.sky_tint[2]};
	}

	sky_fog_params get_sky_fog()
	{
		const auto fog = vision::map_vision().fog;
		return
		{
			.enabled = fog.sky_intensity > 0.0f,
			.color = fog.color,
			.color_intensity = fog.color_intensity,
			.sun_enabled = fog.sun_color_intensity > 0.0f,
			.sun_color = fog.sun_color,
			.sun_color_intensity = fog.sun_color_intensity,
			.sun_dir = fog.sun_direction,
			.sun_begin_angle = fog.sun_begin_angle,
			.sun_end_angle = fog.sun_end_angle,
			.sky_intensity = fog.sky_intensity,
			.sky_min_angle = fog.sky_min_angle,
			.sky_max_angle = fog.sky_max_angle,
		};
	}

	void dump_rawfile(RawFile* asset)
	{
		const auto map = filesystem::get_fastfile();
		const std::string name = asset->name;
		if (name == std::format("scripts/mp/maps/{}/{}_fx.gsc", map, map))
		{
			fx_source = read_rawfile(asset);
		}
		else if (name == std::format("scripts/mp/maps/{}/gen/{}_fx.gsc", map, map))
		{
			createfx_source = read_rawfile(asset);
		}
		else if (name == std::format("scripts/mp/maps/{}/gen/{}_sound.gsc", map, map))
		{
			sound_source = read_rawfile(asset);
		}
		else if (name == map)
		{
			dump_script(get_map_name(), read_rawfile(asset));
		}
	}

	void finish()
	{
		if (has_map)
		{
			const auto map = filesystem::get_fastfile();
			const auto folder = std::format("scripts/mp/maps/{}/", map);
			const auto target_map = get_map_name();
			dump_map_scripts(target_map);
			fx_source = read_effect_script(fx_source, folder + map + "_fx");
			createfx_source = read_effect_script(createfx_source, folder + "gen/" + map + "_fx");
			if (std::ranges::contains(translated_scripts().scripts, std::format("maps/mp/{}_sound.gsc", target_map), &script_translator::translated_script::name))
			{
				sound_source.clear();
			}

			std::unordered_set<std::string> effect_ids;
			dump_script(std::format("maps/mp/{}_fx.gsc", target_map), make_fx_script(target_map, effect_ids));
			dump_script(std::format("maps/createfx/{}_fx.gsc", target_map), make_createfx_script(effect_ids));
			map_art::dump(translated_scripts().visions);
		}

		map_scripts.reset();
		fx_source.clear();
		createfx_source.clear();
		sound_source.clear();
		has_map = false;
	}
}
