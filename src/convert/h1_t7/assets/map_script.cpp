#include <std_include.hpp>
#include "map_script.hpp"

#include <utils/compression.hpp>

#include <xsk/gsc/engine/h1.hpp>
#undef CONST // winnt.h macro, clashes with the arc token kind
#include <xsk/arc/engine/t7.hpp>

namespace zonetool::h1::converter::t7::map_script
{
	namespace
	{
		namespace target = zonetool::t7;

		xsk::gsc::h1::context& get_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();

			return *context;
		}

		std::string get_script_name(const ScriptFile* asset)
		{
			const std::string name = asset->name ? asset->name : "";
			const auto is_token = !name.empty() && std::ranges::all_of(name, [](const unsigned char c) { return std::isdigit(c); });
			return is_token ? get_context().token_name(std::strtoul(name.data(), nullptr, 10)) : name;
		}

		std::string decompile(const ScriptFile* asset)
		{
			auto& context = get_context();
			const auto stack = utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			const auto assembly = context.disassembler().disassemble(std::vector<std::uint8_t>(asset->bytecode, asset->bytecode + asset->bytecodeLen),
				std::vector<std::uint8_t>(stack.begin(), stack.end()));
			const auto text = context.printer().print(*context.decompiler().decompile(*assembly));
			return {text.begin(), text.end()};
		}

		void write_script(const std::string& name, const std::string& source, const xsk::arc::instance instance)
		{
			xsk::arc::t7::context context(instance);
			context.init(xsk::arc::build::prod, [](const std::string& include) -> std::vector<std::uint8_t>
			{
				throw std::runtime_error(std::format("script include \"{}\" is not available", include));
			});

			std::vector<std::uint8_t> data(source.begin(), source.end());
			const auto [bytecode, map] = context.assembler().assemble(*context.compiler().compile(name, data), name);
			std::vector<std::uint8_t> buffer(bytecode.data, bytecode.data + bytecode.size);
			target::ScriptParseTree tree{};
			tree.name = name.data();
			tree.len = static_cast<std::int32_t>(buffer.size());
			tree.buffer = buffer.data();
			write_asset(target::ASSET_TYPE_SCRIPTPARSETREE, &tree, name);
		}

		std::string find_minimap_range(const std::string& source)
		{
			static const std::regex range(R"re(setdvar\(\s*"compassmaxrange",\s*"(\d+)"\s*\))re", std::regex::icase);
			std::smatch match;
			return std::regex_search(source, match, range) ? match[1].str() : "2100"; // stock maps
		}
	}

	std::string read(const std::string& name)
	{
		const ScriptFile* found = nullptr;
		db_enum_assets(ASSET_TYPE_SCRIPTFILE, [&](void* header)
		{
			const auto* script = static_cast<const ScriptFile*>(header);
			if (get_script_name(script) == name)
			{
				found = script;
			}
		});

		if (!found)
		{
			return {};
		}

		try
		{
			return decompile(found);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("script \"%s\" is not readable: %s", name.data(), e.what());
			return {};
		}
	}

	void dump(const map_source& map)
	{
		const auto source = read("maps/mp/" + map.name);
		if (source.empty())
		{
			ZONETOOL_WARNING("map script \"%s\": the MWR script is not found, the minimap range is the one of stock maps", map.name.data());
		}

		const auto server = std::format(R"(#using scripts\codescripts\struct;
#using scripts\shared\util_shared;
#using scripts\mp\_load;
#using scripts\mp\_util;
#using scripts\shared\compass;

#namespace {0};

function main()
{{
	load::main();
	compass::setupMiniMap( "compass_map_{0}" );
	SetDvar( "compassmaxrange", "{1}" );
	SetDvar( "doublejump_enabled", 0 );
	SetDvar( "wallrun_enabled", 0 );
}}
)", map.name, find_minimap_range(source));
		const auto client = std::format(R"(#using scripts\codescripts\struct;
#using scripts\shared\util_shared;
#using scripts\mp\_load;
#using scripts\mp\_util;

#namespace {0};

function main()
{{
	load::main();
}}
)", map.name);

		try
		{
			write_script(std::format("scripts/mp/{}.gsc", map.name), server, xsk::arc::instance::server);
			write_script(std::format("scripts/mp/{}.csc", map.name), client, xsk::arc::instance::client);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("map script \"%s\": %s", map.name.data(), e.what());
		}
	}
}
