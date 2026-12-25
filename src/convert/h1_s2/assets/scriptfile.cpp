#include <std_include.hpp>

#include "../include.hpp"
#include "scriptfile.hpp"
#include "material.hpp"
#include "scriptfile/fog.hpp"
#include "common/stock_zone.hpp"

#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::h1::converter::s2::scriptfile
{
	namespace
	{
		std::unordered_map<std::string, std::string> zone_scripts;
		std::unordered_map<std::string, std::string> extra_scripts;

		std::string convert_name(std::string name)
		{
			if (utils::string::is_numeric(name))
			{
				const auto token = h1_context().token_name(std::atoi(name.data()));
				if (!token.starts_with("_id_"))
				{
					name = token;
				}
			}

			return name + ".gsc";
		}

		std::string decompile(const ScriptFile* asset)
		{
			auto& context = h1_context();
			const auto stack = utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			const auto assembly = context.disassembler().disassemble(
				std::vector<std::uint8_t>{asset->bytecode, asset->bytecode + asset->bytecodeLen},
				std::vector<std::uint8_t>{stack.begin(), stack.end()});

			const auto tree = context.decompiler().decompile(*assembly);
			const auto source = context.printer().print(*tree);
			return {source.begin(), source.end()};
		}

		std::string replace_removed_builtins(const std::string& source)
		{
			static const std::regex is_using_hdr(R"(\bisusinghdr\s*\(\s*\))");
			return std::regex_replace(source, is_using_hdr, "1");
		}

		std::optional<std::string> make_s2_art_script(const std::string& name)
		{
			constexpr std::string_view prefix = "maps/createart/";
			constexpr std::string_view suffix = "_art.gsc";
			if (!name.starts_with(prefix) || !name.ends_with(suffix))
			{
				return {};
			}

			const auto map = name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{}_fog_hdr::setupfog();\n}}\n", map);
		}

		std::string add_generated_functions(std::string script, const std::string& source)
		{
			static const std::regex thread_call(R"re(\n\s*level thread (zt_\w+)\(\s*\);)re");
			static const std::regex function_start(R"re((?:^|\n)(zt_\w+)\(\)\r?\n\{)re");

			std::string calls;
			for (std::sregex_iterator it(source.begin(), source.end(), thread_call), end; it != end; ++it)
			{
				calls += std::format("    level thread {}();\n", (*it)[1].str());
			}

			std::string functions;
			for (std::sregex_iterator it(source.begin(), source.end(), function_start), end; it != end; ++it)
			{
				const auto start = static_cast<std::size_t>(it->position() + (source[it->position()] == '\n' ? 1 : 0));
				const auto close = source.find("\n}", start);
				if (close != std::string::npos)
				{
					functions += "\n" + source.substr(start, close + 2 - start) + "\n";
				}
			}

			if (calls.empty() || functions.empty())
			{
				return script;
			}

			script.insert(script.rfind("}"), calls);
			return script + functions;
		}

		std::optional<std::string> make_s2_map_script(const std::string& name, const std::string& source)
		{
			const auto map = filesystem::get_fastfile();
			if (name != std::format("maps/mp/{}.gsc", map))
			{
				return {};
			}

			if (source.find("\nmap_main()") != std::string::npos)
			{
				static const std::regex ambient_play(R"(\bambientplay\s*\()");
				return std::regex_replace(replace_removed_builtins(source), ambient_play, "_func_11A(");
			}

			const auto script = make_map_setup_script(map, source, {.ambient_play = "_func_11A", .keep_dvars = false}); // ambientplay (0x140514B40)
			return add_generated_functions(script, source);
		}

		std::vector<std::string> find_referenced_scripts(const std::string& source)
		{
			static const std::regex reference(R"re((\w+(?:\\\w+)+)\s*(?:::|;))re");

			std::vector<std::string> scripts;
			for (std::sregex_iterator it(source.begin(), source.end(), reference), end; it != end; ++it)
			{
				auto name = utils::string::to_lower((*it)[1].str());
				std::ranges::replace(name, '\\', '/');
				scripts.emplace_back(std::move(name));
			}

			return scripts;
		}

		bool is_map_script(const std::string& name)
		{
			return std::filesystem::path(name).stem().string().starts_with(filesystem::get_fastfile());
		}

		void add_referenced_scripts(const std::string& script, const std::string& source, std::unordered_set<std::string>& visited)
		{
			for (const auto& reference : find_referenced_scripts(source))
			{
				const auto name = reference + ".gsc";
				if (stock_zone::common_scripts().contains(reference) || stock_zone::common_rawfiles().contains(name) || !visited.insert(name).second)
				{
					continue;
				}

				if (const auto zone_script = zone_scripts.find(name); zone_script != zone_scripts.end())
				{
					add_referenced_scripts(name, zone_script->second, visited);
				}
				else if (const auto extra_script = extra_scripts.find(name); extra_script != extra_scripts.end())
				{
					add_csv_row("rawfile", name);
					add_referenced_scripts(name, extra_script->second, visited);
				}
				else
				{
					ZONETOOL_WARNING("script \"%s\" uses \"%s\", S2 and the map zone do not have it", script.data(), name.data());
				}
			}
		}

		void dump_minimap(const std::string& source)
		{
			static const std::regex setup_minimap(R"re(\bsetupminimap\s*\(\s*"([^"]+)")re");
			std::smatch match;
			if (std::regex_search(source, match, setup_minimap))
			{
				material::dump_minimap(match[1].str());
			}
		}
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

	std::string patch(const std::string& name, const std::string& source)
	{
		if (const auto art = make_s2_art_script(name))
		{
			return *art;
		}

		dump_minimap(source);
		if (const auto map_script = make_s2_map_script(name, source))
		{
			return *map_script;
		}

		const auto result = replace_removed_builtins(source);
		return name.starts_with("maps/createart/") && name.ends_with("_fog_hdr.gsc") ? convert_fog_file(result) : result;
	}

	void add_zone_script(const std::string& name, const std::string& source)
	{
		zone_scripts.insert_or_assign(utils::string::to_lower(name), source);
	}

	void dump(ScriptFile* asset)
	{
		if (!asset->buffer || !asset->bytecode)
		{
			return;
		}

		const auto name = convert_name(asset->name);
		if (zonetool::h1::db_find_x_asset_header_safe(ASSET_TYPE_RAWFILE, name).rawfile)
		{
			return;
		}

		std::string source;
		if (!make_s2_art_script(name))
		{
			try
			{
				source = decompile(asset);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("scriptfile \"%s\" does not decompile: %s", asset->name, e.what());
				return;
			}
		}

		source = patch(name, source);

		write_file(name, source);

		if (is_map_script(name))
		{
			add_csv_row("rawfile", name);
			add_zone_script(name, source);
		}
		else
		{
			extra_scripts.insert_or_assign(utils::string::to_lower(name), source);
		}
	}

	void finish()
	{
		std::unordered_set<std::string> visited;
		for (const auto& [name, source] : zone_scripts)
		{
			if (is_map_script(name) && visited.insert(name).second)
			{
				add_referenced_scripts(name, source, visited);
			}
		}

		zone_scripts.clear();
		extra_scripts.clear();
	}
}
