#include <std_include.hpp>

#include "../include.hpp"
#include "scriptfile.hpp"
#include "clipmap.hpp"
#include "material.hpp"
#include "particle_system.hpp"
#include "sound.hpp"
#include "xanim.hpp"

#include <utils/compression.hpp>
#include <utils/string.hpp>

#include <xsk/gsc/engine/iw7.hpp>

namespace zonetool::iw7::converter::h1::scriptfile
{
	namespace
	{
		std::string map_source;
		std::string fx_source;
		std::string createfx_source;
		std::string sound_source;
		std::string sound_script;
		std::string vision_source;
		bool has_map = false;

		xsk::gsc::iw7::context& source_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::iw7::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::string decompile(const ScriptFile* asset)
		{
			auto& context = source_context();
			const auto stack = utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			const auto assembly = context.disassembler().disassemble(
				std::vector<std::uint8_t>{asset->bytecode, asset->bytecode + asset->bytecodeLen},
				std::vector<std::uint8_t>{stack.begin(), stack.end()});
			const auto tree = context.decompiler().decompile(*assembly);
			const auto source = context.printer().print(*tree);
			return {source.begin(), source.end()};
		}

		std::string read_rawfile(const RawFile* asset)
		{
			if (asset->compressedLen > 0)
			{
				return utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			}

			return {asset->buffer, static_cast<std::size_t>(asset->len)};
		}

		std::map<std::string, std::string> read_functions(const std::string& source)
		{
			static const std::regex header(R"re((\w+)\(.*\)\s*)re");
			std::map<std::string, std::string> result;
			std::string* function = nullptr;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, header))
				{
					function = &result[match[1].str()];
				}
				if (function)
				{
					*function += line + "\n";
				}
				if (line.starts_with('}'))
				{
					function = nullptr;
				}
			}

			return result;
		}

		void add_function(const std::map<std::string, std::string>& functions, const std::string& name, std::map<std::string, std::string>& result)
		{
			const auto function = functions.find(name);
			if (function == functions.end() || !result.emplace(name, function->second).second)
			{
				return;
			}

			static const std::regex call(R"re((\w+)\()re");
			for (std::sregex_iterator it(function->second.begin(), function->second.end(), call), end; it != end; ++it)
			{
				add_function(functions, (*it)[1].str(), result);
			}
		}

		std::vector<std::string> find_arguments(const std::string& source, const std::string& function)
		{
			const std::regex call(function + R"re(\(\s*"([^"]+)")re");
			std::vector<std::string> result;
			for (std::sregex_iterator it(source.begin(), source.end(), call), end; it != end; ++it)
			{
				result.push_back((*it)[1].str());
			}

			return result;
		}

		struct level_script
		{
			std::string precache;
			std::string calls;
			std::string functions;
		};

		// The moving entities of the maps that x64-zt converted to IW7.
		level_script make_level_script(const std::string& map)
		{
			level_script result;
			const auto functions = read_functions(map_source);
			std::map<std::string, std::string> used;
			if (functions.contains("play_fxanim"))
			{
				add_function(functions, "play_fxanim", used);
				result.calls += "    foreach ( ent in getentarray( \"t7_fxanim\", \"targetname\" ) )\n        ent thread play_fxanim( 0 );\n";
				result.calls += "    foreach ( ent in getentarray( \"t7_fxanim_moving\", \"targetname\" ) )\n        ent thread play_fxanim( 1 );\n";
			}
			if (functions.contains("rotate_object"))
			{
				add_function(functions, "rotate_object", used);
				result.calls += "    foreach ( ent in getentarray( \"rotating_object\", \"targetname\" ) )\n        ent thread rotate_object();\n";
			}

			if (!used.empty())
			{
				for (const auto& animation : find_arguments(map_source, "precachempanim"))
				{
					if (xanim::dump_used(animation))
					{
						result.precache += std::format("    precachempanim( \"{}\" );\n", animation);
					}
				}
				for (const auto& alias : find_arguments(map_source, "precachesound"))
				{
					sound::dump_used(alias);
				}

				static const std::regex load(R"re(level\._effect\[\s*"([^"]+)"\s*\]\s*=\s*loadfx\(\s*"([^"]+?)(\.vfx)?"\s*\);)re");
				for (std::sregex_iterator it(map_source.begin(), map_source.end(), load), end; it != end; ++it)
				{
					if (particle_system::dump_used((*it)[2].str()))
					{
						result.precache += std::format("    level._effect[\"{}\"] = loadfx( \"{}\" );\n", (*it)[1].str(), (*it)[2].str());
					}
				}
			}
			for (const auto& function : used | std::views::values)
			{
				result.functions += "\n" + function;
			}

			if (!sound_script.empty())
			{
				for (const auto* function : {"loop_sound", "random_sound"})
				{
					for (const auto& alias : find_arguments(sound_script, function))
					{
						sound::dump_used(alias);
					}
				}
				result.calls += std::format("    maps\\mp\\{}_sound::main();\n", map);
			}

			return result;
		}

		std::string make_map_script(const std::string& map)
		{
			static const std::regex game_line(R"re(\s*game\[\s*"(attackers|defenders)"\s*\] = "(\w+)";\s*)re");

			std::string teams;
			for (const auto& line : utils::string::split(map_source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, game_line))
				{
					teams += std::format("    game[\"{}\"] = \"{}\";\n", match[1].str(), match[2].str());
				}
			}

			if (teams.empty())
			{
				teams = "    game[\"attackers\"] = \"allies\";\n    game[\"defenders\"] = \"axis\";\n";
			}

			std::string ambience;
			if (const auto alias = sound::map_ambience(); alias && sound::dump_used(*alias))
			{
				ambience = std::format("    ambientplay( \"{}\" );\n", *alias);
			}

			std::string precache;
			const auto animations = clipmap::scriptable_animations();
			for (const auto& animation : animations)
			{
				precache += std::format("    precachempanim( \"{}\" );\n", animation);
			}

			std::string minimap;
			const auto compass = "compass_map_" + map;
			if (db_find_asset(ASSET_TYPE_MATERIAL, compass))
			{
				material::dump_used(compass);
				minimap = std::format("    maps\\mp\\_compass::setupminimap( \"{}\" );\n", compass);
			}

			const auto animate = animations.empty() ? ""s : "    thread play_scriptable_anims();\n"s;
			const auto has_vista_cars = map_source.find("vista_car") != std::string::npos;
			const auto drive_cars = has_vista_cars ? "    thread setup_vista_driving_cars();\n"s : ""s;
			const auto level = make_level_script(map);
			auto script = std::format("main()\n{{\n{}{}    maps\\createart\\{}_art::main();\n    maps\\mp\\{}_fx::main();\n    maps\\mp\\_load::main();\n{}{}{}{}{}{}}}\n",
				precache, level.precache, map, map, minimap, ambience, animate, drive_cars, level.calls, teams);
			script += level.functions;

			if (!animations.empty())
			{
				std::string dispatch;
				std::string fx_threads;
				auto thread_index = 0u;
				for (const auto& animation : animations)
				{
					const auto& entries = xanim::get_notetrack_fx(animation);
					if (entries.empty())
					{
						continue;
					}

					const auto fn_name = std::format("play_anim_fx_{}", thread_index++);
					dispatch += std::format("        if ( model.script_noteworthy == \"{}\" )\n            model thread {}();\n", animation, fn_name);

					std::unordered_map<std::string, std::string> fx_vars;
					std::string loads;
					std::string loop_body;
					auto cursor = 0.0f;
					for (const auto& entry : entries)
					{
						auto [it, inserted] = fx_vars.try_emplace(entry.fx, std::format("fx_{}", fx_vars.size()));
						if (inserted)
						{
							loads += std::format("    {} = loadfx( \"{}\" );\n", it->second, entry.fx);
						}

						if (const auto delta = entry.time - cursor; delta >= 0.05f)
						{
							loop_body += std::format("        wait( {:.3f} );\n", delta);
							cursor = entry.time;
						}

						loop_body += std::format("        playfxontag( {}, self, \"{}\" );\n", it->second, entry.tag);
					}

					const auto tail = std::max(entries.front().duration - cursor, 0.05f);
					loop_body += std::format("        wait( {:.3f} );\n", tail);
					fx_threads += std::format("\n{}()\n{{\n    level endon( \"game_ended\" );\n{}    for ( ;; )\n    {{\n{}    }}\n}}\n", fn_name, loads, loop_body);
				}

				script +=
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
					+ fx_threads;
			}

			if (has_vista_cars)
			{
				script +=
					"\nsetup_vista_driving_cars()\n"
					"{\n"
					"    foreach ( car in getentarray( \"vista_car\", \"targetname\" ) )\n"
					"        car thread vista_car_drive();\n"
					"}\n"
					"\nvista_car_drive()\n"
					"{\n"
					"    level endon( \"game_ended\" );\n"
					"    if ( !isdefined( self.target ) )\n"
					"        return;\n"
					"    node = common_scripts\\utility::getstruct( self.target, \"targetname\" );\n"
					"    while ( isdefined( node ) )\n"
					"    {\n"
					"        dist = distance( self.origin, node.origin );\n"
					"        if ( dist > 1 )\n"
					"        {\n"
					"            self.angles = vectortoangles( node.origin - self.origin );\n"
					"            self moveto( node.origin, dist / 800 );\n"
					"            self waittill( \"movedone\" );\n"
					"        }\n"
					"        if ( isdefined( node.target ) )\n"
					"            node = common_scripts\\utility::getstruct( node.target, \"targetname\" );\n"
					"        else\n"
					"            break;\n"
					"    }\n"
					"}\n";
			}

			return script;
		}

		constexpr std::pair<std::string_view, std::string_view> stock_lightset_rows[]
		{
			{"sunenable", "1"},
			{"sunshadowscale", "1"},
			{"sunshadowscale_time", "1"},
			{"spotlimit", "4"},
			{"qualityspotshadow", "1"},
			{"usedsuncascadecount", "3"},
			{"sunsamplesizenear", "0.25"},
			{"sunsamplesizenear_time", "0"},
			{"sunfilterradius", "0.2"},
			{"sunfilterradius_time", "0"},
			{"spotfilterradius", "1.5"},
			{"spotfilterradius_time", "0"},
			{"specularcolorscale", "1"},
			{"specularcolorscale_time", "0"},
			{"diffusecolorscale", "1"},
			{"diffusecolorscale_time", "0"},
			{"veil", "1"},
			{"veilstrength", "0.05"},
			{"veilstrength_time", "0"},
			{"veilbackgroundstrength", "0.665"},
			{"veilbackgroundstrength_time", "0"},
			{"tonemap", "2"},
			{"tonemapauto", "1"},
			{"tonemapblend", "1"},
			{"tonemaplockautoexposureadjust", "0"},
			{"tonemapautoexposureadjust", "0"},
			{"tonemapautoexposureadjust_time", "0"},
			{"tonemapexposure", "-10"},
			{"tonemapexposure_time", "0"},
			{"tonemapexposureadjust", "0"},
			{"tonemapexposureadjust_time", "0"},
			{"tonemapmaxexposure", "-10"},
			{"tonemapmaxexposure_time", "0"},
			{"tonemapadaptspeed", "0.02"},
			{"tonemapadaptspeed_time", "0"},
			{"tonemapdarkev", "5.66"},
			{"tonemapdarkev_time", "0"},
			{"tonemapmidev", "11.62"},
			{"tonemapmidev_time", "0"},
			{"tonemaplightev", "15.08"},
			{"tonemaplightev_time", "0"},
			{"tonemapdarkexposureadjust", "-2.7"},
			{"tonemapdarkexposureadjust_time", "0"},
			{"tonemapmidexposureadjust", "-0.21"},
			{"tonemapmidexposureadjust_time", "0"},
			{"tonemaplightexposureadjust", "1.47"},
			{"tonemaplightexposureadjust_time", "0"},
			{"tonemapminexposureadjust", "-3.17"},
			{"tonemapminexposureadjust_time", "0"},
			{"tonemapmaxexposureadjust", "2.3"},
			{"tonemapmaxexposureadjust_time", "0"},
			{"tonemapwhite", "512"},
			{"tonemapwhite_time", "0"},
			{"tonemapshoulder", "0.96"},
			{"tonemapshoulder_time", "0"},
			{"tonemapcrossover", "3"},
			{"tonemapcrossover_time", "0"},
			{"tonemaptoe", "0.3"},
			{"tonemaptoe_time", "0"},
			{"tonemapblack", "0.01"},
			{"tonemapblack_time", "0"},
			{"aodiminish", "1"},
			{"aodiminish_time", "0"},
			{"ssaostrength", "0.45"},
			{"ssaostrength_time", "0"},
			{"ssaopower", "12"},
			{"ssaopower_time", "0"},
			{"ssaominstrengthdepth", "25"},
			{"ssaominstrengthdepth_time", "0"},
			{"ssaomaxstrengthdepth", "40"},
			{"ssaomaxstrengthdepth_time", "0"},
			{"hemiaostrength", "0.5"},
			{"hemiaostrength_time", "0"},
			{"hemiaopower", "1"},
			{"hemiaopower_time", "0"},
			{"hemiaorejectionfalloff", "0.5"},
			{"hemiaorejectionfalloff_time", "0"},
			{"mdao", "1"},
			{"mdaooccluderculldistance", "1000"},
			{"mdaooccluderculldistance_time", "0"},
			{"mdaooccluderfadeoutstartdistance", "900"},
			{"mdaooccluderfadeoutstartdistance_time", "0"},
			{"mdaocapsulestrength", "1"},
			{"mdaocapsulestrength_time", "0"},
			{"mdaovolumestrength", "1"},
			{"mdaovolumestrength_time", "0"},
			{"ssaowidth", "36"},
			{"ssaowidth_time", "0"},
			{"ssaogapfalloff", "0.25"},
			{"ssaogapfalloff_time", "0"},
			{"ssaogradientfalloff", "0.05"},
			{"ssaogradientfalloff_time", "0"},
			{"tessellationfactor", "60"},
			{"tessellationfactor_time", "0"},
			{"tessellationcutoffdistance", "960"},
			{"tessellationcutoffdistance_time", "0"},
			{"tessellationcutofffalloff", "320"},
			{"tessellationcutofffalloff_time", "0"},
			{"ssaomode", "1"},
			{"ssaofadedepth", "2500"},
			{"ssaofadedepth_time", "0"},
			{"ssaorejectdepth", "2500"},
			{"ssaorejectdepth_time", "0"},
		};

		std::unordered_map<std::string, std::string> parse_vision(const std::string& source)
		{
			static const std::regex key_line(R"re(\s*(\w+)\s+"([^"]*)"\s*)re");

			std::unordered_map<std::string, std::string> values;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, key_line))
				{
					values[match[1].str()] = match[2].str();
				}
			}

			return values;
		}

		std::string vision_value(const std::unordered_map<std::string, std::string>& values, const std::string& key, const std::string& fallback)
		{
			const auto value = values.find(key);
			return value != values.end() && !value->second.empty() ? value->second : fallback;
		}

		std::array<std::string, 3> vision_vector(const std::unordered_map<std::string, std::string>& values, const std::string& key, const std::string& fallback)
		{
			auto parts = utils::string::split(vision_value(values, key, fallback), ' ');
			std::erase(parts, "");
			if (parts.size() != 3)
			{
				parts = utils::string::split(fallback, ' ');
			}

			return {parts[0], parts[1], parts[2]};
		}

		std::string make_vision()
		{
			return
				"r_glow \"0\"\n"
				"r_glowRadius0 \"0\"\n"
				"r_glowBloomPinch \"0\"\n"
				"r_glowBloomCutoff \"0\"\n"
				"r_glowBloomDesaturation \"0\"\n"
				"r_glowBloomIntensity0 \"0\"\n"
				"r_glowUseAltCutoff \"0\"\n"
				"r_filmEnable \"0\"\n"
				"r_filmContrast \"1\"\n"
				"r_filmBrightness \"0\"\n"
				"r_filmDesaturation \"0\"\n"
				"r_filmDesaturationDark \"0\"\n"
				"r_filmInvert \"0\"\n"
				"r_filmLightTint \"1 1 1\"\n"
				"r_filmMediumTint \"1 1 1\"\n"
				"r_filmDarkTint \"1 1 1\"\n"
				"r_volumeLightScatter \"0\"\n"
				"r_unlitSurfaceHDRScalar \"1\"\n"
				"r_chromaticAberrationMode \"0\"\n";
		}

		bool has_own_exposure()
		{
			const auto values = parse_vision(vision_source);
			return vision_value(values, "tonemapAuto", "1") == "0" || vision_value(values, "tonemapAutoExposureAdjustCurve", "0") == "1";
		}

		void dump_clut(const std::string& map)
		{
			const auto image_name = vision_value(parse_vision(vision_source), "clut0Image", "");
			const auto image = image_name.empty() ? nullptr : static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image_name));
			if (!image)
			{
				return;
			}

			zonetool::h1::Clut clut{};
			clut.width = image->width;
			clut.height = image->height;
			clut.depth = image->depth;
			clut.pixels = image->pixelData;
			if (clut.width != 32 || clut.height != 32 || clut.depth != 32 || image->imageFormat != DXGI_FORMAT_R8G8B8A8_UNORM
				|| !clut.pixels || image->dataLen1 < 4 * 32 * 32 * 32)
			{
				ZONETOOL_WARNING("clut \"%s\" is not a 32x32x32 RGBA8 image, it is not converted", image_name.data());
				return;
			}

			const auto name = std::format("clut_{}", map); // sub_1400525A0
			clut.name = name.data();
			zonetool::h1::dump_clut_ass(&clut);
			add_csv_row("clut", name);
		}

		std::string make_lightsets(const std::string& map)
		{
			const std::unordered_map<std::string, std::string> iw7_keys =
			{
				{"tonemap", "tonemapmode"},
				{"tonemapwhite", "tonemapwhitepoint"},
				{"tonemapblack", "tonemapblackpoint"},
				{"sunsamplesizenear", "sunshadowsamplesizenear"},
				{"mdaooccluderculldistance", "r_mdaoculldistance"},
				{"mdaooccluderfadeoutstartdistance", "r_mdaofadeoutdistance"},
			};

			std::unordered_map<std::string, std::string> values;
			for (const auto& [key, value] : parse_vision(vision_source))
			{
				values[utils::string::to_lower(key)] = value;
			}

			const auto own_exposure = has_own_exposure();
			auto csv = std::format("name,{}\n", map);
			for (const auto& [row, stock_value] : stock_lightset_rows)
			{
				if (!own_exposure && (row == "tonemapexposure" || row == "tonemapmaxexposure" || row == "tonemapexposureadjust" || row == "tonemapcrossover"
					|| row == "tonemapdarkev" || row == "tonemapmidev" || row == "tonemaplightev"
					|| row == "tonemapdarkexposureadjust" || row == "tonemapmidexposureadjust" || row == "tonemaplightexposureadjust"
					|| row == "tonemapminexposureadjust" || row == "tonemapmaxexposureadjust" || row == "tonemapwhite"))
				{
					csv += std::format("{},{}\n", row, stock_value);
					continue;
				}

				const auto key = iw7_keys.find(std::string(row));
				auto value = vision_value(values, key == iw7_keys.end() ? std::string(row) : key->second, std::string(stock_value));
				if (row == "veilstrength")
				{
					const auto parsed = std::strtof(value.data(), nullptr);
					if (parsed > 0.08f)
					{
						value = std::string(stock_value);
					}
				}

				csv += std::format("{},{}\n", row, value);
			}

			return csv;
		}

		// H1 fogs blended surfaces only with the atmospheric fog (0x140629CE0)
		std::string make_atmospheric_fog(const std::array<std::string, 3>& color, const float hdr_color, const std::string& start_dist, const float halfway_dist,
			const float max_opacity, const std::array<float, 3>& sun_dir)
		{
			const auto isotropic_phase_ev = std::log2(4.0f * std::numbers::pi_v<float>);
			const auto haze = std::format("( {}, {}, {} )", color[0], color[1], color[2]);

			std::string out;
			out += std::format("\tent.atmosFogEnabled = {};\n", max_opacity > 0.0f ? 1 : 0);
			out += std::format("\tent.atmosFogSunFogColor = {};\n", haze);
			out += std::format("\tent.atmosFogHazeColor = {};\n", haze);
			out += "\tent.atmosFogHazeStrength = 1;\n";
			out += "\tent.atmosFogHazeSpread = 0.5;\n";
			out += std::format("\tent.atmosFogExtinctionStrength = {};\n", max_opacity);
			out += std::format("\tent.atmosFogInScatterStrength = {};\n", hdr_color + isotropic_phase_ev);
			out += std::format("\tent.atmosFogHalfPlaneDistance = {};\n", halfway_dist * max_opacity);
			out += std::format("\tent.atmosFogStartDistance = {};\n", start_dist);
			out += "\tent.atmosFogDistanceScale = 1;\n";
			out += "\tent.atmosFogSkyDistance = 1;\n";
			out += "\tent.atmosFogSkyAngularFalloffEnabled = 0;\n";
			out += "\tent.atmosFogSkyFalloffStartAngle = 0;\n";
			out += "\tent.atmosFogSkyFalloffAngleRange = 90;\n";
			out += std::format("\tent.atmosFogSunDirection = ( {}, {}, {} );\n", sun_dir[0], sun_dir[1], sun_dir[2]);
			out += "\tent.atmosFogHeightFogEnabled = 0;\n";
			out += "\tent.atmosFogHeightFogBaseHeight = 0;\n";
			out += "\tent.atmosFogHeightFogHalfPlaneDistance = 1000;\n";
			return out;
		}

		std::string make_fog_script(const std::string& map)
		{
			const auto values = parse_vision(vision_source);
			const auto color = vision_vector(values, "fogColor", "1 1 1");
			const auto sun_color = vision_vector(values, "fogSunColor", "1 1 1");
			const auto sun_dir = vision_vector(values, "fogSunDir", "1 0 0");

			const auto intensity_to_ev = [](const float intensity)
			{
				return 2.84f + std::log2(1000.0f * std::max(intensity, 0.001f));
			};
			const auto raw_color = std::strtof(vision_value(values, "fogColorIntensity", "1").data(), nullptr);
			const auto raw_sun = std::strtof(vision_value(values, "fogSunColorIntensity", "1").data(), nullptr);
			const auto sun_enabled = values.contains("fogSunDensity") && values.contains("fogSunColor") && raw_sun > 0.0f;
			const auto hdr_color = intensity_to_ev(raw_color);
			const auto hdr_sun = intensity_to_ev(raw_sun);

			const auto sun_dir_x = std::strtof(sun_dir[0].data(), nullptr);
			const auto sun_dir_y = std::strtof(sun_dir[1].data(), nullptr);
			const auto sun_dir_z = std::fabs(std::strtof(sun_dir[2].data(), nullptr));
			const auto start_dist = vision_value(values, "fogStartDist", "0");
			const auto halfway_dist = std::strtof(vision_value(values, "fogDensity", "10000").data(), nullptr);
			const auto max_opacity = std::strtof(vision_value(values, "fogMaxOpacity", "1").data(), nullptr);

			auto emit_fog_entry = [&](const std::string_view vision_name)
			{
				std::string out;
				out += std::format("\tent = maps\\mp\\_art::create_vision_set_fog( \"{}\" );\n", vision_name);
				out += std::format("\tent.startDist = {};\n", start_dist);
				out += std::format("\tent.halfwayDist = {};\n", halfway_dist);
				out += std::format("\tent.red = {};\n\tent.green = {};\n\tent.blue = {};\n", color[0], color[1], color[2]);
				out += std::format("\tent.HDRColorIntensity = {};\n", hdr_color);
				out += std::format("\tent.maxOpacity = {};\n", max_opacity);
				out += "\tent.transitionTime = 0;\n";
				out += std::format("\tent.sunFogEnabled = {};\n", sun_enabled ? 1 : 0);
				out += std::format("\tent.sunRed = {};\n\tent.sunGreen = {};\n\tent.sunBlue = {};\n", sun_color[0], sun_color[1], sun_color[2]);
				out += std::format("\tent.HDRSunColorIntensity = {};\n", hdr_sun);
				out += std::format("\tent.sunDir = ( {}, {}, {} );\n", sun_dir_x, sun_dir_y, sun_dir_z);
				out += std::format("\tent.sunBeginFadeAngle = {};\n", vision_value(values, "fogSunBeginFadeAngle", "0"));
				out += std::format("\tent.sunEndFadeAngle = {};\n", vision_value(values, "fogSunEndFadeAngle", "180"));
				out += "\tent.normalFogScale = 1;\n";
				out += "\tent.skyFogIntensity = 0;\n";
				out += "\tent.skyFogMinAngle = 0;\n";
				out += "\tent.skyFogMaxAngle = 0;\n";
				out += make_atmospheric_fog(color, hdr_color, start_dist, halfway_dist, max_opacity, {sun_dir_x, sun_dir_y, sun_dir_z});
				return out;
			};

			std::string script = "main()\n{\n";
			script += emit_fog_entry(map);
			script += "\n";
			script += emit_fog_entry("");
			return script + "}\n";
		}

		std::string make_art_script(const std::string& map)
		{
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{0}_fog_hdr::main();\n    visionsetnaked( \"{0}\", 0 );\n}}\n", map);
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

				if (!particle_system::dump_used(match[2].str()))
				{
					continue;
				}

				effect_ids.insert(match[1].str());
				script += std::format("\tlevel._effect[ \"{}\" ] = loadfx( \"{}\" );\n", match[1].str(), match[2].str());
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

		void dump_script(const std::string& name, const std::string& source)
		{
			write_file(name, source);
			add_csv_row("rawfile", name);
		}
	}

	void dump(ScriptFile* asset)
	{
		const auto map = filesystem::get_fastfile();
		const auto is_map = asset->name == std::format("scripts/mp/maps/{}/{}", map, map);
		const auto is_sound = asset->name == std::format("scripts/mp/maps/{}/gen/{}_sound", map, map);
		if ((!is_map && !is_sound) || !asset->buffer || !asset->bytecode)
		{
			return;
		}

		has_map |= is_map;
		try
		{
			(is_map ? map_source : sound_script) = decompile(asset);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("scriptfile \"%s\" does not decompile: %s", asset->name, e.what());
		}
	}

	std::array<float, 3> get_sky_color_scale()
	{
		const auto* asset = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, std::format("vision/{}.vision", filesystem::get_fastfile()).data()));
		if (!asset)
		{
			return {1.0f, 1.0f, 1.0f};
		}

		const auto values = parse_vision(read_rawfile(asset));
		const auto intensity = std::strtof(vision_value(values, "r_hdrSkyIntensity", "1").data(), nullptr);
		const auto tint = vision_vector(values, "r_hdrSkyColorTint", "1 1 1");
		return {intensity * std::strtof(tint[0].data(), nullptr), intensity * std::strtof(tint[1].data(), nullptr),
			intensity * std::strtof(tint[2].data(), nullptr)};
	}

	float get_exposure_scale()
	{
		const auto* asset = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, std::format("vision/{}.vision", filesystem::get_fastfile()).data()));
		const auto values = parse_vision(asset ? read_rawfile(asset) : "");
		const auto exposure = values.find("tonemapExposure");
		if (exposure == values.end())
		{
			return 1.0f;
		}

		return std::exp2(std::strtof(exposure->second.data(), nullptr) - 2.84f) / 1000.0f / 0.18f; // middle gray
	}

	sky_fog_params get_sky_fog()
	{
		sky_fog_params result{};
		const auto* asset = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, std::format("vision/{}.vision", filesystem::get_fastfile()).data()));
		if (!asset)
		{
			return result;
		}

		const auto values = parse_vision(read_rawfile(asset));
		const auto sky_intensity = std::strtof(vision_value(values, "fogSkyIntensity", "0").data(), nullptr);
		if (sky_intensity <= 0.0f)
		{
			return result;
		}

		const auto color = vision_vector(values, "fogColor", "1 1 1");
		const auto sun_color = vision_vector(values, "fogSunColor", "1 1 1");
		const auto sun_dir = vision_vector(values, "fogSunDir", "1 0 0");
		result.enabled = true;
		result.color = {std::strtof(color[0].data(), nullptr), std::strtof(color[1].data(), nullptr), std::strtof(color[2].data(), nullptr)};
		result.color_intensity = std::strtof(vision_value(values, "fogColorIntensity", "1").data(), nullptr);
		result.sun_enabled = values.contains("fogSunDensity") && values.contains("fogSunColor");
		result.sun_color = {std::strtof(sun_color[0].data(), nullptr), std::strtof(sun_color[1].data(), nullptr), std::strtof(sun_color[2].data(), nullptr)};
		result.sun_color_intensity = std::strtof(vision_value(values, "fogSunColorIntensity", "1").data(), nullptr);
		result.sun_dir = {std::strtof(sun_dir[0].data(), nullptr), std::strtof(sun_dir[1].data(), nullptr), std::strtof(sun_dir[2].data(), nullptr)};
		result.sun_begin_angle = std::strtof(vision_value(values, "fogSunBeginFadeAngle", "0").data(), nullptr);
		result.sun_end_angle = std::strtof(vision_value(values, "fogSunEndFadeAngle", "180").data(), nullptr);
		result.sky_intensity = sky_intensity;
		result.sky_min_angle = std::strtof(vision_value(values, "fogSkyMinAngle", "80").data(), nullptr);
		result.sky_max_angle = std::strtof(vision_value(values, "fogSkyMaxAngle", "90").data(), nullptr);
		return result;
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
		else if (name == std::format("vision/{}.vision", map))
		{
			vision_source = read_rawfile(asset);
		}
		else if (name == map)
		{
			dump_script(name, read_rawfile(asset));
		}
	}

	void finish()
	{
		if (has_map)
		{
			const auto map = filesystem::get_fastfile();
			dump_script(std::format("maps/mp/{}.gsc", map), make_map_script(map));
			if (!sound_script.empty())
			{
				dump_script(std::format("maps/mp/{}_sound.gsc", map), sound_script);
			}
			std::unordered_set<std::string> effect_ids;
			dump_script(std::format("maps/mp/{}_fx.gsc", map), make_fx_script(map, effect_ids));
			dump_script(std::format("maps/createfx/{}_fx.gsc", map), make_createfx_script(effect_ids));
			dump_script(std::format("maps/createart/{}_art.gsc", map), make_art_script(map));
			dump_script(std::format("maps/createart/{}_fog_hdr.gsc", map), make_fog_script(map));
			dump_script(std::format("vision/{}.vision", map), make_vision());
			write_file(std::format("maps/createart/{}_lightsets_hdr.csv", map), make_lightsets(map));
			add_csv_row("stringtable", std::format("maps/createart/{}_lightsets_hdr.csv", map));
			if (has_own_exposure())
			{
				dump_clut(map);
			}
			if (vision_source.empty())
			{
				ZONETOOL_WARNING("vision \"vision/%s.vision\" is not in the zone, the fog uses default values", map.data());
			}
		}

		map_source.clear();
		fx_source.clear();
		createfx_source.clear();
		sound_source.clear();
		sound_script.clear();
		vision_source.clear();
		has_map = false;
	}
}
