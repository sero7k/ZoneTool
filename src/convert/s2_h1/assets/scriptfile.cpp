#include <std_include.hpp>

#include "../include.hpp"
#include "fxeffectdef.hpp"
#include "sound.hpp"
#include "xanim.hpp"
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
		};

		std::unordered_set<std::string> default_map_scripts;
		std::unordered_set<std::string> dumped_scripts;
		std::string createfx_source;
		std::string map_source;
		std::string aud_source;
		std::vector<sound_emitter> sound_emitters;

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
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{}_fog_hdr::setupfog();\n}}\n", map);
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

		using function_table = std::unordered_map<std::string, std::vector<std::string>>;

		bool is_script_keyword(const std::string& name)
		{
			static const std::unordered_set<std::string> keywords
			{
				"if", "while", "for", "foreach", "switch", "return", "wait", "waittill", "waittillmatch", "waittillframeend", "waitframe",
				"notify", "endon", "thread", "childthread", "isdefined", "istrue", "assert", "assertex", "assertmsg", "breakpoint",
			};
			return keywords.contains(name);
		}

		bool is_h1_builtin(const std::string& name)
		{
			static const xsk::gsc::h1::context context{xsk::gsc::instance::server};
			if (name.starts_with("_func_") || name.starts_with("_meth_"))
			{
				return false;
			}

			return context.func_exists(name) || context.meth_exists(name);
		}

		zonetool::s2::FxEffectDef* find_effect(const std::string& name)
		{
			if (const auto effect = db_find_x_asset_header_safe(ASSET_TYPE_FX, name).fx)
			{
				return effect;
			}

			return db_find_x_asset_header_safe(ASSET_TYPE_FX, utils::string::to_lower(name)).fx;
		}

		std::string strip_id(const std::string& name)
		{
			return name.starts_with("_id_") ? utils::string::to_lower(name.substr(4)) : name;
		}

		std::string dropped_line(const std::string& line)
		{
			static const std::regex local_assignment(R"re((\s*)([A-Za-z_]\w*) = .*;\s*)re");
			std::smatch match;
			if (std::regex_match(line, match, local_assignment))
			{
				return std::format("{}{} = undefined; // dropped", match[1].str(), match[2].str());
			}

			return line.substr(0, line.find_first_not_of(' ')) + "{}";
		}

		std::string number_dropped_locals(const std::string& block)
		{
			static const std::regex undefined_local(R"re((\s*)([A-Za-z_]\w*) = undefined; // dropped)re");
			auto lines = utils::string::split(block, '\n');
			for (std::size_t i = 0; i < lines.size(); i++)
			{
				std::smatch match;
				if (!std::regex_match(lines[i], match, undefined_local))
				{
					continue;
				}

				const std::regex numeric_use(std::format(R"re((\b{0}\s*[-+*/<>])|([-+*/<>]=?\s*{0}\b))re", match[2].str()));
				for (auto j = i + 1; j < lines.size(); j++)
				{
					if (std::regex_search(lines[j], numeric_use))
					{
						lines[i] = std::format("{}{} = 0;", match[1].str(), match[2].str());
						break;
					}
				}
			}

			std::string result;
			for (const auto& line : lines)
			{
				result += line + "\n";
			}

			return result;
		}

		std::string rename_fields(const std::string& line)
		{
			static const std::regex field(R"re(\._id_([0-9A-Fa-f]+))re");
			std::string result;
			auto last = line.cbegin();
			for (std::sregex_iterator it(line.begin(), line.end(), field), end; it != end; ++it)
			{
				result.append(last, (*it)[0].first);
				result += ".s2_" + utils::string::to_lower((*it)[1].str());
				last = (*it)[0].second;
			}

			return result.append(last, line.cend());
		}

		std::string trim(const std::string& text)
		{
			const auto start = text.find_first_not_of(' ');
			return start == std::string::npos ? std::string{} : text.substr(start, text.find_last_not_of(' ') - start + 1);
		}

		std::vector<std::string> split_arguments(const std::string& text)
		{
			std::vector<std::string> result;
			std::string current;
			auto depth = 0;
			auto quoted = false;
			for (const auto c : text)
			{
				if (c == '"')
				{
					quoted = !quoted;
				}
				else if (!quoted && (c == '(' || c == '['))
				{
					depth++;
				}
				else if (!quoted && (c == ')' || c == ']'))
				{
					depth--;
				}
				else if (!quoted && depth == 0 && c == ',')
				{
					result.emplace_back(trim(current));
					current.clear();
					continue;
				}

				current += c;
			}

			if (!trim(current).empty())
			{
				result.emplace_back(trim(current));
			}

			return result;
		}

		class map_script_builder
		{
		public:
			map_script_builder(const std::string& map, const std::string& map_script, const std::string& aud_script)
				: map_(map)
			{
				tables_[""] = split_functions(map_script);
				if (!aud_script.empty())
				{
					tables_["aud"] = split_functions(aud_script);
					read_sound_messages();
				}
			}

			std::string build()
			{
				std::string body;
				const auto& map_functions = tables_.at("");
				if (const auto main = map_functions.find("main"); main != map_functions.end())
				{
					for (auto i = 1u; i < main->second.size(); i++)
					{
						body += convert_main_line(main->second[i]);
					}

					body = number_dropped_locals(body);
				}

				if (tables_.contains("aud") && tables_.at("aud").contains("main"))
				{
					body += std::format("    thread {}();\n", copy("aud", "main"));
				}

				while (!pending_.empty())
				{
					const auto [file, name] = pending_.back();
					pending_.pop_back();
					emit_function(file, name);
				}

				auto script = std::format("main()\n{{\n{}    maps\\createart\\{}_art::main();\n", make_precache(), map_);
				if (tables_.at("").contains("main") && std::ranges::any_of(tables_.at("").at("main"), [&](const std::string& line)
					{ return line.contains(std::format("maps\\mp\\{}_fx::main()", map_)); }))
				{
					script += std::format("    maps\\mp\\{}_fx::main();\n", map_);
				}

				script += std::format("    maps\\mp\\_load::main();\n    maps\\mp\\_compass::setupminimap( \"compass_map_{}\" );\n", map_);
				script += body + "}\n" + functions_;
				if (needs_loop_sound_)
				{
					script += "\nmap_loop_sound( var_0, var_1 )\n{\n    var_2 = spawn( \"script_origin\", var_1 );\n    var_2 playloopsound( var_0 );\n}\n";
				}

				return script;
			}

		private:
			std::string map_;
			std::unordered_map<std::string, function_table> tables_;
			std::unordered_map<std::string, std::string> sound_messages_;
			std::set<std::pair<std::string, std::string>> copied_;
			std::vector<std::pair<std::string, std::string>> pending_;
			std::set<std::string> anims_, models_;
			std::string functions_;
			bool needs_loop_sound_ = false;

			void read_sound_messages()
			{
				static const std::regex register_line(R"re(\s*\w+::snd_register_message\( "([^"]+)", ::(\w+) \);\s*)re");
				for (const auto& [name, lines] : tables_.at("aud"))
				{
					for (const auto& line : lines)
					{
						std::smatch match;
						if (std::regex_match(line, match, register_line))
						{
							sound_messages_[match[1].str()] = match[2].str();
						}
					}
				}
			}

			const function_table* table(const std::string& file)
			{
				if (const auto itr = tables_.find(file); itr != tables_.end())
				{
					return &itr->second;
				}

				auto asset_name = file;
				std::ranges::replace(asset_name, '\\', '/');
				if (asset_name.starts_with("_id_"))
				{
					asset_name = std::to_string(std::stoul(asset_name.substr(4), nullptr, 16));
				}

				auto asset = db_find_x_asset_header_safe(ASSET_TYPE_SCRIPTFILE, asset_name).scriptfile;
				if (!asset && !file.starts_with("_id_"))
				{
					asset = db_find_x_asset_header_safe(ASSET_TYPE_SCRIPTFILE, std::to_string(s2_context().token_id(asset_name))).scriptfile;
				}

				auto& result = tables_[file];
				if (asset && asset->buffer && asset->bytecode)
				{
					try
					{
						result = split_functions(decompile(asset));
					}
					catch (const std::exception& e)
					{
						ZONETOOL_WARNING("map script: \"%s\" does not decompile: %s", file.data(), e.what());
					}
				}

				return &result;
			}

			bool has_function(const std::string& file, const std::string& name)
			{
				const auto functions = table(file);
				return functions && functions->contains(name);
			}

			std::string local_name(const std::string& file, const std::string& name) const
			{
				if (file.empty())
				{
					return name.starts_with("_id_") ? "map_thread_" + strip_id(name) : name;
				}

				return (file == "aud" ? "aud_" : "s2_") + strip_id(name);
			}

			std::string copy(const std::string& file, const std::string& name)
			{
				if (copied_.emplace(file, name).second)
				{
					pending_.emplace_back(file, name);
				}

				return local_name(file, name);
			}

			bool is_regenerated_call(const std::string& line) const
			{
				static const std::regex regenerated(R"re(\s*(maps\\mp\\_load::main|maps\\mp\\_compass::setupminimap|maps\\createart\\\w+::main|maps\\mp\\\w+_(fx|aud|lighting|precache)::main)\(.*)re");
				return std::regex_match(line, regenerated);
			}

			std::string convert_main_line(const std::string& line)
			{
				static const std::regex game_line(R"re(\s*game\["(attackers|defenders)"\] = .*;\s*)re");
				static const std::regex loadfx_line(R"re(\s*level\._effect\["([^"]+)"\] = loadfx\( "([^"]+)" \);\s*)re");
				static const std::regex precache_line(R"re(\s*(precachempanim|precachemodel)\( "([^"]+)" \);\s*)re");

				std::smatch match;
				if (line == "{" || line == "}" || is_regenerated_call(line))
				{
					return {};
				}

				if (std::regex_match(line, game_line))
				{
					return line + "\n";
				}

				if (std::regex_match(line, match, precache_line))
				{
					(match[1].str() == "precachempanim" ? anims_ : models_).insert(match[2].str());
					return {};
				}

				if (std::regex_match(line, match, loadfx_line))
				{
					const auto effect = find_effect(match[2].str());
					if (!effect)
					{
						ZONETOOL_WARNING("map script: effect \"%s\" is not loaded, dropping it", match[2].str().data());
						return {};
					}

					fxeffectdef::dump(effect);
					return line + "\n";
				}

				const auto converted = convert_line("", line);
				return converted ? *converted + "\n" : std::string{};
			}

			std::optional<std::string> convert_sound_call(const std::string& line)
			{
				static const std::regex message_call(R"re((\s*)(?:(\S+) )?\w+::snd_message\( "([^"]+)"(?:, (.*))? \);\s*)re");
				static const std::regex helper_call(R"re((\s*)\w+::(_id_2889|_id_6842|_id_6844|_id_6846)\( (.*) \);\s*)re");
				static const std::regex register_call(R"re(\s*\w+::snd_register_message\(.*)re");

				std::smatch match;
				if (std::regex_match(line, register_call))
				{
					return std::string{};
				}

				if (std::regex_match(line, match, message_call))
				{
					const auto handler = sound_messages_.find(match[3].str());
					if (handler == sound_messages_.end())
					{
						ZONETOOL_WARNING("map script: sound message \"%s\" has no handler", match[3].str().data());
						return std::string{};
					}

					const auto caller = match[2].matched ? match[2].str() + " " : std::string{};
					return std::format("{}{}thread {}({});", match[1].str(), caller, copy("aud", handler->second),
						match[4].matched ? " " + match[4].str() + " " : std::string{});
				}

				if (!std::regex_match(line, match, helper_call))
				{
					return {};
				}

				const auto args = split_arguments(match[3].str());
				if (args.size() < 3 || !args[0].starts_with('"'))
				{
					return std::string{};
				}

				const auto alias = args[0].substr(1, args[0].size() - 2);
				if (!sound::dump_used(alias))
				{
					ZONETOOL_WARNING("map script: sound \"%s\" is not converted", alias.data());
					return std::string{};
				}

				const auto& indent = match[1].str();
				const auto helper = match[2].str();
				if (helper == "_id_2889")
				{
					return std::format("{}playsoundatpos( {}, {} );", indent, args[2], args[0]);
				}

				if (helper == "_id_6842")
				{
					return std::string{};
				}

				if (helper == "_id_6846")
				{
					return std::format("{}{} playloopsound( {} );", indent, args[2], args[0]);
				}

				return args[1] == "undefined" ? std::format("{}{} playsound( {} );", indent, args[2], args[0])
					: std::format("{}{} playsoundtoteam( {}, {} );", indent, args[2], args[0], args[1]);
			}

			std::optional<std::string> convert_line(const std::string& file, const std::string& line)
			{
				static const std::regex hashed_dvar(R"re(\s*setdvar\( "[0-9a-f]*[0-9][0-9a-f]*", .*\);\s*)re");
				if (std::regex_match(line, hashed_dvar))
				{
					return dropped_line(line);
				}

				static const std::regex loadfx_call(R"re(loadfx\( "([^"]+)" \))re");
				for (std::sregex_iterator it(line.begin(), line.end(), loadfx_call), end; it != end; ++it)
				{
					if (const auto effect = find_effect((*it)[1].str()))
					{
						fxeffectdef::dump(effect);
					}
					else
					{
						ZONETOOL_WARNING("map script: effect \"%s\" is not loaded", (*it)[1].str().data());
					}
				}

				if (line.contains("snd_") || line.contains("::_id_2889") || line.contains("::_id_6842") || line.contains("::_id_6844") || line.contains("::_id_6846"))
				{
					if (auto sound = convert_sound_call(line))
					{
						return sound->empty() ? dropped_line(line) : rename_fields(*sound);
					}
				}

				std::string result;
				auto unresolved = false;
				for (std::size_t i = 0; i < line.size();)
				{
					const auto c = line[i];
					if (c == '"')
					{
						const auto end = line.find('"', i + 1);
						const auto stop = end == std::string::npos ? line.size() : end + 1;
						result.append(line, i, stop - i);
						i = stop;
						continue;
					}

					if (c == '.' && line.compare(i + 1, 4, "_id_") == 0)
					{
						auto end = i + 5;
						while (end < line.size() && std::isxdigit(static_cast<unsigned char>(line[end])))
						{
							end++;
						}

						result += ".s2_" + utils::string::to_lower(line.substr(i + 5, end - i - 5));
						i = end;
						continue;
					}

					const auto pointer = c == ':' && line.compare(i, 2, "::") == 0 && (i == 0 || !(std::isalnum(static_cast<unsigned char>(line[i - 1])) || line[i - 1] == '_'));
					if (!pointer && !(std::isalpha(static_cast<unsigned char>(c)) || c == '_'))
					{
						result += c;
						i++;
						continue;
					}

					auto start = pointer ? i + 2 : i;
					auto end = start;
					while (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_' || line[end] == '\\'))
					{
						end++;
					}

					auto qualifier = std::string{};
					auto name = line.substr(start, end - start);
					if (!pointer && line.compare(end, 2, "::") == 0)
					{
						qualifier = name;
						start = end + 2;
						end = start;
						while (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_'))
						{
							end++;
						}

						name = line.substr(start, end - start);
					}

					auto next = end;
					while (next < line.size() && line[next] == ' ')
					{
						next++;
					}

					const auto is_call = next < line.size() && line[next] == '(';
					const auto is_reference = pointer || !qualifier.empty();
					if ((!is_call && !is_reference) || name.find('\\') != std::string::npos)
					{
						result.append(line, i, end - i);
						i = end;
						continue;
					}

					const auto target_file = qualifier.empty() ? file : qualifier;
					const auto s2_only = name.starts_with("_id_") || name.starts_with("_func_") || name.starts_with("_meth_") || qualifier.starts_with("_id_");
					const auto may_copy = qualifier.empty() || (s2_only && (file.empty() || file == "aud"));
					if (may_copy && has_function(target_file, name))
					{
						result += (pointer || (!qualifier.empty() && !is_call) ? "::" : "") + copy(target_file, name);
					}
					else if (s2_only || (qualifier.empty() && !pointer && !is_script_keyword(name) && !is_h1_builtin(name)))
					{
						unresolved = true;
						result.append(line, i, end - i);
					}
					else
					{
						result.append(line, i, end - i);
					}

					i = end;
				}

				if (!unresolved)
				{
					return result;
				}

				ZONETOOL_WARNING("map script: dropping s2 call \"%s\"", line.data());
				static const std::regex control(R"re((\s*)(else )?(if|while|for|foreach) ?\(.*)re");
				std::smatch match;
				if (std::regex_match(line, match, control))
				{
					return std::format("{}{}{}", match[1].str(), match[2].str(), match[3].str() == "if" ? "if ( 0 )" : "while ( !isdefined( level ) )");
				}

				return dropped_line(line);
			}

			void emit_function(const std::string& file, const std::string& name)
			{
				static const std::regex anim_call(R"re(scriptmodelplayanim\w*\( "([^"]+)")re");
				static const std::regex model_call(R"re(setmodel\( "([^"]+)")re");

				const auto& function = table(file)->at(name);
				std::string body;
				for (auto i = 1u; i < function.size(); i++)
				{
					const auto line = convert_line(file, function[i]);
					if (!line)
					{
						continue;
					}

					for (auto it = std::sregex_iterator(line->begin(), line->end(), anim_call); it != std::sregex_iterator(); ++it)
					{
						anims_.insert((*it)[1].str());
					}

					for (auto it = std::sregex_iterator(line->begin(), line->end(), model_call); it != std::sregex_iterator(); ++it)
					{
						models_.insert((*it)[1].str());
					}

					if (line->contains("map_loop_sound("))
					{
						needs_loop_sound_ = true;
					}

					body += *line + "\n";
				}

				functions_ += "\n" + local_name(file, name) + function.front().substr(name.size()) + "\n" + number_dropped_locals(body);
			}

			std::string make_precache()
			{
				std::string precache;
				for (const auto& anim : anims_)
				{
					if (!xanim::dump_used(anim))
					{
						ZONETOOL_WARNING("map script: xanim \"%s\" is not converted", anim.data());
					}

					precache += std::format("    precachempanim( \"{}\" );\n", anim);
				}

				for (const auto& model : models_)
				{
					precache += std::format("    precachemodel( \"{}\" );\n", model);
				}

				return precache;
			}
		};

		std::string make_fx_script(const std::string& map, const std::string& source)
		{
			static const std::regex loadfx_line(R"re(\s*level\._effect\["([^"]+)"\] = loadfx\( "([^"]+)" \);\s*)re");

			std::string script = "main()\n{\n";
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (!std::regex_match(line, match, loadfx_line))
				{
					continue;
				}

				const auto effect = find_effect(match[2].str());
				if (!effect)
				{
					ZONETOOL_WARNING("fx script: effect \"%s\" is not loaded, dropping it", match[2].str().data());
					continue;
				}

				fxeffectdef::dump(effect);
				script += std::format("\tlevel._effect[ \"{}\" ] = loadfx( \"{}\" );\n", match[1].str(), match[2].str());
			}

			return script + std::format("\n/#\n    if ( getdvar( \"clientSideEffects\" ) != \"1\" )\n        maps\\createfx\\{}_fx::main();\n#/\n\n}}\n", map);
		}

		std::vector<sound_emitter> read_sound_emitters(const std::string& source)
		{
			static const std::regex emitter_line(R"re(\s*\w+::_id_6842\( "([^"]+)", undefined, \( (.*) \) \);\s*)re");

			std::vector<sound_emitter> emitters;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, emitter_line))
				{
					emitters.push_back({match[1].str(), match[2].str()});
				}
			}

			return emitters;
		}

		std::string make_sound_emitters(const std::vector<sound_emitter>& emitters, int& count)
		{
			std::string body;
			for (const auto& emitter : emitters)
			{
				if (!sound::dump_used(emitter.alias))
				{
					continue;
				}

				count++;
				body += std::format("\n\tent = createLoopSound();\n\tent set_origin_and_angles( ({}), (270, 0, 0) );\n\tent.v[ \"soundalias\" ] = \"{}\";\n",
					emitter.origin, emitter.alias);
			}

			return body;
		}

		std::string make_createfx_script(const std::string& source, const std::vector<sound_emitter>& emitters)
		{
			static const std::regex create_line(R"re(\s*var_\d+ = common_scripts\\utility::(create\w+)\( (.*) \);\s*)re");
			static const std::regex origin_line(R"re(\s*var_\d+ common_scripts\\_createfx::set_origin_and_angles\( (.*) \);\s*)re");
			static const std::regex key_line(R"re(\s*var_\d+\.v\["([^"]+)"\] = (.*);\s*)re");
			static const std::unordered_map<std::string, std::string> create_names
			{
				{"createoneshoteffect", "createOneshotEffect"},
				{"createloopeffect", "createLoopEffect"},
				{"createloopsound", "createLoopSound"},
				{"createexploder", "createExploder"},
				{"createintervalsound", "createIntervalSound"},
				{"createreactiveent", "createReactiveEnt"},
			};

			std::string body;
			auto count = 0;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, create_line))
				{
					const auto name = create_names.find(match[1].str());
					body += std::format("\n\tent = {}( {} );\n", name != create_names.end() ? name->second : match[1].str(), match[2].str());
					count++;
				}
				else if (std::regex_match(line, match, origin_line))
				{
					body += std::format("\tent set_origin_and_angles( {} );\n", match[1].str());
				}
				else if (std::regex_match(line, match, key_line))
				{
					body += std::format("\tent.v[ \"{}\" ] = {};\n", match[1].str(), match[2].str());
				}
			}

			body += make_sound_emitters(emitters, count);
			return std::format("//_createfx generated. Do not touch!!\n#include common_scripts\\utility;\n#include common_scripts\\_createfx;\n\n\nmain()\n{{\n\t// CreateFX fx entities placed: {}{}}}\n", count, body);
		}

		std::string make_default_map_script(const std::string& map)
		{
			return std::format("main()\n{{\n    maps\\mp\\_load::main();\n    maps\\mp\\_compass::setupminimap( \"compass_map_{}\" );\n    game[\"attackers\"] = \"allies\";\n    game[\"defenders\"] = \"axis\";\n}}\n", map);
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
		const auto map = filesystem::get_fastfile();
		if (name == std::format("maps/createart/{}_art.gsc", map))
		{
			dump_script(name, make_art_script(map));
			return;
		}

		const auto is_map = name == std::format("maps/mp/{}.gsc", map);
		const auto is_fx = name == std::format("maps/mp/{}_fx.gsc", map);
		const auto is_createfx = name == std::format("maps/createfx/{}_fx.gsc", map);
		const auto is_aud = name == std::format("maps/mp/{}_aud.gsc", map);
		if (!is_map && !is_fx && !is_createfx && !is_aud)
		{
			return;
		}

		try
		{
			const auto source = decompile(asset);
			if (is_aud)
			{
				aud_source = source;
				sound_emitters = read_sound_emitters(source);
			}
			else if (is_createfx)
			{
				createfx_source = source;
			}
			else if (is_map)
			{
				map_source = source;
			}
			else
			{
				dump_script(name, make_fx_script(map, source));
			}
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("scriptfile \"%s\" does not decompile: %s", asset->name, e.what());
		}
	}

	void add_default_map_script(const std::string& name)
	{
		default_map_scripts.insert(name);
	}

	void finish()
	{
		const auto map = filesystem::get_fastfile();
		if (!map_source.empty())
		{
			dump_script(std::format("maps/mp/{}.gsc", map), map_script_builder(map, map_source, aud_source).build());
		}

		map_source.clear();
		aud_source.clear();

		if (!createfx_source.empty() || !sound_emitters.empty())
		{
			dump_script(std::format("maps/createfx/{}_fx.gsc", filesystem::get_fastfile()), make_createfx_script(createfx_source, sound_emitters));
		}

		createfx_source.clear();
		sound_emitters.clear();

		for (const auto& name : default_map_scripts)
		{
			if (!dumped_scripts.contains(name))
			{
				dump_script(name, make_default_map_script(filesystem::get_fastfile()));
			}
		}

		default_map_scripts.clear();
		dumped_scripts.clear();
	}
}
