#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "gfximage.hpp"
#include "havok.hpp"
#include "material.hpp"
#include "netconststrings.hpp"
#include "rawfile.hpp"
#include "scriptable.hpp"
#include "vfx.hpp"
#include "xmodel.hpp"

#include <iw8/assets/dynentitylist.hpp>
#include <iw8/assets/edgelist.hpp>
#include <iw8/assets/mapents.hpp>
#include <iw8/assets/scriptfile.hpp>
#include <iw7/common/havok_builder.hpp>

#include <utils/compression.hpp>
#include <utils/string.hpp>

#include <xsk/gsc/engine/iw7.hpp>
#include <xsk/gsc/engine/iw8.hpp>

namespace zonetool::iw7::converter::iw8::mapents
{
	namespace
	{
		namespace target = zonetool::iw8;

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

		script_context& target_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<script_context>();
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

		std::string make_default_map_script(const std::string& map)
		{
			return std::format(R"(main()
{{
    scripts\mp\load::main();
    level.outofboundstriggers = getentarray( "OutOfBounds", "targetname" );
    scripts\mp\compass::setupminimap( "compass_map_{}" );
    game["attackers"] = "allies";
    game["defenders"] = "axis";
    game["allies_outfit"] = "urban";
    game["axis_outfit"] = "woodland";
}}
)", map);
		}

		const std::regex& load_fx_pattern()
		{
			static const std::regex pattern(R"re(level\._effect\[\s*"([^"]+)"\s*\]\s*=\s*loadfx\s*\(\s*"([^"]+?)(?:\.vfx)?"\s*\))re", std::regex::icase);
			return pattern;
		}

		const std::regex& script_oneshot_pattern()
		{
			static const std::regex pattern(R"re(\s*(\w+)\s*=\s*scripts\\engine\\utility::createoneshoteffect\(\s*"([^"]+)"\s*\);\s*)re", std::regex::icase);
			return pattern;
		}

		const std::regex& script_createfx_field_pattern()
		{
			static const std::regex pattern(R"re(\s*(\w+)\.v\[\s*"(\w+)"\s*\]\s*=\s*(.+);\s*)re");
			return pattern;
		}

		std::vector<std::string> split_lines(const std::string& source)
		{
			auto lines = utils::string::split(source, '\n');
			for (auto& line : lines)
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}
			}

			return lines;
		}

		std::unordered_set<std::string> referenced_effects(const std::string& source)
		{
			static const std::regex reference(R"re(level\._effect\[\s*"([^"]+)"\s*\])re", std::regex::icase);
			const auto body = std::regex_replace(source, load_fx_pattern(), "");
			std::unordered_set<std::string> names;
			for (auto it = std::sregex_iterator(body.begin(), body.end(), reference); it != std::sregex_iterator(); ++it)
			{
				names.emplace((*it)[1].str());
			}
			return names;
		}

		bool is_script_effect_line(const std::string& line, std::unordered_set<std::string>& createfx_variables,
			const std::unordered_set<std::string>& referenced)
		{
			std::smatch match;
			if (std::regex_search(line, match, load_fx_pattern()))
			{
				return !referenced.contains(match[1].str());
			}

			if (std::regex_match(line, match, script_oneshot_pattern()))
			{
				createfx_variables.emplace(match[1].str());
				return true;
			}

			return std::regex_match(line, match, script_createfx_field_pattern()) && createfx_variables.contains(match[1].str());
		}

		bool is_source_only_call(const std::string& line)
		{
			static const std::regex call_statement(R"re(\s*(?:[\w\.\[\]"]+\s+)?(?:thread\s+)?(\w+)\s*\(.*\)\s*;\s*)re");
			std::smatch match;
			if (!std::regex_match(line, match, call_statement))
			{
				return false;
			}

			const auto name = utils::string::to_lower(match[1].str());
			const auto& source = source_context();
			const auto& target = target_context();
			const auto source_builtin = source.func_exists(name) || source.meth_exists(name);
			const auto target_builtin = target.func_exists(name) || target.meth_exists(name);
			return source_builtin && !target_builtin;
		}

		std::string make_map_script(const std::string& map, const std::string& source, const bool remove_effects, const bool remove_sounds) // TODO: convert the precache and art scripts and the render dvars
		{
			const std::regex map_script_call(std::format(R"re(\s*scripts\\mp\\maps\\{}\\.*::main\(\s*\);\s*)re", map));
			static const std::regex dvar_line(R"re(\s*setdvar\(.*\);\s*)re");
			static const std::regex sound_function(R"re((zt_play_map_sounds|zt_interval_sound)\(.*\))re");
			static const std::regex sound_thread(R"re(\s*level\s+thread\s+zt_play_map_sounds\(\s*\);\s*)re");

			std::string script;
			std::unordered_set<std::string> createfx_variables;
			const auto referenced = remove_effects ? referenced_effects(source) : std::unordered_set<std::string>{};
			auto source_only_calls = 0u;
			auto in_sound_function = false;
			for (const auto& line : split_lines(source))
			{
				if (remove_sounds && (in_sound_function || std::regex_match(line, sound_function)))
				{
					in_sound_function = line != "}";
					continue;
				}

				if (remove_sounds && std::regex_match(line, sound_thread))
				{
					continue;
				}

				if (is_source_only_call(line))
				{
					source_only_calls++;
					continue;
				}

				if (!std::regex_match(line, map_script_call) && !std::regex_match(line, dvar_line)
					&& !(remove_effects && is_script_effect_line(line, createfx_variables, referenced)))
				{
					script += line + "\n";
				}
			}

			if (source_only_calls)
			{
				ZONETOOL_WARNING("map script of \"%s\": removed %u calls to IW7 builtins that IW8 does not have", map.data(), source_only_calls);
			}

			return script;
		}

		std::string decompile_script(const std::string& name)
		{
			const auto* asset = static_cast<const ScriptFile*>(db_find_asset(ASSET_TYPE_SCRIPTFILE, name.data()));
			if (!asset || !asset->buffer || !asset->bytecode)
			{
				return {};
			}

			try
			{
				return decompile(asset);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("scriptfile \"%s\" does not decompile: %s", asset->name, e.what());
				return {};
			}
		}

		void register_script_effects(const std::string& source)
		{
			static const std::regex load_fx(R"re(\bloadfx\s*\(\s*"([^"]+)"\s*\))re", std::regex::icase);
			for (auto it = std::sregex_iterator(source.begin(), source.end(), load_fx); it != std::sregex_iterator(); ++it)
			{
				const auto path = (*it)[1].str();
				netconststrings::add_level_vfx(path);

				auto asset_name = path;
				if (asset_name.size() > 4 && utils::string::to_lower(asset_name.substr(asset_name.size() - 4)) == ".vfx")
				{
					asset_name.resize(asset_name.size() - 4);
				}

				if (auto* effect = static_cast<ParticleSystemDef*>(db_find_asset(ASSET_TYPE_VFX, asset_name.data())))
				{
					vfx::dump(effect);
				}
			}
		}

		void dump_map_script(const std::string& map, const std::string& map_script, const bool remove_effects, const bool remove_sounds)
		{
			const auto name = std::format("{}/{}.gsc", rawfile::get_map_script_folder(map), map);
			const auto source = map_script.empty() ? make_default_map_script(map) : make_map_script(map, map_script, remove_effects, remove_sounds);
			register_script_effects(source);
			std::vector<std::uint8_t> data(source.begin(), source.end());

			auto& context = target_context();
			const auto assembly = context.compiler().compile(name, data);
			const auto [bytecode, stack, devmap] = context.assembler().assemble(*assembly);
			const auto buffer = utils::compression::zlib::compress(std::string(reinterpret_cast<const char*>(stack.data), stack.size));

			target::ScriptFile script{};
			script.name = name.data();
			script.compressedLen = static_cast<int>(buffer.size());
			script.len = static_cast<int>(stack.size);
			script.bytecodeLen = static_cast<int>(bytecode.size);
			script.buffer = buffer.data();
			script.bytecode = reinterpret_cast<char*>(const_cast<std::uint8_t*>(bytecode.data));
			target::scriptfile::dump(&script);
			add_csv_row("scriptfile", name);

			material::dump_2d(static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, std::format("compass_map_{}", map).data())));

			if (const auto* loadscreen = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, std::format("loadscreen_{}", map).data())))
			{
				gfximage::dump_preview(loadscreen);
			}
		}

		std::string get_rawfile_text(const std::string& name)
		{
			const auto* asset = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, name.data()));
			return asset && asset->len ? rawfile::read_text(asset) : std::string{};
		}

		std::string get_script_text(const std::string& name)
		{
			const auto text = get_rawfile_text(name + ".gsc");
			return text.empty() ? decompile_script(name) : text;
		}

		std::unordered_map<std::string, std::string> read_effect_paths(const std::string& source)
		{
			std::unordered_map<std::string, std::string> paths;
			for (auto it = std::sregex_iterator(source.begin(), source.end(), load_fx_pattern()); it != std::sregex_iterator(); ++it)
			{
				paths[(*it)[1].str()] = (*it)[2].str();
			}

			return paths;
		}

		std::string get_stock_createfx_script(const std::string& map)
		{
			return get_script_text(std::format("{}/gen/{}_fx", rawfile::get_map_script_folder(map), map));
		}

		std::vector<createfx_oneshot> read_stock_oneshots(const std::string& source)
		{
			static const std::regex oneshot(R"re(createOneshotEffect\(\s*"([^"]+)"\s*\);\s*ent set_origin_and_angles\(\s*\(([^)]*)\)\s*,\s*\(([^)]*)\)\s*\);(?:\s*ent\.v\[\s*"fxid"\s*\]\s*=\s*"[^"]*"\s*;)?(?:\s*ent\.v\[\s*"delay"\s*\]\s*=\s*([-\d.]+)\s*;)?)re");

			std::vector<createfx_oneshot> oneshots;
			for (auto it = std::sregex_iterator(source.begin(), source.end(), oneshot); it != std::sregex_iterator(); ++it)
			{
				const auto& match = *it;
				oneshots.push_back({match[1].str(), match[2].str(), match[3].str(), match[4].matched ? match[4].str() : std::string{}});
			}

			return oneshots;
		}

		std::vector<createfx_oneshot> read_script_oneshots(const std::string& source)
		{
			static const std::regex vector_value(R"re(\(([^)]*)\))re");

			std::vector<createfx_oneshot> oneshots;
			std::string variable;
			std::smatch match;
			for (const auto& line : split_lines(source))
			{
				if (std::regex_match(line, match, script_oneshot_pattern()))
				{
					variable = match[1].str();
					oneshots.push_back({match[2].str()});
					continue;
				}

				if (oneshots.empty() || !std::regex_match(line, match, script_createfx_field_pattern()) || match[1].str() != variable)
				{
					continue;
				}

				const auto field = match[2].str();
				const auto value = match[3].str();
				std::smatch vector;
				auto& oneshot = oneshots.back();
				if (field == "origin" && std::regex_search(value, vector, vector_value))
				{
					oneshot.origin = vector[1].str();
				}
				else if (field == "angles" && std::regex_search(value, vector, vector_value))
				{
					oneshot.angles = vector[1].str();
				}
				else if (field == "delay")
				{
					oneshot.delay = value;
				}
			}

			return oneshots;
		}

		void read_vector(const std::string& text, target::vec3_t& vector)
		{
			std::sscanf(text.data(), "%f , %f , %f", &vector[0], &vector[1], &vector[2]);
		}

		bool has_unprerolled_child_effects(const ParticleSystemDef* vfx)
		{
			if (!vfx || (vfx->flags & PARTICLE_SYSTEM_DEF_FLAG_PRE_ROLL_CHILD_EFFECTS))
			{
				return false;
			}

			for (auto i = 0; i < vfx->numEmitters; i++)
			{
				const auto& emitter = vfx->emitterDefs[i];
				for (auto j = 0; j < emitter.numStates; j++)
				{
					if (emitter.stateDefs[j].flags & PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS)
					{
						return true;
					}
				}
			}

			return false;
		}

		bool convert_oneshot_effects(const std::string& map, const std::string& map_script, target::ClientSideEffects& effects, utils::memory::allocator& allocator)
		{
			const auto stock_script = get_stock_createfx_script(map);
			const auto paths = read_effect_paths(stock_script.empty() ? map_script
				: get_script_text(std::format("{}/{}_fx", rawfile::get_map_script_folder(map), map)));
			const auto oneshots = stock_script.empty() ? read_script_oneshots(map_script) : read_stock_oneshots(stock_script);

			std::vector<target::ClientOneshotEffectDef> converted;
			for (const auto& oneshot : oneshots)
			{
				const auto path = paths.find(oneshot.fx);
				auto* vfx = path != paths.end() ? static_cast<ParticleSystemDef*>(db_find_asset(ASSET_TYPE_VFX, path->second.data())) : nullptr;
				if (!vfx)
				{
					ZONETOOL_WARNING("createfx oneshot \"%s\" has no vfx", oneshot.fx.data());
					continue;
				}

				vfx::dump(vfx);

				auto& effect = converted.emplace_back();
				read_vector(oneshot.origin, effect.origin);
				read_vector(oneshot.angles, effect.angles);
				effect.radius = 0.0f; // 0 spawns at load, no spatial tree (sub_16896F0)
				const auto delay = oneshot.delay.empty() ? 0 : static_cast<int>(std::stof(oneshot.delay) * 1000.0f);
				effect.delayMsec = (delay < 0 && has_unprerolled_child_effects(vfx)) ? 0 : std::max(delay, -4000);
				effect.effect.particleSystemDef = allocator.allocate<target::ParticleSystemDef>();
				const_cast<target::ParticleSystemDef*>(effect.effect.particleSystemDef)->name = allocator.duplicate_string(vfx->name);
			}

			effects.oneshotEffectCount = static_cast<unsigned int>(converted.size());
			effects.oneshotEffects = allocator.allocate_array<target::ClientOneshotEffectDef>(converted.size());
			std::copy(converted.begin(), converted.end(), effects.oneshotEffects);
			return stock_script.empty() && !oneshots.empty();
		}

		std::string get_stock_createfx_sound_script(const std::string& map)
		{
			return get_script_text(std::format("{}/gen/{}_sound", rawfile::get_map_script_folder(map), map));
		}

		std::vector<createfx_sound> read_stock_sounds(const std::string& source)
		{
			static const std::regex statement(R"re(ent\s*=\s*create(\w+)\(([^)]*)\);)re"
				R"re(|ent set_origin_and_angles\(\s*\(([^)]*)\)\s*,\s*\(([^)]*)\)\s*\);)re"
				R"re(|ent\.v\[\s*"(\w+)"\s*\]\s*=\s*([^;]+);)re", std::regex::icase);

			std::vector<createfx_sound> sounds;
			auto is_sound = false;
			for (auto it = std::sregex_iterator(source.begin(), source.end(), statement); it != std::sregex_iterator(); ++it)
			{
				const auto& match = *it;
				if (match[1].matched)
				{
					const auto kind = utils::string::to_lower(match[1].str());
					is_sound = kind == "loopsound" || kind == "intervalsound";
					if (is_sound)
					{
						sounds.push_back({.angles = "0, 0, 0", .interval = kind == "intervalsound"});
					}
				}
				else if (!is_sound)
				{
					continue;
				}
				else if (match[3].matched)
				{
					sounds.back().origin = match[3].str();
					sounds.back().angles = match[4].str();
				}
				else
				{
					const auto field = utils::string::to_lower(match[5].str());
					const auto value = match[6].str();
					if (field == "soundalias")
					{
						sounds.back().alias = value.substr(value.find('"') + 1, value.rfind('"') - value.find('"') - 1);
					}
					else if (field == "delay_min")
					{
						sounds.back().delay_min = std::stof(value);
					}
					else if (field == "delay_max")
					{
						sounds.back().delay_max = std::stof(value);
					}
				}
			}

			return sounds;
		}

		std::vector<createfx_sound> read_generated_sounds(const std::string& source)
		{
			static const std::regex loop(R"re(\bloop_sound\(\s*"([^"]+)"\s*,\s*\(([^)]*)\)\s*\);)re");
			static const std::regex random(R"re(\brandom_sound\(\s*"([^"]+)"\s*,\s*\(([^)]*)\)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*[\d.]+\s*\);)re");

			std::vector<createfx_sound> sounds;
			for (auto it = std::sregex_iterator(source.begin(), source.end(), loop); it != std::sregex_iterator(); ++it)
			{
				sounds.push_back({(*it)[1].str(), (*it)[2].str(), "0, 0, 0", 0.0f, 0.0f, false});
			}

			for (auto it = std::sregex_iterator(source.begin(), source.end(), random); it != std::sregex_iterator(); ++it)
			{
				sounds.push_back({(*it)[1].str(), (*it)[2].str(), "0, 0, 0", std::stof((*it)[3].str()), std::stof((*it)[4].str()), true});
			}

			return sounds;
		}

		std::vector<std::string> read_function_body(const std::string& source, const std::string& name)
		{
			std::vector<std::string> body;
			auto inside = false;
			for (const auto& line : split_lines(source))
			{
				if (!inside)
				{
					inside = line == name + "()";
					continue;
				}

				if (line == "}")
				{
					break;
				}

				if (line != "{")
				{
					body.push_back(line);
				}
			}

			return body;
		}

		std::optional<std::vector<createfx_sound>> read_script_sounds(const std::string& source)
		{
			static const std::regex wait_statement(R"re(\s*wait\(?\s*[\d.]+\s*\)?\s*;\s*)re");
			static const std::regex spawn_origin(R"re(\s*(\w+)\s*=\s*spawn\(\s*"script_origin"\s*,\s*\(([^)]*)\)\s*\);\s*)re");
			static const std::regex play_loop(R"re(\s*(\w+)\s+playloopsound\(\s*"([^"]+)"\s*\);\s*)re");
			static const std::regex interval_thread(R"re(\s*level\s+thread\s+zt_interval_sound\(\s*\(([^)]*)\)\s*,\s*"([^"]+)"\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\);\s*)re");

			std::vector<createfx_sound> sounds;
			std::string variable;
			std::string origin;
			std::smatch match;
			for (const auto& line : read_function_body(source, "zt_play_map_sounds"))
			{
				if (std::regex_match(line, match, spawn_origin))
				{
					variable = match[1].str();
					origin = match[2].str();
				}
				else if (std::regex_match(line, match, play_loop) && match[1].str() == variable)
				{
					sounds.push_back({match[2].str(), origin, "0, 0, 0", 0.0f, 0.0f, false});
				}
				else if (std::regex_match(line, match, interval_thread))
				{
					sounds.push_back({match[2].str(), match[1].str(), "0, 0, 0", std::stof(match[3].str()), std::stof(match[4].str()), true});
				}
				else if (!std::regex_match(line, wait_statement))
				{
					ZONETOOL_WARNING("zt_play_map_sounds: \"%s\" is not a map sound, the sounds stay in the map script", line.data());
					return {};
				}
			}

			return sounds;
		}

		bool convert_client_sounds(const std::string& map, const std::string& map_script, target::ClientSideEffects& effects, utils::memory::allocator& allocator)
		{
			const auto stock_script = get_stock_createfx_sound_script(map);
			auto sounds = stock_script.empty() ? read_script_sounds(map_script) : read_stock_sounds(stock_script);
			if (sounds && sounds->empty())
			{
				sounds = read_generated_sounds(stock_script);
			}

			if (!sounds)
			{
				return false;
			}

			std::vector<target::ClientIntervalSoundDef> intervals;
			std::vector<target::ClientLoopSoundDef> loops;
			for (const auto& sound : *sounds)
			{
				if (sound.alias.empty())
				{
					ZONETOOL_WARNING("createfx sound at (%s) has no soundalias", sound.origin.data());
					continue;
				}

				if (sound.interval)
				{
					auto& interval = intervals.emplace_back();
					read_vector(sound.origin, interval.origin);
					read_vector(sound.angles, interval.angles);
					interval.effectSound.name = allocator.duplicate_string(sound.alias);
					interval.delayMinMsec = static_cast<int>(std::lround(sound.delay_min * 1000.0f));
					interval.delayMaxMsec = static_cast<int>(std::lround(sound.delay_max * 1000.0f));
				}
				else
				{
					auto& loop = loops.emplace_back();
					read_vector(sound.origin, loop.origin);
					read_vector(sound.angles, loop.angles);
					loop.effectSound.name = allocator.duplicate_string(sound.alias);
				}
			}

			effects.intervalSoundCount = static_cast<unsigned int>(intervals.size());
			effects.intervalSounds = allocator.allocate_array<target::ClientIntervalSoundDef>(intervals.size());
			std::copy(intervals.begin(), intervals.end(), effects.intervalSounds);
			effects.loopSoundCount = static_cast<unsigned int>(loops.size());
			effects.loopSounds = allocator.allocate_array<target::ClientLoopSoundDef>(loops.size());
			std::copy(loops.begin(), loops.end(), effects.loopSounds);
			return stock_script.empty() && !sounds->empty();
		}

		std::string_view next_token(const std::string_view source, std::size_t& pos)
		{
			while (pos < source.size() && std::isspace(static_cast<unsigned char>(source[pos])))
			{
				pos++;
			}

			if (pos >= source.size())
			{
				return {};
			}

			const auto begin = pos;
			if (source[pos] == '"')
			{
				const auto end = source.find('"', pos + 1);
				pos = end == std::string_view::npos ? source.size() : end + 1;
				return source.substr(begin, pos - begin);
			}

			if (source[pos] == '{' || source[pos] == '}')
			{
				return source.substr(pos++, 1);
			}

			while (pos < source.size() && !std::isspace(static_cast<unsigned char>(source[pos])) && source[pos] != '"')
			{
				pos++;
			}

			return source.substr(begin, pos - begin);
		}

		std::string_view unquote(const std::string_view token)
		{
			return token.size() >= 2 && token.front() == '"' ? token.substr(1, token.size() - 2) : token;
		}

		std::string read_key(const std::string_view source, std::size_t& pos)
		{
			const auto key = next_token(source, pos);
			std::uint32_t id{};
			if (key.front() == '"' || std::from_chars(key.data(), key.data() + key.size(), id).ptr != key.data() + key.size())
			{
				return std::string(unquote(key));
			}

			if (id == 0)
			{
				return std::string(unquote(next_token(source, pos)));
			}

			return source_context().token_name(id);
		}

		std::uint32_t convert_key(const std::string_view source, std::size_t& pos)
		{
			const auto name = read_key(source, pos);
			return name.starts_with("_id_") ? 0 : target_context().token_id(name);
		}

		std::vector<std::unordered_map<std::string, std::string>> read_entities(const MapEnts* asset)
		{
			std::vector<std::unordered_map<std::string, std::string>> entities;
			const std::string_view source(asset->entityString, std::strlen(asset->entityString));
			std::size_t pos{};
			for (auto token = next_token(source, pos); !token.empty(); token = next_token(source, pos))
			{
				if (token != "{")
				{
					continue;
				}

				auto& entity = entities.emplace_back();
				while (true)
				{
					auto peek = pos;
					const auto next = next_token(source, peek);
					if (next.empty() || next == "}")
					{
						pos = peek;
						break;
					}

					const auto key = read_key(source, pos);
					entity[key] = unquote(next_token(source, pos));
				}
			}

			return entities;
		}

		void make_spawn_points(const MapEnts* asset, target::SpawnPointRecordList& converted, utils::memory::allocator& allocator)
		{
			std::vector<target::SpawnPointEntityRecord> spawns;
			const auto add_spawn = [&](const std::unordered_map<std::string, std::string>& entity, const char* classname)
			{
				auto& spawn = spawns.emplace_back();
				spawn.index = static_cast<unsigned short>(spawns.size() - 1); // TODO: stock index rule unknown
				spawn.name = static_cast<target::scr_string_t>(SL_GetString(classname));
				spawn.target = static_cast<target::scr_string_t>(SL_GetString(""));
				spawn.script_noteworthy = spawn.target;
				if (const auto origin = entity.find("origin"); origin != entity.end())
				{
					std::sscanf(origin->second.data(), "%f %f %f", &spawn.origin[0], &spawn.origin[1], &spawn.origin[2]);
				}
				if (const auto angles = entity.find("angles"); angles != entity.end())
				{
					std::sscanf(angles->second.data(), "%f %f %f", &spawn.angles[0], &spawn.angles[1], &spawn.angles[2]);
				}
			};

			for (const auto& entity : read_entities(asset))
			{
				const auto targetname = entity.find("targetname");
				if (targetname == entity.end())
				{
					continue;
				}

				if (targetname->second == "default_player_start")
				{
					for (const auto* classname : {"mp_tdm_spawn_allies_start", "mp_tdm_spawn_axis_start", "mp_dm_spawn_start"})
					{
						add_spawn(entity, classname);
					}
				}
				else if (targetname->second == "player_respawn_loc")
				{
					for (const auto* classname : {"mp_tdm_spawn", "mp_dm_spawn"})
					{
						add_spawn(entity, classname);
					}
				}
			}

			ZONETOOL_INFO("mapents \"%s\": made %zu spawn points from zombies player structs", asset->name, spawns.size());
			converted.spawnsCount = static_cast<unsigned short>(spawns.size());
			converted.spawns = allocator.allocate_array<target::SpawnPointEntityRecord>(spawns.size());
			std::copy(spawns.begin(), spawns.end(), converted.spawns);
		}

		std::string convert_entity_string(const MapEnts* asset)
		{
			std::string converted;
			converted.reserve(asset->numEntityChars);

			const std::string_view source(asset->entityString, std::strlen(asset->entityString));
			const auto classname_key = target_context().token_id("classname");
			auto dropped_keys = 0u;
			std::size_t pos{};
			while (true)
			{
				const auto token = next_token(source, pos);
				if (token.empty())
				{
					break;
				}

				if (token == "{")
				{
					converted.append("{");
					std::string_view classname;
					auto has_20186 = false;
					while (true)
					{
						auto peek = pos;
						const auto next = next_token(source, peek);
						if (next.empty() || next == "}")
						{
							pos = peek;
							break;
						}

						const auto key = convert_key(source, pos);
						const auto value = unquote(next_token(source, pos));
						if (!key)
						{
							dropped_keys++;
							continue;
						}

						classname = key == classname_key ? value : classname;
						has_20186 |= key == 20186;
						converted.append(std::format(" {} \"{}\"", key, value));
					}

					if (!has_20186 && (classname == "script_struct" || classname == "script_brushmodel" || classname == "script_model"))
					{
						converted.append(" 20186 \"default\""); // TODO: stock mp_rust only, requirement unknown
					}
					converted.append(" }\n");
				}
			}

			if (dropped_keys)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u keys have no IW8 id", asset->name, dropped_keys);
			}

			return converted;
		}

		template <typename T, typename S>
		T* convert_array(const S* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate_array<T>(count);
			for (auto i = 0u; i < count; i++)
			{
				converted[i] = std::bit_cast<T>(source[i]);
			}

			return converted;
		}

		void convert_splines(const SplineRecordList& source, target::SplineRecordList& converted, utils::memory::allocator& allocator)
		{
			converted.splineCount = source.splineCount;
			converted.splines = allocator.allocate_array<target::SplinePointRecordList>(source.splineCount);
			for (auto i = 0u; i < source.splineCount; i++)
			{
				const auto& spline = source.splines[i];
				auto& result = converted.splines[i];
				result.splinePointCount = spline.splinePointCount;
				result.splineLength = spline.splineLength;
				result.splinePoints = convert_array<target::SplinePointEntityRecord>(spline.splinePoints, spline.splinePointCount, allocator);
			}
		}

		target::SpatialPartition_Population_Tree* make_leaf_tree(utils::memory::allocator& allocator)
		{
			auto* tree = allocator.allocate<target::SpatialPartition_Population_Tree>();
			tree->partitionCount = 1;
			tree->partitions = allocator.allocate<target::SpatialPartition_Population_Partition>();
			tree->extents = allocator.allocate<target::ExtentBounds>();
			return tree;
		}

		target::SpatialPartition_Population* make_empty_population(utils::memory::allocator& allocator)
		{
			auto* population = allocator.allocate<target::SpatialPartition_Population>();
			population->tree = make_leaf_tree(allocator);
			population->partitionCount = 1;
			population->buckets = allocator.allocate<target::SpatialPartition_Population_Node>();
			population->buckets->spatialNodeNext = 0xFFFFFFFF;
			return population;
		}

		target::ExtentBounds origin_bounds(const target::DynEntityDef* defs, const std::vector<unsigned int>& indices)
		{
			target::ExtentBounds bounds{};
			for (auto axis = 0; axis < 3; axis++)
			{
				bounds.mins[axis] = std::numeric_limits<float>::max();
				bounds.maxs[axis] = std::numeric_limits<float>::lowest();
			}

			for (const auto index : indices)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					bounds.mins[axis] = std::min(bounds.mins[axis], defs[index].initialPose.origin[axis]);
					bounds.maxs[axis] = std::max(bounds.maxs[axis], defs[index].initialPose.origin[axis]);
				}
			}

			return bounds;
		}

		void build_dyn_entity_tree(target::DynEntityDef* defs, std::vector<unsigned int> indices, const target::ExtentBounds* cell,
			const unsigned int split_axes, dyn_entity_tree& tree)
		{
			const auto node = static_cast<unsigned int>(tree.partitions.size());
			auto bounds = origin_bounds(defs, indices);
			for (auto axis = 0; axis < 3; axis++)
			{
				if (split_axes & (1 << axis))
				{
					bounds.mins[axis] = cell->mins[axis];
					bounds.maxs[axis] = cell->maxs[axis];
				}
			}

			tree.partitions.emplace_back();
			tree.extents.push_back(bounds);

			if (indices.size() <= 32)
			{
				tree.partitions[node].axis = 3;
				for (const auto index : indices)
				{
					defs[index].spatialPartitionIndex = node;
				}

				std::sort(indices.begin(), indices.end());
				tree.leaves.push_back(std::move(indices));
				tree.leaf_partitions.push_back(node);
				return;
			}

			auto axis = 0u;
			for (auto a = 1u; a < 3; a++)
			{
				if (bounds.maxs[a] - bounds.mins[a] > bounds.maxs[axis] - bounds.mins[axis])
				{
					axis = a;
				}
			}

			std::sort(indices.begin(), indices.end(), [&](const unsigned int a, const unsigned int b)
			{
				return defs[a].initialPose.origin[axis] < defs[b].initialPose.origin[axis];
			});

			const auto middle = indices.begin() + indices.size() / 2;
			const auto dist = (defs[*(middle - 1)].initialPose.origin[axis] + defs[*middle].initialPose.origin[axis]) * 0.5f;
			auto left = bounds;
			auto right = bounds;
			left.maxs[axis] = dist;
			right.mins[axis] = dist;

			build_dyn_entity_tree(defs, {indices.begin(), middle}, &left, split_axes | (1 << axis), tree);
			tree.partitions[node].dist = dist;
			tree.partitions[node].axis = axis;
			tree.partitions[node].rightChild = static_cast<unsigned int>(tree.partitions.size());
			build_dyn_entity_tree(defs, {middle, indices.end()}, &right, split_axes | (1 << axis), tree);
		}

		target::SpatialPartition_Population* make_population(const dyn_entity_tree& tree, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(tree.partitions.size());
			auto* population = allocator.allocate<target::SpatialPartition_Population>();
			population->tree = allocator.allocate<target::SpatialPartition_Population_Tree>();
			population->tree->partitionCount = count;
			population->tree->partitions = allocator.allocate_array<target::SpatialPartition_Population_Partition>(count);
			population->tree->extents = allocator.allocate_array<target::ExtentBounds>(count);
			std::copy(tree.partitions.begin(), tree.partitions.end(), population->tree->partitions);
			std::copy(tree.extents.begin(), tree.extents.end(), population->tree->extents);
			population->partitionCount = count;
			population->buckets = allocator.allocate_array<target::SpatialPartition_Population_Node>(count);
			for (auto i = 0u; i < count; i++)
			{
				population->buckets[i].spatialNodeNext = 0xFFFFFFFF;
			}

			return population;
		}

		target::SpatialPartition_TransientPopulation* make_transient_population(const dyn_entity_tree& tree, utils::memory::allocator& allocator)
		{
			auto* population = allocator.allocate<target::SpatialPartition_TransientPopulation>();
			const auto count = static_cast<unsigned int>(tree.leaves.size());
			if (!count)
			{
				return population;
			}

			population->partitionCount = count;
			population->partitionIds = allocator.allocate_array<unsigned int>(count);
			population->buckets = allocator.allocate_array<target::SpatialPartition_Population_Node>(count);
			population->bucketTails = allocator.allocate_array<target::SpatialPartition_Population_Node>(count);
			for (auto i = 0u; i < count; i++)
			{
				population->partitionIds[i] = tree.leaf_partitions[i];
				population->buckets[i].spatialNodeNext = tree.leaves[i].back();
				population->bucketTails[i].spatialNodeNext = tree.leaves[i].front();
				population->currentPopulation += static_cast<unsigned int>(tree.leaves[i].size());
			}

			return population;
		}

		void link_dyn_entity_leaves(target::DynEntityDef* defs, const dyn_entity_tree& tree)
		{
			for (const auto& leaf : tree.leaves)
			{
				auto next = 0xFFFFFFFF;
				for (const auto index : leaf)
				{
					defs[index].spatialNode.spatialNodeNext = next;
					next = index;
				}
			}
		}

		void convert_dyn_entities(const MapEnts* asset, target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			std::vector<const DynEntityDef*> clutter;
			for (auto i = 0u; i < asset->dynEntCount[0]; i++)
			{
				const auto& def = asset->dynEntDefList[0][i];
				if (def.type == DYNENT_TYPE_CLUTTER && def.baseModel)
				{
					clutter.push_back(&def);
				}
			}

			if (clutter.empty())
			{
				return;
			}

			const auto count = static_cast<unsigned int>(clutter.size());
			auto* list = allocator.allocate<target::DynEntityList>();
			list->name = "dynentitylist0";
			list->dynEntCount[0] = count;
			list->dynEntCountTotal = count;
			list->dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(count);
			list->dynEntNoSpatialList.spatialNodeNext = 0xFFFFFFFF;
			list->dynEntNoSpatialListTail.spatialNodeNext = 0xFFFFFFFF;

			for (auto i = 0u; i < count; i++)
			{
				const auto& source = *clutter[i];
				auto& def = list->dynEntDefList[0][i];
				const auto body_count = xmodel::dynamic_body_count(source.baseModel);
				const auto part_count = xmodel::rigid_part_count(source.baseModel);

				auto* model = allocator.allocate<target::XModel>();
				model->name = source.baseModel->name;
				def.baseModel = model;
				std::memcpy(&def.initialPose, &source.initialPose, sizeof(def.initialPose));
				def.type = target::DYNENT_TYPE_CLUTTER;
				def.clientId[0] = 0xFFFF;
				def.clientId[1] = 0xFFFF;
				def.physicsAssetRigidBodiesCount = static_cast<char>(std::max(body_count, part_count));
				def.spawnActive = source.spawnActive;
				def.noPhysics = source.noPhysics;
				def.distantShadows = source.distantShadows;
				def.noSpotShadows = source.noSpotShadows;
				def.collisionFlags = 2;

				if (!body_count)
				{
					ZONETOOL_WARNING("dynent \"%s\": physics asset is not converted, the dynent is static", model->name);
				}
				else if (part_count > body_count)
				{
					ZONETOOL_WARNING("dynent \"%s\": %zu model parts for %zu physics bodies", model->name, part_count, body_count);
				}

				converted->dynEntMaxPosePartCount = std::max(converted->dynEntMaxPosePartCount, def.physicsAssetRigidBodiesCount);
				converted->dynEntsWithExtraPosePartsCount += def.physicsAssetRigidBodiesCount > 1;
			}

			std::vector<unsigned int> indices(count);
			std::iota(indices.begin(), indices.end(), 0u);
			dyn_entity_tree tree;
			build_dyn_entity_tree(list->dynEntDefList[0], std::move(indices), nullptr, 0, tree);
			link_dyn_entity_leaves(list->dynEntDefList[0], tree);

			list->dynEntSpatialPopulation[0] = make_transient_population(tree, allocator);
			list->dynEntSpatialPopulation[1] = allocator.allocate<target::SpatialPartition_TransientPopulation>();
			converted->dynEntSpatialPopulation[0] = make_population(tree, allocator);

			converted->dynEntCount[0] = count;
			converted->dynEntCountTotal = count;
			converted->dynEntityListsCount = 1;
			converted->dynEntListIds = allocator.allocate<target::DynEntityListId>();
			converted->dynEntMaxClientHistoryCount = 10000;

			target::dyn_entity_list::dump(list);
			add_csv_row("dynentitylist", list->name);
		}

		void add_edge(target::MapEdgeList* list, const std::array<float, 3>& start, const std::array<float, 3>& end,
			const float adjacent_normal, const std::uint16_t open_angle)
		{
			auto& edge = list->edges[list->numEdges];
			auto& metadata = list->edgeMetadata[list->numEdges];
			for (auto axis = 0; axis < 3; axis++)
			{
				edge[0].v[axis] = start[axis];
				edge[1].v[axis] = end[axis];
				list->mins[axis] = std::min({list->mins[axis], start[axis] - 1.0f, end[axis] - 1.0f});
				list->maxs[axis] = std::max({list->maxs[axis], start[axis] + 1.0f, end[axis] + 1.0f});
			}

			metadata.packedAdjacentNormal = adjacent_normal;
			metadata.packedOpenAngle = open_angle;
			metadata.flags = 1 << target::EDGE_QUERY_LADDER;
			list->numEdges++;
		}

		target::PMROctreeMetadata* make_root_octree(const target::MapEdgeList* list, const unsigned char bucket, utils::memory::allocator& allocator)
		{
			auto* octree = allocator.allocate<target::PMROctreeMetadata>();
			float center[3]{};
			auto half_width = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto min = list->mins[axis] + 1.0f;
				const auto max = list->maxs[axis] - 1.0f;
				center[axis] = (min + max) * 0.5f;
				half_width = std::max(half_width, (max - min) * 0.5f);
			}
			half_width += 1.0f;

			for (auto depth = 0; depth < 16; depth++)
			{
				const auto width = half_width / static_cast<float>(1 << depth);
				octree->nodeHalfWidth[depth] = {{width, width, width, 0.0f}};
				octree->nodeBoundingRadiusSq[depth] = 3.0f * width * width;
			}

			octree->minExtent = {{center[0] - half_width, center[1] - half_width, center[2] - half_width, -half_width}};
			octree->rootNode.flags = 6; // leaf with an edge table
			octree->rootNode.qEdgeTableIndex = 0;
			octree->rootNode.qEdgeTableCount = list->numEdges;
			octree->edgeBucket = bucket;
			octree->flags = 3;
			return octree;
		}

		target::MapEdgeList* make_ladder_edge_list(const char* name, const std::vector<havok::ladder>& ladders, utils::memory::allocator& allocator)
		{
			auto* list = allocator.allocate<target::MapEdgeList>();
			list->name = allocator.duplicate_string(name);
			for (auto axis = 0; axis < 3; axis++)
			{
				list->mins[axis] = std::numeric_limits<float>::max();
				list->maxs[axis] = std::numeric_limits<float>::lowest();
			}

			const auto edge_count = static_cast<unsigned int>(ladders.size() * 2);
			list->edges = allocator.allocate_array<target::float4[2]>(edge_count);
			list->edgeMetadata = allocator.allocate_array<target::FlaggedEdgeMetadata>(edge_count);
			const auto open_angle = half_float::half_to_float(14740);
			for (const auto& ladder : ladders)
			{
				const auto& bottom = ladder.bottom;
				const std::array<float, 3> top{bottom[0], bottom[1], bottom[2] + ladder.height};
				const auto yaw = std::atan2(ladder.facing[1], ladder.facing[0]);
				auto adjacent_normal = yaw - open_angle * 0.5f;
				if (adjacent_normal <= -std::numbers::pi_v<float>)
				{
					adjacent_normal += 2.0f * std::numbers::pi_v<float>;
				}
				add_edge(list, bottom, top, adjacent_normal, 14740);

				const auto half_width = ladder.width * 0.5f;
				const std::array<float, 2> across{-ladder.facing[1] * half_width, ladder.facing[0] * half_width};
				add_edge(list, {top[0] - across[0], top[1] - across[1], top[2]}, {top[0] + across[0], top[1] + across[1], top[2]}, 0.0f, 15944);
			}

			list->valid = true;
			list->staticQueryTypes = 1 << target::EDGE_QUERY_LADDER;
			list->numStaticEdges = list->numEdges;

			list->numEdgeOctrees = 1;
			list->edgeOctrees = make_root_octree(list, target::EDGE_QUERY_LADDER, allocator);
			list->numEdgeIndices = list->numEdges;
			list->edgeIndices = allocator.allocate_array<unsigned int>(list->numEdges);
			for (auto i = 0u; i < list->numEdges; i++)
			{
				list->edgeIndices[i] = i;
			}

			list->numEdgeAdjacencyMetadata = list->numEdges;
			list->edgeAdjacencyMetadata = allocator.allocate_array<target::EdgeAdjacencyMetadata>(list->numEdges);
			return list;
		}

		void convert_ladders(const MapEnts* asset, target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			const auto* clip = static_cast<const clipMap_t*>(db_find_asset(ASSET_TYPE_CLIPMAP, asset->name));
			if (!clip)
			{
				return;
			}

			const auto ladders = havok::find_ladders(std::string_view(clip->havokWorldShapeData, clip->havokWorldShapeDataSize));
			if (ladders.empty())
			{
				return;
			}

			auto* list = make_ladder_edge_list(std::format("{}_edgelist", filesystem::get_fastfile()).data(), ladders, allocator);
			converted->edgeListUsedQueryTypes = list->staticQueryTypes;
			converted->numEdgeLists = 1;
			converted->edgeLists = allocator.allocate_array<target::MapEdgeList*>(1);
			converted->edgeLists[0] = list;

			converted->edgeListSpatialTree = allocator.allocate<target::SpatialPartition_Tree>();
			converted->edgeListSpatialTree->alwaysListLength = 1;
			converted->edgeListSpatialTree->alwaysList = allocator.allocate_array<unsigned int>(1);

			target::map_edge_list::dump(list);
			ZONETOOL_INFO("Converted %zu ladders of \"%s\" to edges", ladders.size(), asset->name);
		}

		const PhysicsAsset* make_brush_model_physics_asset(const char* name, utils::memory::allocator& allocator)
		{
			const auto data = zonetool::iw7::havok::builder::build_physics_asset({});
			const auto physics = allocator.allocate<PhysicsAsset>();
			physics->name = name;
			physics->havokDataSize = static_cast<unsigned int>(data.size());
			physics->havokData = allocator.allocate_array<char>(data.size());
			std::memcpy(physics->havokData, data.data(), data.size());
			return physics;
		}

		target::PhysicsAsset* convert_brush_model_physics_asset(const PhysicsAsset* physics, utils::memory::allocator& allocator)
		{
			if (physics && !physics->havokData)
			{
				physics = make_brush_model_physics_asset(physics->name, allocator); // asset is not in the loaded zones
			}

			return xmodel::dump_physics_asset(physics, allocator);
		}

		void convert_submodels(const MapEnts* asset, target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			std::unordered_map<const PhysicsAsset*, target::PhysicsAsset*> physics_assets;
			converted->numSubModels = asset->numSubModels;
			converted->cmodels = allocator.allocate_array<target::cmodel_t>(asset->numSubModels);
			for (auto i = 0u; i < asset->numSubModels; i++)
			{
				const auto& model = asset->cmodels[i];
				auto& cmodel = converted->cmodels[i];
				cmodel.bounds = std::bit_cast<target::Bounds>(model.bounds);
				cmodel.radius = model.radius;
				cmodel.physicsShapeOverrideIdx = model.physicsShapeOverrideIdx;
				if (model.physicsAsset && !physics_assets.contains(model.physicsAsset))
				{
					physics_assets[model.physicsAsset] = convert_brush_model_physics_asset(model.physicsAsset, allocator);
				}

				cmodel.physicsAsset = model.physicsAsset ? physics_assets[model.physicsAsset] : nullptr;
				cmodel.navObstacleIdx = model.navObstacleIdx;
				cmodel.edgeFirstIndex = model.edgeFirstIndex;
			}

			const auto* clip = static_cast<const clipMap_t*>(db_find_asset(ASSET_TYPE_CLIPMAP, asset->name));
			if (!clip)
			{
				ZONETOOL_WARNING("mapents \"%s\": no clipmap, the map_ents shape list is not converted", asset->name);
				return;
			}

			const auto shape_data = havok::convert_ents_shape_list(std::string_view(asset->havokEntsShapeData, asset->havokEntsShapeDataSize),
				std::string_view(clip->havokWorldShapeData, clip->havokWorldShapeDataSize));
			converted->havokEntsShapeDataSize = static_cast<unsigned int>(shape_data.size());
			converted->havokEntsShapeData = allocator.allocate_array<char>(shape_data.size());
			std::memcpy(converted->havokEntsShapeData, shape_data.data(), shape_data.size());
		}
	}

	void convert_triggers(const MapTriggers& source, target::MapTriggers& converted, utils::memory::allocator& allocator)
	{
		converted.count = source.count;
		converted.models = allocator.allocate_array<target::TriggerModel>(source.count);
		for (auto i = 0u; i < source.count; i++)
		{
			const auto& model = source.models[i];
			auto& result = converted.models[i];
			result.contents = model.contents;
			result.hullCount = model.hullCount;
			result.firstHull = model.firstHull;
			result.windingCount = model.windingCount;
			result.firstWinding = model.firstWinding;
			result.flags = model.flags;
			result.physicsShapeOverrideIdx = 0xFFFF; // TODO: trigger shapes are not referenced
		}

		converted.hullCount = source.hullCount;
		converted.hulls = convert_array<target::TriggerHull>(source.hulls, source.hullCount, allocator);
		converted.slabCount = source.slabCount;
		converted.slabs = convert_array<target::TriggerSlab>(source.slabs, source.slabCount, allocator);
		converted.windingCount = source.windingCount;
		converted.windings = convert_array<target::TriggerWinding>(source.windings, source.windingCount, allocator);
		converted.windingPointCount = source.windingPointCount;
		converted.windingPoints = convert_array<target::TriggerWindingPoint>(source.windingPoints, source.windingPointCount, allocator);
	}

	void convert_client_triggers(const ClientTriggers& source, target::ClientTriggers& converted, utils::memory::allocator& allocator)
	{
		const auto count = source.trigger.count;
		if (!count)
		{
			return;
		}

		auto& trigger = converted.trigger;
		trigger.count = count;
		trigger.models = allocator.allocate_array<target::ClientTriggerModel>(count);
		trigger.hullCount = source.trigger.hullCount;
		trigger.hulls = allocator.allocate_array<target::ClientTriggerHull>(source.trigger.hullCount);
		trigger.slabCount = source.trigger.slabCount;
		trigger.slabs = convert_array<target::TriggerSlab>(source.trigger.slabs, source.trigger.slabCount, allocator);

		const auto map = filesystem::get_fastfile();
		converted.triggerType = allocator.allocate_array<unsigned short>(count);
		converted.priority = allocator.allocate_array<float>(count);
		converted.detailSoundBank = allocator.allocate_array<target::SndBankTransient*>(count);
		converted.parent = allocator.allocate_array<short>(count);
		converted.spatialTree = allocator.allocate<target::SpatialPartition_Tree>();
		converted.spatialTree->alwaysListLength = count;
		converted.spatialTree->alwaysList = allocator.allocate_array<unsigned int>(count);
		for (auto i = 0u; i < count; i++)
		{
			const auto& model = source.trigger.models[i];
			trigger.models[i].hullCount = model.hullCount;
			trigger.models[i].firstHull = model.firstHull;
			trigger.models[i].flags = model.flags;
			for (auto j = 0u; j < model.hullCount; j++)
			{
				const auto& hull = source.trigger.hulls[model.firstHull + j];
				auto& result = trigger.hulls[model.firstHull + j];
				result.triggerSpaceBounds = std::bit_cast<target::Bounds>(hull.bounds);
				for (auto axis = 0; axis < 3; axis++)
				{
					result.triggerSpaceBounds.midPoint[axis] -= source.origins[i][axis];
				}

				result.slabCount = hull.slabCount;
				result.firstSlab = hull.firstSlab;
			}

			const auto audio = source.audioTriggers[i];
			converted.triggerType[i] = source.triggerType[i];
			converted.priority[i] = audio >= 0 && source.triggerString + audio != map ? 50.0f : 0.0f; // stock priorities
			converted.parent[i] = -1;
			converted.spatialTree->alwaysList[i] = i;
		}

		converted.triggerStringLength = source.triggerStringLength;
		converted.triggerString = source.triggerString;
		converted.visionSetTriggers = source.visionSetTriggers;
		converted.origins = reinterpret_cast<target::vec3_t*>(source.origins);
		converted.scriptDelay = source.scriptDelay;
		converted.audioTriggers = source.audioTriggers;
		converted.blendLookup = source.blendLookup;
		converted.npcTriggers = source.npcTriggers;
		converted.audioStateIds = source.audioStateIds;
		converted.audioRvbPanInfo = convert_array<target::CTAudRvbPanInfo>(source.audioRvbPanInfo, count, allocator);
		converted.linkTo = allocator.allocate_array<target::ClientEntityLinkToDef*>(count);
		for (auto i = 0u; i < count; i++)
		{
			converted.linkTo[i] = source.linkTo && source.linkTo[i] ? convert_array<target::ClientEntityLinkToDef>(source.linkTo[i], 1, allocator) : nullptr;
		}
	}

	void convert_scriptables(const ScriptableMapEnts& source, target::ScriptableMapEnts& converted, utils::memory::allocator& allocator)
	{
		std::vector<std::pair<const ScriptableInstance*, const ScriptableDef*>> server_instances;
		std::vector<std::pair<const ScriptableInstance*, const ScriptableDef*>> client_instances;
		for (auto i = 0u; i < source.totalInstanceCount; i++)
		{
			const auto& instance = source.instances[i];
			if (const auto def = scriptable::dump_used(instance.contextHeader.context.def))
			{
				auto& instances = (def->flags & SCRIPTABLE_DEFFLAG_SERVER_INSTANCE) ? server_instances : client_instances;
				instances.emplace_back(&instance, def);
			}
		}

		converted.serverInstanceCount = static_cast<unsigned int>(server_instances.size());
		converted.mapInstanceCount = static_cast<unsigned int>(server_instances.size() + client_instances.size());
		converted.mapInstances = allocator.allocate_array<target::ScriptableInstance>(converted.mapInstanceCount);

		auto index = 0u;
		for (const auto* instances : {&server_instances, &client_instances})
		{
			for (const auto& [instance, def] : *instances)
			{
				const auto& context = instance->contextHeader.context;
				auto& result = converted.mapInstances[index++];
				const auto initial_def = allocator.allocate<target::ScriptableDef>();
				initial_def->name = def->name;
				result.initialDef = initial_def;
				std::memcpy(result.initialOrigin, context.initialOrigin, sizeof(result.initialOrigin));
				std::memcpy(result.initialAngles, context.initialAngles, sizeof(result.initialAngles));
				result.classname = static_cast<target::scr_string_t>(SL_GetString(std::format("scriptable_{}", def->name).data()));
				result.targetname = static_cast<target::scr_string_t>(instance->targetname);
			}
		}

		for (const auto& [instance, def] : server_instances)
		{
			converted.serverFixedPartCount += def->partCount; // TODO: inferred from stock count
		}
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;

		auto* converted = allocator.allocate<target::MapEnts>();
		converted->name = asset->name;
		auto entity_string = convert_entity_string(asset);
		converted->entityString = entity_string.data();
		converted->numEntityChars = static_cast<int>(entity_string.size() + 1);

		convert_triggers(asset->trigger, converted->trigger, allocator);
		convert_client_triggers(asset->clientTrigger, converted->clientTrigger, allocator);

		converted->clientTriggerBlend.numClientTriggerBlendNodes = asset->clientTriggerBlend.numClientTriggerBlendNodes;
		converted->clientTriggerBlend.blendNodes = convert_array<target::ClientTriggerBlendNode>(asset->clientTriggerBlend.blendNodes,
			asset->clientTriggerBlend.numClientTriggerBlendNodes, allocator);

		if (asset->spawnList.spawnsCount)
		{
			converted->spawnList.spawnsCount = asset->spawnList.spawnsCount;
			converted->spawnList.spawns = convert_array<target::SpawnPointEntityRecord>(asset->spawnList.spawns, asset->spawnList.spawnsCount, allocator);
		}
		else
		{
			make_spawn_points(asset, converted->spawnList, allocator);
		}
		convert_splines(asset->splineList, converted->splineList, allocator);

		for (const auto& entity : read_entities(asset))
		{
			if (const auto model = entity.find("model"); model != entity.end() && !model->second.starts_with('*'))
			{
				netconststrings::add_level_model(model->second);
			}
		}

		convert_submodels(asset, converted, allocator);
		convert_ladders(asset, converted, allocator);

		for (auto& population : converted->dynEntSpatialPopulation)
		{
			population = make_empty_population(allocator);
		}

		convert_dyn_entities(asset, converted, allocator);
		convert_scriptables(asset->scriptableMapEnts, converted->scriptableMapEnts, allocator);
		converted->scriptableMapEnts.spatialPopulationTree = make_leaf_tree(allocator); // TODO: scriptable spatial population

		const auto map = filesystem::get_fastfile();
		const auto map_script = decompile_script(std::format("scripts/mp/maps/{}/{}", map, map));
		const auto script_effects = convert_oneshot_effects(map, map_script, converted->clientSideEffects, allocator); // TODO: reactive ents are not baked
		const auto script_sounds = convert_client_sounds(map, map_script, converted->clientSideEffects, allocator);
		const auto& effects = converted->clientSideEffects;
		converted->createFxEffectTotal = effects.oneshotEffectCount + effects.exploderCount + effects.intervalSoundCount + effects.loopSoundCount + effects.reactiveEntCount;

		target::map_ents::dump(converted);
		add_csv_row("map_ents", asset->name);

		dump_map_script(map, map_script, script_effects, script_sounds);
	}
}
