#include <std_include.hpp>
#include "map_script.hpp"
#include "scriptables.hpp"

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

		struct spin
		{
			std::string targetname;
			std::array<std::string, 4> values; // velocity and seconds
		};

		std::string find_function(const std::string& source, const std::string& name)
		{
			const auto begin = source.find("\n" + name + "()\n");
			return begin != std::string::npos ? source.substr(begin, source.find("\n}", begin) - begin) : std::string{};
		}

		std::string resolve(const std::string& body, const std::string& value)
		{
			std::smatch match;
			return !value.starts_with("var_") ? value : std::regex_search(body, match, std::regex(value + R"re( = (-?[\d.]+);)re")) ? match[1].str() : std::string{};
		}

		std::vector<spin> find_spins(const std::string& source) // ceiling fans
		{
			static const std::regex threads(R"re(getentarray\(\s*"(\w+)",\s*"targetname"\s*\),\s*::(\w+))re", std::regex::icase);
			static const std::regex turn(R"re(self rotatevelocity\(\s*\(\s*([\w.-]+),\s*([\w.-]+),\s*([\w.-]+)\s*\),\s*([\w.]+)\s*\))re", std::regex::icase);
			std::vector<spin> spins;
			for (std::sregex_iterator match(source.begin(), source.end(), threads), end; match != end; ++match)
			{
				const auto body = find_function(source, (*match)[2].str());
				std::smatch values;
				if (!std::regex_search(body, values, turn))
				{
					continue;
				}

				auto& found = spins.emplace_back();
				found.targetname = (*match)[1].str();
				for (std::size_t i = 0; i < found.values.size(); i++)
				{
					found.values[i] = resolve(body, values[i + 1].str());
				}

				if (std::ranges::contains(found.values, std::string{}))
				{
					ZONETOOL_WARNING("map script: the speed of \"%s\" is not found", found.targetname.data());
					spins.pop_back();
				}
			}

			return spins;
		}

		std::string make_spin_threads(const std::vector<spin>& spins)
		{
			std::string result;
			for (const auto& spin : spins)
			{
				result += std::format("\n\tstart_spins( \"{}\", ( {}, {}, {} ), {} );", spin.targetname, spin.values[0], spin.values[1], spin.values[2], spin.values[3]);
			}

			return result;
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

		const auto spins = find_spins(source);
		ZONETOOL_INFO("map script \"%s\": %zu groups of turning models", map.name.data(), spins.size());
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
	SetDvar( "wallrun_enabled", 0 );{2}
	setup_scriptables();
}}

function start_spins( name, velocity, time )
{{
	foreach ( model in GetEntArray( name, "targetname" ) )
	{{
		model thread spin( velocity, time );
	}}
}}

function setup_scriptables()
{{
	level.scriptable_states = [];{3}
	foreach ( model in GetEntArray( "mwr_scriptable", "targetname" ) )
	{{
		model thread run_scriptable();
	}}
}}

function add_scriptable_state( name, health, wreck, drain, interval, radius, most_damage, least_damage )
{{
	if ( !isdefined( level.scriptable_states[ name ] ) )
	{{
		level.scriptable_states[ name ] = [];
	}}

	state = SpawnStruct();
	state.health = health;
	state.wreck = wreck;
	state.drain = drain;
	state.interval = interval;
	state.radius = radius;
	state.most_damage = most_damage;
	state.least_damage = least_damage;
	state.effects = [];
	state.places = [];
	level.scriptable_states[ name ][ level.scriptable_states[ name ].size ] = state;
	return state;
}}

function add_scriptable_effect( state, effect, place )
{{
	state.places[ state.effects.size ] = place;
	state.effects[ state.effects.size ] = effect;
}}

function run_scriptable()
{{
	self.states = level.scriptable_states[ self.script_noteworthy ];
	self.state_index = 0;
	self.state_health = self.states[ 0 ].health;
	self.carriers = [];
	self.clips = GetEntArray( self.target, "targetname" );
	self set_clip( "whole" );
	self SetCanDamage( true );
	self.health = 100000;
	while ( self.state_index < self.states.size - 1 )
	{{
		self waittill( "damage", amount, attacker );
		self.health = 100000;
		self hurt( amount, attacker );
	}}
}}

function set_clip( wanted )
{{
	found = false;
	foreach ( clip in self.clips )
	{{
		found = found || clip.script_noteworthy == wanted;
	}}

	if ( !found )
	{{
		return;
	}}

	foreach ( clip in self.clips )
	{{
		if ( clip.script_noteworthy == wanted )
		{{
			clip Solid();
			clip DisconnectPaths();
		}}
		else
		{{
			clip NotSolid();
		}}
	}}
}}

function hurt( amount, attacker )
{{
	self.state_health -= amount;
	while ( self.state_health <= 0 && self.state_index < self.states.size - 1 )
	{{
		self.state_index++;
		self.state_health += self.states[ self.state_index ].health;
		self enter_state( self.states[ self.state_index ], attacker );
	}}
}}

function enter_state( state, attacker )
{{
	foreach ( carrier in self.carriers )
	{{
		carrier Delete();
	}}

	self.carriers = [];
	if ( state.wreck != "" )
	{{
		self SetModel( state.wreck );
		self set_clip( "wreck" );
	}}

	for ( i = 0; i < state.effects.size; i++ )
	{{
		place = state.places[ i ];
		forward = AnglesToForward( self.angles );
		right = AnglesToRight( self.angles );
		up = AnglesToUp( self.angles );
		carrier = Spawn( "script_model", self.origin + forward * place[ 0 ] - right * place[ 1 ] + up * place[ 2 ] );
		carrier.angles = self.angles;
		carrier SetModel( "tag_origin" );
		PlayFXOnTag( state.effects[ i ], carrier, "tag_origin" );
		self.carriers[ self.carriers.size ] = carrier;
	}}

	if ( state.radius > 0 )
	{{
		self thread explode( state, attacker );
	}}

	if ( state.drain > 0 && state.interval > 0 )
	{{
		self thread drain_health( self.state_index, state, attacker );
	}}
}}

function explode( state, attacker )
{{
	wait( 0.05 );
	if ( isdefined( attacker ) )
	{{
		RadiusDamage( self.origin + ( 0, 0, 32 ), state.radius, state.most_damage, state.least_damage, attacker, "MOD_EXPLOSIVE" );
	}}
	else
	{{
		RadiusDamage( self.origin + ( 0, 0, 32 ), state.radius, state.most_damage, state.least_damage );
	}}
}}

function drain_health( index, state, attacker )
{{
	while ( self.state_index == index )
	{{
		wait( state.interval );
		if ( self.state_index == index )
		{{
			self hurt( state.drain, attacker );
		}}
	}}
}}

function spin( velocity, time )
{{
	while ( true )
	{{
		self RotateVelocity( velocity, time );
		wait( time );
	}}
}}
)", map.name, find_minimap_range(source), make_spin_threads(spins), scriptables::make_script(map));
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
