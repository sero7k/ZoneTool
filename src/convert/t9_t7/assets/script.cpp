#include <std_include.hpp>

#include "../include.hpp"
#include "script.hpp"

#undef CONST // winnt.h macro, clashes with the arc token kind
#include <xsk/arc/engine/t7.hpp>

namespace zonetool::t9::converter::t7::script
{
	namespace
	{
		namespace target = zonetool::t7;

		std::vector<std::uint8_t> compile(const std::string& name, const std::string& source, const xsk::arc::instance instance)
		{
			xsk::arc::t7::context context(instance);
			context.init(xsk::arc::build::prod, [](const std::string& include) -> std::vector<std::uint8_t>
			{
				throw std::runtime_error(std::format("script include \"{}\" is not available", include));
			});

			std::vector<std::uint8_t> data(source.begin(), source.end());
			const auto assembly = context.compiler().compile(name, data);
			const auto [bytecode, map] = context.assembler().assemble(*assembly, name);
			return {bytecode.data, bytecode.data + bytecode.size};
		}

		void write_script(const std::string& name, const std::string& source, const xsk::arc::instance instance)
		{
			auto bytecode = compile(name, source, instance);

			target::ScriptParseTree tree{};
			tree.name = name.data();
			tree.len = static_cast<std::int32_t>(bytecode.size());
			tree.buffer = bytecode.data();
			write_asset(target::ASSET_TYPE_SCRIPTPARSETREE, &tree, name);
		}
	}

	void dump(const std::string& map_name)
	{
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
	SetDvar( "compassmaxrange", "2100" );
}}
)", map_name);

		const auto client = std::format(R"(#using scripts\codescripts\struct;
#using scripts\shared\util_shared;
#using scripts\mp\_load;
#using scripts\mp\_util;

#namespace {0};

function main()
{{
	load::main();
}}
)", map_name);

		try
		{
			write_script(std::format("scripts/mp/{}.gsc", map_name), server, xsk::arc::instance::server);
			write_script(std::format("scripts/mp/{}.csc", map_name), client, xsk::arc::instance::client);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("map script \"%s\": %s", map_name.data(), e.what());
		}
	}
}
