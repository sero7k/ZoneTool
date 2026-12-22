#include <std_include.hpp>

#include "../include.hpp"
#include "fxeffectdef.hpp"
#include "material.hpp"
#include "rawfile.hpp"
#include "sound.hpp"
#include "soundtables.hpp"
#include "techset.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"
#include "scriptfile.hpp"

#include <xsk/gsc/engine/h1.hpp>

#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::s2::converter::h1::scriptfile
{
	namespace
	{
		struct sound_emitter
		{
			std::string alias;
			std::string origin;
			std::string delay_min;
			std::string delay_max;
		};

		std::unordered_set<std::string> default_map_scripts;
		std::unordered_set<std::string> dumped_scripts;
		std::string createfx_source;
		std::string map_source;
		std::string fx_source;
		std::string precache_source;
		std::string lighting_source;
		std::string aud_source;
		std::vector<std::string> ambient_plays;
		std::vector<sound_emitter> sound_emitters;
		std::unordered_set<std::string> dropped_effects;
		std::vector<std::pair<std::string, std::string>> loop_effects; // effect key, arguments after it
		std::map<std::string, std::string> extra_scripts; // name, source
		std::unordered_set<std::string> translated_scripts;

		std::string convert_name(std::string name)
		{
			if (utils::string::is_numeric(name))
			{
				const auto token = s2_context().token_name(std::atoi(name.data()));
				if (!token.starts_with("_id_"))
				{
					name = token;
				}
			}

			return name + ".gsc";
		}

		std::string decompile(const ScriptFile* asset)
		{
			auto& context = s2_context();
			const auto stack = utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			const auto assembly = context.disassembler().disassemble(
				std::vector<std::uint8_t>{asset->bytecode, asset->bytecode + asset->bytecodeLen},
				std::vector<std::uint8_t>{stack.begin(), stack.end()});

			const auto tree = context.decompiler().decompile(*assembly);
			const auto source = context.printer().print(*tree);
			return {source.begin(), source.end()};
		}

		std::string make_art_script(const std::string& map)
		{
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{0}_fog_hdr::setupfog();\n    visionsetnaked( \"{0}\", 0 );\n}}\n", map);
		}

		std::unordered_map<std::string, std::vector<std::string>> split_functions(const std::string& source)
		{
			static const std::regex header(R"re((\w+)\(.*\))re");
			std::unordered_map<std::string, std::vector<std::string>> result;
			std::vector<std::string>* current = nullptr;
			for (auto line : utils::string::split(source, '\n'))
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				std::smatch match;
				if (!current && std::regex_match(line, match, header))
				{
					current = &result[match[1].str()];
				}

				if (current)
				{
					current->emplace_back(line);
					if (line == "}")
					{
						current = nullptr;
					}
				}
			}

			return result;
		}

		std::string get_helper_name(const std::string& name)
		{
			return name.starts_with("_id_") ? std::format("map_thread_{}", utils::string::to_lower(name.substr(4))) : name;
		}

		struct map_helpers
		{
			const std::unordered_map<std::string, std::vector<std::string>>& functions;
			std::set<std::string> copied;
			std::set<std::string> anims;
			std::set<std::string> models;
			std::string source;
		};

		std::string rename_local_calls(const std::string& line, const map_helpers& helpers)
		{
			static const std::regex local_call(R"re(\b(_id_\w+)\b)re");

			std::string result;
			auto last = line.cbegin();
			for (auto it = std::sregex_iterator(line.begin(), line.end(), local_call); it != std::sregex_iterator(); ++it)
			{
				const auto name = (*it)[1].str();
				result.append(last, line.cbegin() + it->position());
				result += helpers.functions.contains(name) ? get_helper_name(name) : name;
				last = line.cbegin() + it->position() + it->length();
			}

			return result.append(last, line.cend());
		}

		std::string neutralize_s2_line(const std::string& line)
		{
			const auto indent = line.substr(0, line.find_first_not_of(' '));
			const auto code = line.substr(indent.size());
			if (code.starts_with("else if"))
			{
				return indent + "else if ( 0 )";
			}

			if (code.starts_with("if") || code.starts_with("while") || code.starts_with("for"))
			{
				return indent + "if ( 0 )";
			}

			return {};
		}

		std::vector<std::string> split_statements(const std::string& source)
		{
			std::string code;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				code += line.substr(0, line.find("//")) + " ";
			}

			return utils::string::split(code, ';');
		}

		void read_loop_effects(const std::string& source)
		{
			static const std::regex loop_call(R"re((?:playloopedfx|_func_14a)\s*\(\s*level\._effect\[\s*"([^"]+)"\s*\]\s*,(.*)\)\s*$)re", std::regex::icase);
			static const std::regex call_name(R"re((\w+)\s*\()re");

			for (const auto& statement : split_statements(source))
			{
				std::smatch match;
				if (!std::regex_search(statement, match, loop_call))
				{
					continue;
				}

				const auto arguments = match[2].str();
				const auto supported = std::all_of(std::sregex_iterator(arguments.begin(), arguments.end(), call_name), std::sregex_iterator(), [](const std::smatch& call)
				{
					const auto name = utils::string::to_lower(call[1].str());
					return name == "anglestoforward" || name == "anglestoup";
				});

				if (!supported)
				{
					ZONETOOL_WARNING("fx script: dropping looped effect \"%s\" with s2 calls", match[1].str().data());
					continue;
				}

				loop_effects.emplace_back(match[1].str(), arguments);
			}
		}

		const std::regex& h1_call_keywords()
		{
			static const std::regex keywords(R"re(if|while|for|foreach|switch|return|wait|waittill|waittillmatch|waittillframeend|notify|endon|thread|childthread|assert|assertex|assertmsg|breakpoint)re");
			return keywords;
		}

		xsk::gsc::h1::context& h1_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::optional<std::size_t> find_close(const std::string& text, std::size_t open)
		{
			auto depth = 0;
			for (auto i = open; i < text.size(); i++)
			{
				if (text[i] == '"')
				{
					i = text.find('"', i + 1);
					if (i == std::string::npos)
					{
						return {};
					}
				}
				else if (text[i] == '(')
				{
					depth++;
				}
				else if (text[i] == ')' && --depth == 0)
				{
					return i;
				}
			}

			return {};
		}

		std::vector<std::string> split_arguments(const std::string& text)
		{
			std::vector<std::string> result(1);
			auto depth = 0;
			for (auto i = 0u; i < text.size(); i++)
			{
				const auto c = text[i];
				if (c == '"')
				{
					const auto end = text.find('"', i + 1);
					result.back() += text.substr(i, end - i + 1);
					i = static_cast<unsigned int>(end);
					continue;
				}

				depth += c == '(' ? 1 : c == ')' ? -1 : 0;
				if (c == ',' && !depth)
				{
					result.emplace_back();
					continue;
				}

				result.back() += c;
			}

			for (auto& argument : result)
			{
				const auto first = argument.find_first_not_of(" \t\r\n");
				argument = first == std::string::npos ? std::string{} : argument.substr(first, argument.find_last_not_of(" \t\r\n") - first + 1);
			}

			return result;
		}

		std::optional<std::string> convert_csnd_play(const std::vector<std::string>& arguments) // csnd_play(alias, ent, origin, ..., listener, ...)
		{
			const auto argument = [&](const std::size_t index)
			{
				return index < arguments.size() && arguments[index] != "undefined" ? arguments[index] : std::string{};
			};

			if (argument(1).empty() && argument(2).empty() && !argument(10).empty())
			{
				return std::format("s2_csnd_play_local( {}, {} )", argument(0), argument(10));
			}

			if (argument(1).empty() && !argument(2).empty() && argument(10).empty())
			{
				return std::format("s2_csnd_play_at( {}, {} )", argument(0), argument(2));
			}

			return {};
		}

		std::string convert_reverb_preset(const std::string& name)
		{
			return soundtables::convert_reverb_preset(name);
		}

		std::string trim_whitespace(const std::string& text)
		{
			const auto first = text.find_first_not_of(" \t\r\n");
			return first == std::string::npos ? std::string{} : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
		}

		std::optional<std::string> rewrite_dvar_call(const std::string& line)
		{
			static const std::regex dvar_call(R"re(\s*(setdvar|setdvarifuninitialized)\s*\(\s*"([^"]+)"\s*,(.*)\)\s*;\s*)re", std::regex::icase);
			std::smatch match;
			if (!std::regex_match(line, match, dvar_call))
			{
				return {};
			}

			const auto dvar = rawfile::convert_dvar_name(match[2].str());
			if (!dvar)
			{
				return std::string{};
			}

			return std::format("    {}( \"{}\",{} );\n", utils::string::to_lower(match[1].str()), *dvar, match[3].str());
		}

		void read_ambient_plays(const std::string& source)
		{
			static const std::regex ambient_call(R"re(\b(?:ambientplay|_func_11a)\s*\(\s*"([^"]+)"([^)]*)\))re", std::regex::icase);
			for (const auto& statement : split_statements(source))
			{
				std::smatch match;
				if (!std::regex_search(statement, match, ambient_call))
				{
					continue;
				}

				const auto alias = match[1].str();
				if (!sound::dump_used(alias))
				{
					continue;
				}

				const auto args = std::format("\"{}\"{}", alias, match[2].str());
				if (std::ranges::find(ambient_plays, args) == ambient_plays.end())
				{
					ambient_plays.emplace_back(args);
				}
			}
		}

		std::optional<std::string> rewrite_builtins(std::string text)
		{
			static const std::regex builtin(R"re(\b_(func|meth)_([0-9A-Fa-f]+)\b)re");

			std::smatch match;
			auto offset = 0u;
			while (std::regex_search(text.cbegin() + offset, text.cend(), match, builtin))
			{
				const auto position = offset + static_cast<unsigned int>(match.position());
				const auto id = static_cast<std::uint16_t>(std::stoul(match[2].str(), nullptr, 16));
				const auto method = match[1].str() == "meth";
				const auto name = method ? s2_context().meth_name(id) : s2_context().func_name(id);
				auto replacement = name;
				auto length = match.length();
				if (!method && id == 0x351)
				{
					const auto open = text.find('(', position);
					const auto close = find_close(text, open);
					const auto call = close ? convert_csnd_play(split_arguments(text.substr(open + 1, *close - open - 1))) : std::nullopt;
					if (!call)
					{
						ZONETOOL_WARNING("script translation: csnd_play form \"%s\" has no H1 equivalent", text.substr(position, 80).data());
						return {};
					}

					replacement = *call;
					length = *close - position + 1;
				}
				else if (!method && id == 0x352)
				{
					replacement = "s2_csnd_stop";
				}
				else if (!method && id == 0x338)
				{
					replacement = "s2_precache_sound";
				}
				else if (name.starts_with("_"))
				{
					ZONETOOL_WARNING("script translation: s2 builtin \"%s\" has no name", match[0].str().data());
					return {};
				}

				text.replace(position, length, replacement);
				offset = position + static_cast<unsigned int>(replacement.size());
			}

			return text;
		}

		bool check_calls(const std::string& text)
		{
			static const std::regex header(R"re((\w+)\s*\([^;]*\)\s*)re");
			static const std::regex call(R"re((::)?\b([A-Za-z_]\w*)\s*\()re");

			std::unordered_set<std::string> functions{"s2_csnd_play_local", "s2_csnd_play_at", "s2_csnd_stop", "s2_precache_sound"};
			for (auto line : utils::string::split(text, '\n'))
			{
				std::smatch match;
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				if (std::regex_match(line, match, header))
				{
					functions.insert(utils::string::to_lower(match[1].str()));
				}
			}

			for (auto it = std::sregex_iterator(text.begin(), text.end(), call); it != std::sregex_iterator(); ++it)
			{
				const auto name = utils::string::to_lower((*it)[2].str());
				if ((*it)[1].matched)
				{
					ZONETOOL_WARNING("script translation: call to another script \"%s\"", name.data());
					return false;
				}

				if (!functions.contains(name) && !std::regex_match(name, h1_call_keywords())
					&& !h1_context().func_exists(name) && !h1_context().meth_exists(name))
				{
					ZONETOOL_WARNING("script translation: builtin \"%s\" is not in H1", name.data());
					return false;
				}
			}

			return true;
		}

		std::optional<std::string> convert_literals(const std::string& text)
		{
			static const std::regex literal(R"re("([^"\\]*)")re");
			static const std::regex loadfx_call(R"re(loadfx\s*\(\s*"([^"]+)")re", std::regex::icase);
			static const std::regex precache_model_call(R"re(precachemodel\s*\(\s*"([^"]+)")re", std::regex::icase);
			static const std::regex precache_anim_call(R"re(precachempanim\s*\(\s*"([^"]+)")re", std::regex::icase);
			static const std::regex precache_shader_call(R"re((?:precacheshader|precacheheadicon|precacheminimapicon)\s*\(\s*"([^"]+)")re", std::regex::icase);

			for (auto it = std::sregex_iterator(text.begin(), text.end(), loadfx_call); it != std::sregex_iterator(); ++it)
			{
				const auto path = (*it)[1].str();
				if (const auto effect = db_find_x_asset_header_safe(ASSET_TYPE_FX, path).fx)
				{
					fxeffectdef::dump(effect);
				}
				else if (!zonetool::s2::converter::h1::techset::is_global_asset(zonetool::h1::ASSET_TYPE_FX, path))
				{
					ZONETOOL_WARNING("script translation: effect \"%s\" is not loaded and not in H1", path.data());
					return {};
				}
			}

			for (auto it = std::sregex_iterator(text.begin(), text.end(), precache_model_call); it != std::sregex_iterator(); ++it)
			{
				if (const auto model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, (*it)[1].str()).model)
				{
					xmodel::reference(model);
				}
			}

			for (auto it = std::sregex_iterator(text.begin(), text.end(), precache_anim_call); it != std::sregex_iterator(); ++it)
			{
				xanim::dump_used((*it)[1].str());
			}

			for (auto it = std::sregex_iterator(text.begin(), text.end(), precache_shader_call); it != std::sregex_iterator(); ++it)
			{
				if (const auto mat = db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, (*it)[1].str()).material)
				{
					material::dump(mat);
				}
			}

			std::string result;
			auto last = text.cbegin();
			for (auto it = std::sregex_iterator(text.begin(), text.end(), literal); it != std::sregex_iterator(); ++it)
			{
				auto value = (*it)[1].str();
				if (db_find_x_asset_header_safe(ASSET_TYPE_REVERB_PRESET, value).reverbPreset)
				{
					value = convert_reverb_preset(value);
				}
				else if (sound::find_alias(value))
				{
					sound::dump_used(value);
				}

				result.append(last, (*it)[0].first);
				result += "\"" + value + "\"";
				last = (*it)[0].second;
			}

			return result.append(last, text.cend());
		}

		std::string make_precache_script(const std::string& source)
		{
			static const std::regex precache_call(
				R"re((precache(?:model|mpanim|shader|item|rumble|string|headicon|minimapicon|fxontag|turret|shellshock|locationselector|menu|vehicle|tag)|loadfx)\s*\(\s*"([^"]+)"([^)]*)\))re",
				std::regex::icase);

			std::string body;
			for (const auto& statement : split_statements(source))
			{
				const auto rewritten = rewrite_builtins(statement);
				if (!rewritten || rewritten->contains("_id_"))
				{
					continue;
				}

				std::smatch match;
				if (!std::regex_search(*rewritten, match, precache_call))
				{
					continue;
				}

				const auto func = utils::string::to_lower(match[1].str());
				const auto asset_name = match[2].str();
				if (func == "precachemodel")
				{
					const auto model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, asset_name).model;
					if (!model)
					{
						ZONETOOL_WARNING("precache script: xmodel \"%s\" is not loaded", asset_name.data());
						continue;
					}

					xmodel::reference(model);
				}
				else if (func == "precachempanim")
				{
					if (!xanim::dump_used(asset_name))
					{
						ZONETOOL_WARNING("precache script: xanim \"%s\" is not converted", asset_name.data());
						continue;
					}
				}
				else if (func == "precacheshader" || func == "precacheheadicon" || func == "precacheminimapicon")
				{
					if (const auto mat = db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, asset_name).material)
					{
						material::dump(mat);
					}
				}
				else if (func == "loadfx")
				{
					if (const auto effect = db_find_x_asset_header_safe(ASSET_TYPE_FX, asset_name).fx)
					{
						fxeffectdef::dump(effect);
					}
					else if (!techset::is_global_asset(zonetool::h1::ASSET_TYPE_FX, asset_name))
					{
						ZONETOOL_WARNING("precache script: effect \"%s\" is not loaded and not in H1", asset_name.data());
						continue;
					}
				}

				body += std::format("    {}( \"{}\"{} );\n", func, asset_name, match[3].str());
			}

			return "main()\n{\n" + body + "}\n";
		}

		std::string make_lighting_script(const std::string& source)
		{
			static const std::regex lighting_call(
				R"re(\s*(?:visionset(?:naked|night|pain|thermal|missilecam)|setexpfog(?:ext)?)\s*\([^;]*\)\s*;\s*)re",
				std::regex::icase);
			static const std::regex thread_line(R"re(\s*thread\s+(\w+)\(\s*\);\s*)re");

			const auto functions = split_functions(source);
			const auto main = functions.find("main");
			std::string body, extra;
			for (const auto& raw_line : main != functions.end() ? main->second : std::vector<std::string>{})
			{
				const auto line = raw_line.substr(0, raw_line.find("//"));
				const auto rewritten = rewrite_builtins(line);
				if (!rewritten || rewritten->contains("_id_"))
				{
					continue;
				}

				if (const auto dvar = rewrite_dvar_call(*rewritten))
				{
					body += *dvar;
					continue;
				}

				std::smatch match;
				if (std::regex_match(*rewritten, lighting_call))
				{
					body += "    " + trim_whitespace(*rewritten) + "\n";
				}
				else if (std::regex_match(*rewritten, match, thread_line) && functions.contains(match[1].str()) && match[1].str() != "main")
				{
					std::string func_body;
					auto valid = true;
					for (const auto& fn_raw : functions.at(match[1].str()))
					{
						const auto fn_line = fn_raw.substr(0, fn_raw.find("//"));
						if (fn_line.contains("_meth_866f") || fn_line.contains("_meth_866F"))
						{
							continue;
						}

						const auto fn_rewritten = rewrite_builtins(fn_line);
						if (!fn_rewritten || fn_rewritten->contains("_id_"))
						{
							valid = false;
							break;
						}

						if (const auto dvar = rewrite_dvar_call(*fn_rewritten))
						{
							func_body += *dvar;
							continue;
						}

						func_body += *fn_rewritten + "\n";
					}

					if (valid && check_calls(func_body))
					{
						body += std::format("    thread {}();\n", match[1].str());
						extra += "\n" + func_body;
					}
				}
			}

			return "main()\n{\n" + body + "}\n" + extra;
		}

		std::optional<std::string> translate_script(const std::string& name, const std::string& source)
		{
			std::string text;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				text += line.substr(0, line.find("//")) + "\n";
			}

			auto result = rewrite_builtins(text);
			if (!result || result->contains("_id_") || !check_calls(*result))
			{
				ZONETOOL_WARNING("script translation: \"%s\" stays unconverted", name.data());
				return {};
			}

			result = convert_literals(*result);
			if (!result)
			{
				ZONETOOL_WARNING("script translation: \"%s\" stays unconverted", name.data());
				return {};
			}

			if (!result->contains("s2_csnd_") && !result->contains("s2_precache_sound"))
			{
				return *result;
			}

			return *result + R"gsc(
s2_csnd_play_local( alias, listener )
{
	listener playlocalsound( alias );
	handle = spawnstruct();
	handle.alias = alias;
	handle.listener = listener;
	return handle;
}

s2_csnd_play_at( alias, origin )
{
	playsoundatpos( origin, alias );
}

s2_csnd_stop( handle )
{
	if ( isdefined( handle ) && isdefined( handle.listener ) )
		handle.listener stoplocalsound( handle.alias );
}

s2_precache_sound( alias )
{
}
)gsc";
		}

		void copy_helper(const std::string& name, map_helpers& helpers);

		void copy_helper_calls(const std::string& line, map_helpers& helpers)
		{
			static const std::regex call(R"re(\b(\w+)\()re");
			for (auto it = std::sregex_iterator(line.begin(), line.end(), call); it != std::sregex_iterator(); ++it)
			{
				const auto name = (*it)[1].str();
				if (name != "main" && helpers.functions.contains(name))
				{
					copy_helper(name, helpers);
				}
			}
		}

		void copy_helper(const std::string& name, map_helpers& helpers)
		{
			static const std::regex anim_call(R"re(scriptmodelplayanim\w*\( "([^"]+)")re");
			static const std::regex model_call(R"re(setmodel\( "([^"]+)")re");

			if (!helpers.copied.insert(name).second)
			{
				return;
			}

			const auto& lines = helpers.functions.at(name);
			std::string text = "\n" + rename_local_calls(lines.front(), helpers) + "\n";
			for (const auto& source_line : std::span(lines).subspan(1))
			{
				copy_helper_calls(source_line, helpers);
				auto line = rename_local_calls(source_line, helpers);
				const auto rewritten = rewrite_builtins(line);
				if (!rewritten || rewritten->contains("_id_") || rewritten->contains("s2_csnd_") || rewritten->contains("s2_precache_sound"))
				{
					ZONETOOL_WARNING("map script: dropping s2 call \"%s\"", source_line.data());
					if (const auto replacement = neutralize_s2_line(line); !replacement.empty())
					{
						text += replacement + "\n";
					}

					continue;
				}

				line = convert_literals(*rewritten).value_or(*rewritten);
				for (auto it = std::sregex_iterator(line.begin(), line.end(), anim_call); it != std::sregex_iterator(); ++it)
				{
					helpers.anims.insert((*it)[1].str());
				}

				for (auto it = std::sregex_iterator(line.begin(), line.end(), model_call); it != std::sregex_iterator(); ++it)
				{
					helpers.models.insert((*it)[1].str());
				}

				text += line + "\n";
			}

			helpers.source += text;
		}

		std::string make_map_script(const std::string& map, const std::string& source)
		{
			static const std::regex game_line(R"re(\s*game\["(attackers|defenders)"\] = .*;\s*)re");
			static const std::regex minimap_line(R"re(\s*maps\\mp\\_compass::setupminimap\(\s*"([^"]+)"\s*\);\s*)re", std::regex::icase);
			static const std::regex thread_line(R"re(\s*thread (\w+)\(\s*\);\s*)re");
			static const std::regex reverb_line(R"re(\s*.*\bsetreverb\s*\([^;]*\)\s*;\s*)re", std::regex::icase);
			static const std::regex script_call(R"re(\s*(thread\s+)?maps\\mp\\(\w+)::(\w+)\(\s*\);\s*)re", std::regex::icase);

			const auto functions = split_functions(source);
			const auto main = functions.find("main");
			std::string body, precache, load_calls;
			map_helpers helpers{functions};
			std::unordered_set<std::string> called_scripts;
			auto after_load = false;
			for (const auto& line : main != functions.end() ? main->second : std::vector<std::string>{})
			{
				std::smatch match;
				if (line.contains("maps\\mp\\_load::main("))
				{
					after_load = true;
				}
				else if (std::regex_match(line, match, script_call) && translated_scripts.contains(utils::string::to_lower(match[2].str())))
				{
					called_scripts.insert(utils::string::to_lower(match[2].str()));
					(after_load ? body : load_calls) += std::format("    {}maps\\mp\\{}::{}();\n", match[1].matched ? "thread " : "", match[2].str(), match[3].str());
				}
				else if (std::regex_match(line, game_line))
				{
					body += line + "\n";
				}
				else if (std::regex_match(line, match, minimap_line))
				{
					if (db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, match[1].str()).material)
					{
						body += std::format("    maps\\mp\\_compass::setupminimap( \"{}\" );\n", match[1].str());
					}
					else
					{
						ZONETOOL_WARNING("map script: compass material \"%s\" is not loaded", match[1].str().data());
					}
				}
				else if (const auto dvar = rewrite_dvar_call(line))
				{
					(after_load ? body : load_calls) += *dvar;
				}
				else if (std::regex_match(line, reverb_line) && !line.contains("_id_"))
				{
					if (const auto rewritten = rewrite_builtins(line))
					{
						if (const auto converted = convert_literals(*rewritten))
						{
							(after_load ? body : load_calls) += "    " + trim_whitespace(*converted) + "\n";
						}
					}
				}
				else if (std::regex_match(line, match, thread_line) && functions.contains(match[1].str()) && match[1].str() != "main")
				{
					body += std::format("    thread {}();\n", get_helper_name(match[1].str()));
					copy_helper(match[1].str(), helpers);
				}
			}

			const auto& anims = helpers.anims;
			const auto& models = helpers.models;
			const auto& extra = helpers.source;
			for (const auto& anim : anims)
			{
				if (!xanim::dump_used(anim))
				{
					ZONETOOL_WARNING("map script: xanim \"%s\" is not converted", anim.data());
				}

				precache += std::format("    precachempanim( \"{}\" );\n", anim);
			}

			for (const auto& model : models)
			{
				if (const auto asset = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, model).model)
				{
					xmodel::reference(asset);
				}

				precache += std::format("    precachemodel( \"{}\" );\n", model);
			}

			for (const auto& args : ambient_plays)
			{
				body += std::format("    ambientplay( {} );\n", args);
			}

			auto script = std::format("main()\n{{\n{}    maps\\createart\\{}_art::main();\n", precache, map);
			const auto precache_stem = utils::string::to_lower(std::format("{}_precache", map));
			if (translated_scripts.contains(precache_stem) && !called_scripts.contains(precache_stem))
			{
				script += std::format("    maps\\mp\\{}_precache::main();\n", map);
			}

			const auto lighting_stem = utils::string::to_lower(std::format("{}_lighting", map));
			if (translated_scripts.contains(lighting_stem) && !called_scripts.contains(lighting_stem))
			{
				script += std::format("    maps\\mp\\{}_lighting::main();\n", map);
			}

			if (source.contains(std::format("maps\\mp\\{}_fx::main()", map)))
			{
				script += std::format("    maps\\mp\\{}_fx::main();\n", map);
			}

			script += load_calls + "    maps\\mp\\_load::main();\n";
			return script + body + "}\n" + extra;
		}

		std::string make_fx_script(const std::string& map, const std::string& source)
		{
			static const std::regex loadfx_line(R"re(\s*level\._effect\[\s*"([^"]+)"\s*\] = loadfx\(\s*"([^"]+)"\s*\);\s*)re");

			std::string script = "main()\n{\n";
			std::unordered_set<std::string> keys;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (!std::regex_match(line, match, loadfx_line))
				{
					continue;
				}

				if (match[2].str() == "vfx/test/test_fx")
				{
					ZONETOOL_WARNING("fx script: dropping test effect \"%s\"", match[2].str().data());
					dropped_effects.insert(match[1].str());
					continue;
				}

				const auto effect = db_find_x_asset_header_safe(ASSET_TYPE_FX, match[2].str()).fx;
				if (!effect)
				{
					ZONETOOL_WARNING("fx script: effect \"%s\" is not loaded, dropping it", match[2].str().data());
					dropped_effects.insert(match[1].str());
					continue;
				}

				fxeffectdef::dump(effect);
				keys.insert(match[1].str());
				script += std::format("\tlevel._effect[ \"{}\" ] = loadfx( \"{}\" );\n", match[1].str(), match[2].str());
			}

			std::string loops;
			for (const auto& [key, arguments] : loop_effects)
			{
				if (keys.contains(key))
				{
					loops += std::format("\tplayloopedfx( level._effect[ \"{}\" ],{} );\n", key, arguments);
				}
			}

			if (!loops.empty())
			{
				script += "\tthread loop_effects();\n";
			}

			script += std::format("\n/#\n    if ( getdvar( \"clientSideEffects\" ) != \"1\" )\n        maps\\createfx\\{}_fx::main();\n#/\n\n}}\n", map);
			return loops.empty() ? script : script + "\nloop_effects()\n{\n\twait 0.05;\n" + loops + "}\n";
		}

		std::optional<std::array<float, 3>> parse_vector(const std::string& text)
		{
			const auto parts = utils::string::split(text, ',');
			if (parts.size() != 3)
			{
				return {};
			}

			std::array<float, 3> result{};
			for (auto i = 0u; i < result.size(); i++)
			{
				char* end{};
				result[i] = std::strtof(parts[i].data(), &end);
				if (end == parts[i].data())
				{
					return {};
				}
			}

			return result;
		}

		std::string format_vector(const std::array<float, 3>& vector)
		{
			return std::format("{}, {}, {}", vector[0], vector[1], vector[2]);
		}

		void add_line_emitters(const std::string& alias, const std::array<float, 3>& start, const std::array<float, 3>& end, const float spacing, std::vector<sound_emitter>& emitters)
		{
			const std::array<float, 3> segment{end[0] - start[0], end[1] - start[1], end[2] - start[2]};
			const auto length = std::sqrt(segment[0] * segment[0] + segment[1] * segment[1] + segment[2] * segment[2]);
			const auto count = std::max(1, static_cast<int>(std::ceil(length / spacing)));
			for (auto i = 0; i < count; i++)
			{
				const auto t = (i + 0.5f) / count;
				emitters.push_back({alias, format_vector({start[0] + segment[0] * t, start[1] + segment[1] * t, start[2] + segment[2] * t})});
			}
		}

		void read_sound_emitters(const std::string& source, std::vector<sound_emitter>& emitters)
		{
			static const std::regex emitter_line(R"re(\s*\w+::_id_6842\( "([^"]+)", undefined, \( (.*) \) \);\s*)re");
			static const std::regex emitter_call(R"re(\w+\(\s*"([^"]+)"\s*,\s*\(([^()]+)\)\s*(?:,\s*\(([^()]+)\))?\s*(?:,\s*([-\d.]+)\s*,\s*([-\d.]+))?\s*\);)re"); // alias, origin[, end][, delay_min, delay_max]

			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, emitter_line))
				{
					emitters.push_back({match[1].str(), match[2].str()});
					continue;
				}

				if (!std::regex_search(line, match, emitter_call))
				{
					continue;
				}

				const auto alias = match[1].str();
				const auto* s2_alias = sound::find_alias(alias);
				const auto start = parse_vector(match[2].str());
				const auto end = match[3].matched ? parse_vector(match[3].str()) : std::nullopt;
				if (!s2_alias || !start)
				{
					continue;
				}

				const auto looping = (s2_alias->flags & 1) != 0;
				if (match[4].matched)
				{
					emitters.push_back({alias, format_vector(*start), match[4].str(), match[5].str()});
				}
				else if (looping && end)
				{
					add_line_emitters(alias, *start, *end, std::max(128.0f, s2_alias->distMax * 0.5f), emitters); // s2 line emitters follow the listener along the line
				}
				else if (looping && !match[3].matched)
				{
					emitters.push_back({alias, format_vector(*start)});
				}
			}
		}

		std::string make_sound_emitters(const std::vector<sound_emitter>& emitters, int& count)
		{
			std::string body;
			auto intervals = 0;
			for (const auto& emitter : emitters)
			{
				if (!emitter.delay_min.empty() && intervals == 240) // client createfx interval sound array size
				{
					ZONETOOL_WARNING("createfx: dropping interval sound \"%s\", H1 keeps 240", emitter.alias.data());
					continue;
				}

				if (!sound::dump_used(emitter.alias))
				{
					continue;
				}

				count++;
				body += std::format("\n\tent = {}();\n\tent set_origin_and_angles( ({}), (270, 0, 0) );\n",
					emitter.delay_min.empty() ? "createLoopSound" : "createIntervalSound", emitter.origin);
				if (!emitter.delay_min.empty())
				{
					intervals++;
					body += std::format("\tent.v[ \"delay_min\" ] = {};\n\tent.v[ \"delay_max\" ] = {};\n", emitter.delay_min, emitter.delay_max); // the client parser needs the delays before the alias
				}

				body += std::format("\tent.v[ \"soundalias\" ] = \"{}\";\n", emitter.alias);
			}

			return body;
		}

		std::string make_createfx_script(const std::string& source, const std::vector<sound_emitter>& emitters)
		{
			static const std::regex create_line(R"re(\s*(?:var_\d+|ent) = (?:common_scripts\\(?:utility|_createfx)::)?(create\w+)\(\s*(.*?)\s*\);\s*)re");
			static const std::regex origin_line(R"re(\s*(?:var_\d+|ent) (?:common_scripts\\_createfx::)?set_origin_and_angles\( (.*) \);\s*)re");
			static const std::regex key_line(R"re(\s*(?:var_\d+|ent)\.v\[\s*"([^"]+)"\s*\] = (.*);\s*)re");
			static const std::unordered_map<std::string, std::string> create_names
			{
				{"createoneshoteffect", "createOneshotEffect"},
				{"createloopeffect", "createLoopEffect"},
				{"createloopsound", "createLoopSound"},
				{"createexploder", "createExploder"},
				{"createintervalsound", "createIntervalSound"},
				{"createreactiveent", "createReactiveEnt"},
			};

			static const std::unordered_map<std::string, std::vector<std::string>> key_orders // order the client parser reads the keys in
			{
				{"createOneshotEffect", {"fxid", "delay", "platform", "soundalias"}},
				{"createLoopSound", {"platform", "soundalias"}},
				{"createIntervalSound", {"platform", "delay_min", "delay_max", "soundalias"}},
				{"createReactiveEnt", {"platform", "soundalias", "reactive_radius"}},
			};

			std::string body, create;
			std::vector<std::pair<std::string, std::string>> keys;
			auto count = 0;
			auto skip_entry = false;
			const auto flush_keys = [&]
			{
				if (const auto order = key_orders.find(create); order != key_orders.end())
				{
					std::ranges::stable_sort(keys, {}, [&](const std::pair<std::string, std::string>& key)
					{
						return std::ranges::find(order->second, key.first) - order->second.begin();
					});
				}

				for (const auto& [key, value] : keys)
				{
					body += std::format("\tent.v[ \"{}\" ] = {};\n", key, value);
				}

				keys.clear();
			};

			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, create_line))
				{
					flush_keys();
					auto effect_id = match[2].str();
					std::erase(effect_id, '"');
					skip_entry = dropped_effects.contains(effect_id);
					if (skip_entry)
					{
						continue;
					}

					const auto name = create_names.find(utils::string::to_lower(match[1].str()));
					create = name != create_names.end() ? name->second : match[1].str();
					body += match[2].length() ? std::format("\n\tent = {}( {} );\n", create, match[2].str()) : std::format("\n\tent = {}();\n", create);
					count++;
				}
				else if (skip_entry)
				{
					continue;
				}
				else if (std::regex_match(line, match, origin_line))
				{
					body += std::format("\tent set_origin_and_angles( {} );\n", match[1].str());
				}
				else if (std::regex_match(line, match, key_line))
				{
					keys.emplace_back(match[1].str(), match[2].str());
				}
			}

			flush_keys();

			body += make_sound_emitters(emitters, count);
			return std::format("//_createfx generated. Do not touch!!\n#include common_scripts\\utility;\n#include common_scripts\\_createfx;\n\n\nmain()\n{{\n\t// CreateFX fx entities placed: {}{}}}\n", count, body);
		}

		std::string make_default_map_script()
		{
			return "main()\n{\n    maps\\mp\\_load::main();\n    game[\"attackers\"] = \"allies\";\n    game[\"defenders\"] = \"axis\";\n}\n";
		}

		bool is_map_script(const std::string& name)
		{
			const auto map = filesystem::get_fastfile();
			return name == std::format("maps/mp/{}.gsc", map) || name == std::format("maps/mp/{}_fx.gsc", map)
				|| name == std::format("maps/createfx/{}_fx.gsc", map) || name == std::format("maps/mp/{}_aud.gsc", map)
				|| name == std::format("maps/mp/{}_precache.gsc", map) || name == std::format("maps/mp/{}_lighting.gsc", map)
				|| name == std::format("maps/createart/{}_art.gsc", map);
		}

		bool is_map_extra_script(const std::string& name)
		{
			return name.starts_with(std::format("maps/mp/{}_", filesystem::get_fastfile())) && name.ends_with(".gsc");
		}

		void dump_script(const std::string& name, const std::string& source)
		{
			write_file(name, source);
			add_csv_row("rawfile", name);
			dumped_scripts.insert(name);
		}
	}

	xsk::gsc::s2::context& s2_context()
	{
		static auto context = []
		{
			auto result = std::make_unique<xsk::gsc::s2::context>(xsk::gsc::instance::server);
			result->init(xsk::gsc::build::prod, {});
			return result;
		}();
		return *context;
	}

	void dump(ScriptFile* asset)
	{
		if (!asset->buffer || !asset->bytecode)
		{
			return;
		}

		const auto name = convert_name(asset->name);
		if (!is_map_script(name) && !is_map_extra_script(name))
		{
			return;
		}

		try
		{
			dump_source(name, name.starts_with("maps/createart/") ? std::string{} : decompile(asset));
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("scriptfile \"%s\" does not decompile: %s", asset->name, e.what());
		}
	}

	bool dump_source(const std::string& name, const std::string& source)
	{
		const auto map = filesystem::get_fastfile();
		if (!is_map_script(name))
		{
			if (!is_map_extra_script(name))
			{
				return false;
			}

			const auto emitter_count = sound_emitters.size();
			read_sound_emitters(source, sound_emitters);
			read_loop_effects(source);
			if (sound_emitters.size() == emitter_count)
			{
				extra_scripts[name] = source; // scripts that only place emitters are replaced by createfx
			}

			return true;
		}

		read_loop_effects(source);
		if (name == std::format("maps/createart/{}_art.gsc", map))
		{
			dump_script(name, make_art_script(map));
		}
		else if (name == std::format("maps/mp/{}.gsc", map))
		{
			map_source = source;
		}
		else if (name == std::format("maps/mp/{}_fx.gsc", map))
		{
			fx_source = source;
		}
		else if (name == std::format("maps/mp/{}_precache.gsc", map))
		{
			precache_source = source;
		}
		else if (name == std::format("maps/mp/{}_lighting.gsc", map))
		{
			lighting_source = source;
		}
		else if (name == std::format("maps/createfx/{}_fx.gsc", map))
		{
			createfx_source = source;
		}
		else
		{
			aud_source = source;
			read_sound_emitters(source, sound_emitters);
		}

		return true;
	}

	void add_default_map_script(const std::string& name)
	{
		default_map_scripts.insert(name);
	}

	void finish()
	{
		const auto map = filesystem::get_fastfile();
		for (const auto& [name, source] : extra_scripts)
		{
			if (const auto script = translate_script(name, source))
			{
				dump_script(name, *script);
				translated_scripts.insert(utils::string::to_lower(std::filesystem::path(name).stem().string()));
			}
		}

		if (!precache_source.empty())
		{
			const auto precache_name = std::format("maps/mp/{}_precache.gsc", map);
			dump_script(precache_name, make_precache_script(precache_source));
			translated_scripts.insert(utils::string::to_lower(std::format("{}_precache", map)));
		}

		if (!lighting_source.empty())
		{
			const auto lighting_name = std::format("maps/mp/{}_lighting.gsc", map);
			dump_script(lighting_name, make_lighting_script(lighting_source));
			translated_scripts.insert(utils::string::to_lower(std::format("{}_lighting", map)));
		}

		if (!map_source.empty())
		{
			read_ambient_plays(map_source);
		}

		if (!aud_source.empty())
		{
			read_ambient_plays(aud_source);
		}

		if (!map_source.empty())
		{
			dump_script(std::format("maps/mp/{}.gsc", map), make_map_script(map, map_source));
		}

		if (!fx_source.empty())
		{
			dump_script(std::format("maps/mp/{}_fx.gsc", map), make_fx_script(map, fx_source));
		}

		if (!createfx_source.empty() || !sound_emitters.empty())
		{
			dump_script(std::format("maps/createfx/{}_fx.gsc", map), make_createfx_script(createfx_source, sound_emitters));
		}

		createfx_source.clear();
		map_source.clear();
		fx_source.clear();
		precache_source.clear();
		lighting_source.clear();
		aud_source.clear();
		ambient_plays.clear();
		sound_emitters.clear();
		dropped_effects.clear();
		loop_effects.clear();
		extra_scripts.clear();
		translated_scripts.clear();

		for (const auto& name : default_map_scripts)
		{
			if (!dumped_scripts.contains(name))
			{
				dump_script(name, make_default_map_script());
			}
		}

		default_map_scripts.clear();
		dumped_scripts.clear();
	}
}
