#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "train.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::train
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		constexpr auto frame_time = 0.05f;
		constexpr auto units_per_mile_hour = 17.6f;
		constexpr auto car_model = "p9_rm_exp_bullet_train_car_complete";
		constexpr auto rear_model = "p9_rm_exp_bullet_train_engine_reverse_01";
		constexpr auto dust_effect = 0x443E406921D9DF87ull;
		constexpr auto crate_effect = 0x4EB3AD36C639ABD8ull;
		constexpr auto rumble_name = 0x41DCB918F58061F6ull;

		struct path_node
		{
			vec3 origin;
			vec3 angles;
			float speed;
			std::string notify;
		};

		struct path_frame
		{
			vec3 origin;
			vec3 angles;
		};

		struct train_path
		{
			std::vector<path_frame> frames;
			std::map<std::string, std::size_t> notifies;
		};

		struct model_box
		{
			std::string name;
			vec3 mins;
			vec3 maxs;
		};

		std::vector<path_node> find_nodes(const EntityList* entities)
		{
			std::unordered_map<std::string, mapents::entity> known;
			for (const auto& entity : mapents::find_vehicle_nodes(entities))
			{
				known.emplace(mapents::find_value(entity, "targetname"), entity);
			}

			std::vector<path_node> nodes;
			for (auto found = known.find("train_start"); found != known.end() && nodes.size() < known.size(); found = known.find(std::string(mapents::find_value(found->second, "target"))))
			{
				const auto& entity = found->second;
				nodes.push_back({mapents::parse_origin(mapents::find_value(entity, "origin")), mapents::parse_origin(mapents::find_value(entity, "angles")),
					std::strtof(std::string(mapents::find_value(entity, "speed")).data(), nullptr), std::string(mapents::find_value(entity, "script_notify"))});
			}

			return nodes;
		}

		float find_distance(const vec3& a, const vec3& b)
		{
			return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
		}

		vec3 find_curve_point(const std::vector<path_node>& nodes, const std::size_t index, const float t) // spline nodes with tension 0.5
		{
			const auto& a = nodes[index].origin;
			const auto& b = nodes[index + 1].origin;
			const auto& before = nodes[index ? index - 1 : 0].origin;
			const auto& after = nodes[std::min(index + 2, nodes.size() - 1)].origin;
			const auto length = find_distance(a, b);
			const auto scale_a = length / std::max(find_distance(before, a) + length, 1.0f);
			const auto scale_b = length / std::max(length + find_distance(b, after), 1.0f);
			vec3 point;
			for (auto i = 0; i < 3; i++)
			{
				const auto tangent_a = (b[i] - before[i]) * scale_a;
				const auto tangent_b = (after[i] - a[i]) * scale_b;
				point[i] = (2 * t * t * t - 3 * t * t + 1) * a[i] + (t * t * t - 2 * t * t + t) * tangent_a + (3 * t * t - 2 * t * t * t) * b[i] + (t * t * t - t * t) * tangent_b;
			}

			return point;
		}

		vec3 mix_angles(const vec3& a, const vec3& b, const float t)
		{
			vec3 angles;
			for (auto i = 0; i < 3; i++)
			{
				angles[i] = a[i] + std::remainder(b[i] - a[i], 360.0f) * t;
			}

			return angles;
		}

		train_path make_path(const std::vector<path_node>& nodes) // one place for each server frame
		{
			constexpr auto steps = 64;
			train_path path;
			auto left = 0.0f;
			for (auto i = 0ull; i + 1 < nodes.size(); i++)
			{
				if (!nodes[i].notify.empty())
				{
					path.notifies.emplace(nodes[i].notify, path.frames.size());
				}

				auto last = nodes[i].origin;
				for (auto step = 1; step <= steps; step++)
				{
					const auto t = static_cast<float>(step) / steps;
					const auto point = find_curve_point(nodes, i, t);
					left -= find_distance(last, point);
					last = point;
					if (left <= 0.0f)
					{
						path.frames.push_back({point, mix_angles(nodes[i].angles, nodes[i + 1].angles, t)});
						left += std::max(nodes[i].speed, 1.0f) * units_per_mile_hour * frame_time;
					}
				}
			}

			return path;
		}

		std::optional<model_box> dump_model(const XModel* source)
		{
			const auto* model = source ? xmodel::find_loaded_model(source) : nullptr;
			if (!model || !xmodel::dump(model))
			{
				return {};
			}

			model_box box{xhash_name(model->name), {FLT_MAX, FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX, -FLT_MAX}};
			for (const auto& surface : xmodel::read_surfaces(model, true))
			{
				for (const auto& position : surface.positions)
				{
					for (auto i = 0; i < 3; i++)
					{
						box.mins[i] = std::min(box.mins[i], position[i]);
						box.maxs[i] = std::max(box.maxs[i], position[i]);
					}
				}
			}

			add_run_time_model(box.name);
			return box;
		}

		std::string dump_effect(const std::uint64_t hash, const zonetool::t7::BGCacheTypes type)
		{
			const auto* effect = static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name({hash})));
			const auto name = effect ? fx::dump(effect) : std::string{};
			if (name.empty())
			{
				ZONETOOL_WARNING("train: effect \"%s\" is not loaded", xhash_name({hash}).data());
				return {};
			}

			add_run_time_asset(type, name);
			return name;
		}

		zonetool::t7::RumbleGraph* convert_graph(const RumbleGraph* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* graph = allocator.allocate<zonetool::t7::RumbleGraph>();
			graph->name = allocator.duplicate_string(xhash_name(source->name));
			std::memcpy(graph->knots, source->knots, sizeof(graph->knots));
			graph->knotCount = source->knotCount;
			return graph;
		}

		std::string dump_rumble(const std::uint64_t hash)
		{
			const auto* source = static_cast<const RumbleInfo*>(db_find_asset(ASSET_TYPE_RUMBLE, xhash_name({hash})));
			if (!source)
			{
				ZONETOOL_WARNING("train: rumble \"%s\" is not loaded", xhash_name({hash}).data());
				return {};
			}

			utils::memory::allocator allocator;
			auto* rumble = allocator.allocate<zonetool::t7::RumbleInfo>();
			const auto name = xhash_name(source->name);
			rumble->name = allocator.duplicate_string(name);
			rumble->duration = source->duration;
			rumble->range = source->range;
			rumble->highRumbleGraph = convert_graph(source->highRumbleGraph, allocator);
			rumble->lowRumbleGraph = convert_graph(source->lowRumbleGraph, allocator);
			write_asset(zonetool::t7::ASSET_TYPE_RUMBLE, rumble, name);
			add_run_time_asset(zonetool::t7::BGCACHE_RUMBLE, name);
			return name;
		}

		const XModel* find_model(const std::string& name)
		{
			return static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(xhash_from_name(name))));
		}

		std::string make_vector(const vec3& v)
		{
			return std::format("( {:.2f}, {:.2f}, {:.2f} )", v[0], v[1], v[2]);
		}

		vec3 make_forward(const vec3& angles)
		{
			const auto pitch = DirectX::XMConvertToRadians(angles[0]);
			const auto yaw = DirectX::XMConvertToRadians(angles[1]);
			return {std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch)};
		}

		vec3 make_up(const vec3& angles)
		{
			const auto pitch = DirectX::XMConvertToRadians(angles[0]);
			const auto yaw = DirectX::XMConvertToRadians(angles[1]);
			const auto roll = DirectX::XMConvertToRadians(angles[2]);
			return {
				std::cos(roll) * std::sin(pitch) * std::cos(yaw) + std::sin(roll) * std::sin(yaw),
				std::cos(roll) * std::sin(pitch) * std::sin(yaw) - std::sin(roll) * std::cos(yaw),
				std::cos(roll) * std::cos(pitch),
			};
		}

		std::string make_path_script(const train_path& path) // a long function does not fit into one script function
		{
			constexpr auto part_size = 100ull;
			std::string text;
			std::string calls;
			for (auto first = 0ull; first < path.frames.size(); first += part_size)
			{
				const auto part = first / part_size;
				calls += std::format("\tadd_train_path_{}();\n", part);
				text += std::format("\nfunction add_train_path_{}()\n{{\n", part);
				for (auto i = first; i < std::min(first + part_size, path.frames.size()); i++)
				{
					text += std::format("\tadd_train_frame( {}, {} );\n", make_vector(path.frames[i].origin), make_vector(path.frames[i].angles));
				}

				text += "}\n";
			}

			return std::format("\nfunction add_train_path()\n{{\n\tlevel.train_origins = [];\n\tlevel.train_angles = [];\n{}}}\n{}", calls, text);
		}

		constexpr auto server_script = R"(
function add_train_frame( origin, angles )
{
	level.train_origins[ level.train_origins.size ] = origin;
	level.train_angles[ level.train_angles.size ] = angles;
}

function add_train_car( model, mins, maxs, gap, sound )
{
	car = Spawn( "script_model", level.train_origins[ 0 ] );
	car SetModel( model );
	car.angles = level.train_angles[ 0 ];
	car.box_mins = mins;
	car.box_maxs = maxs;
	car.gap = gap;
	car.sound = sound;
	car.disableFinalKillcam = level.train_cars.size ? true : undefined;
	car Ghost();
	level.train_cars[ level.train_cars.size ] = car;
}

function add_train_camera( engine ) // the killcam of the stock scripts takes killCamEnt
{
	camera = Spawn( "script_model", %CAMERA% );
	camera.angles = engine.angles + ( 0, -10, 0 );
	camera LinkTo( engine );
	engine.killCamEnt = camera;
	engine.killer = Spawn( "script_model", engine.origin ); // no killcam when the killer is the inflictor
	engine.killer LinkTo( engine );
}

function run_train()
{
	level endon( "game_ended" );
	add_train_path();
	level.train_cars = [];
	add_train_cars();
	add_train_camera( level.train_cars[ 0 ] );
	level.train_gates = GetEntArray( "train_gate_rail", "targetname" );
	clips = GetEntArray( "train_gate_rail_brush", "targetname" );
	for ( i = 0; i < level.train_gates.size; i++ )
	{
		gate = level.train_gates[ i ];
		gate.start_origin = gate.origin;
		gate.delay = 0.05 * ( i + 1 );
		gate.disableFinalKillcam = true;
		gate.clip = ArrayGetClosest( gate.origin, clips );
		if ( isdefined( gate.clip ) )
		{
			gate.clip LinkTo( gate );
		}
	}

	while ( !isdefined( level.startTime ) )
	{
		wait 0.5;
	}

	level thread watch_train_event( 0.25 );
	level thread watch_train_event( 0.75 );
	while ( true )
	{
		level waittill( "train_start" );
		level thread move_train_gates( true );
		for ( i = 0; i < level.train_beeps.size; i++ )
		{
			PlaySoundAtPosition( "amb_train_incomming_beep", level.train_beeps[ i ] );
		}

		wait 3.6;
		drive_train();
		level thread move_train_gates( false );
	}
}

function watch_train_event( part ) // as events::add_timed_event and events::add_score_event
{
	level endon( "game_ended" );
	time_done = !( level.timeLimit > 0 );
	score_done = !( level.scoreLimit > 0 );
	round_done = !( isdefined( level.roundScoreLimit ) && level.roundScoreLimit > 0 );
	while ( !time_done || !score_done || !round_done )
	{
		wait 0.5;
		if ( !time_done && globallogic_utils::getTimeRemaining() / 1000 <= Int( level.timeLimit * 60 * part ) )
		{
			time_done = true;
			level notify( "train_start" );
		}

		if ( !score_done && has_train_score( Int( level.scoreLimit * part ) ) )
		{
			score_done = true;
			level notify( "train_start" );
		}

		if ( !round_done && has_train_score( level.roundScoreLimit * game[ "roundsplayed" ] + Int( level.roundScoreLimit * part ) ) )
		{
			round_done = true;
			level notify( "train_start" );
		}
	}
}

function has_train_score( score )
{
	if ( level.teamBased )
	{
		foreach ( team in level.teams )
		{
			if ( game[ "teamScores" ][ team ] >= score )
			{
				return true;
			}
		}

		return false;
	}

	players = GetPlayers();
	for ( i = 0; i < players.size; i++ )
	{
		if ( isdefined( players[ i ].score ) && players[ i ].score >= score )
		{
			return true;
		}
	}

	return false;
}

function drive_train()
{
	delay = 0;
	for ( i = 0; i < level.train_cars.size; i++ )
	{
		delay += level.train_cars[ i ].gap;
		level.train_cars[ i ].first_frame = Int( delay / 0.05 + 0.5 );
	}

	level.train_cars[ 0 ].killCamEnt.startTime = GetTime();
	last_frame = level.train_cars[ level.train_cars.size - 1 ].first_frame + level.train_origins.size;
	gate_frame = level.train_cars[ level.train_cars.size - 1 ].first_frame + 210;
	for ( frame = 0; frame <= last_frame || frame < gate_frame; frame++ )
	{
		notify_train_place( frame );
		for ( i = 0; i < level.train_cars.size; i++ )
		{
			level.train_cars[ i ] move_train_car( frame - level.train_cars[ i ].first_frame );
		}

		hit_train_players();
		hit_train_entities( level.train_cars[ 0 ] );

		wait 0.05;
	}
}

function move_train_car( place )
{
	if ( place < 0 || place > level.train_origins.size )
	{
		return;
	}

	if ( place == level.train_origins.size )
	{
		self Ghost();
		self.is_driving = false;
		self StopLoopSound( 0.2 );
		self PlaySound( "amb_train_end" );
		self clientfield::set( "train_move", 0 );
		return;
	}

	if ( place == 0 )
	{
		self.origin = level.train_origins[ 0 ];
		self.angles = level.train_angles[ 0 ];
		self.is_driving = true;
		self PlayLoopSound( self.sound );
		self clientfield::set( "train_move", 1 );
		return;
	}

	if ( place == 4 )
	{
		self Show();
	}

	self MoveTo( level.train_origins[ place ], 0.05 );
	self RotateTo( level.train_angles[ place ], 0.05 );
}

function is_in_train_car( point, radius, height )
{
	offset = point - self.origin;
	forward = VectorDot( offset, AnglesToForward( self.angles ) );
	left = 0 - VectorDot( offset, AnglesToRight( self.angles ) );
	up = VectorDot( offset, AnglesToUp( self.angles ) );
	return forward > self.box_mins[ 0 ] - radius && forward < self.box_maxs[ 0 ] + radius && left > self.box_mins[ 1 ] - radius && left < self.box_maxs[ 1 ] + radius
		&& up > self.box_mins[ 2 ] - height && up < self.box_maxs[ 2 ];
}

function find_train_car( point, radius, height )
{
	for ( i = 0; i < level.train_cars.size; i++ )
	{
		car = level.train_cars[ i ];
		if ( isdefined( car.is_driving ) && car.is_driving && DistanceSquared( point, car.origin ) < 360000 && car is_in_train_car( point, radius, height ) )
		{
			return car;
		}
	}

	return undefined;
}

function hit_train_players()
{
	players = GetPlayers();
	for ( i = 0; i < players.size; i++ )
	{
		player = players[ i ];
		if ( !IsAlive( player ) || player.sessionstate != "playing" )
		{
			continue;
		}

		car = find_train_car( player.origin, 15, 60 );
		if ( !isdefined( car ) )
		{
			continue;
		}

		player DoDamage( player.health * 2, car.origin, isdefined( car.killer ) ? car.killer : car, car, "none", "MOD_CRUSH" );
		if ( IsAlive( player ) )
		{
			player Suicide();
		}
	}
}

function hit_train_entities( engine )
{
	if ( !( isdefined( engine.is_driving ) && engine.is_driving ) )
	{
		return;
	}

	entities = GetDamageableEntArray( engine.origin, 500 );
	for ( i = 0; i < entities.size; i++ )
	{
		entity = entities[ i ];
		if ( isdefined( entity ) && !IsPlayer( entity ) && entity != engine && isdefined( entity.health ) && entity.health > 0 && engine is_in_train_car( entity.origin, 4, 4 ) )
		{
			entity DoDamage( isdefined( entity.detonated ) ? 100 : entity.health * 2, engine.origin + ( 0, 0, 1 ), engine, engine, "none", "MOD_UNKNOWN" );
		}
	}

	crates = GetEntArray( "care_package", "script_noteworthy" );
	for ( i = 0; i < crates.size; i++ )
	{
		if ( engine is_in_train_car( crates[ i ].origin, 20, 40 ) )
		{
%CRATE_EFFECT%			PlaySoundAtPosition( "wpn_frag_explode", crates[ i ].origin );
			crates[ i ] supplydrop::crateDelete( false );
		}
	}

	if ( level.gametype != "ctf" )
	{
		return;
	}

	for ( i = 0; i < level.flags.size; i++ )
	{
		flag = level.flags[ i ];
		if ( !isdefined( flag.carrier ) && flag.curOrigin != flag.trigger.baseOrigin && engine is_in_train_car( flag.visuals[ 0 ].origin, 15, 60 ) )
		{
			flag return_train_flag();
		}
	}
}

function return_train_flag() // as returnFlag in ctf.gsc
{
	team = self gameobjects::get_owner_team();
	other_team = util::getOtherTeam( team );
	globallogic_audio::play_2d_on_team( "mpl_flagreturn_sting", team );
	globallogic_audio::play_2d_on_team( "mpl_flagreturn_sting", other_team );
	self gameobjects::return_home();
	self gameobjects::set_visible_team( "any" );
	globallogic_audio::leader_dialog( "ctfFriendlyFlagReturned", team, undefined, "ctf_flag" );
	globallogic_audio::leader_dialog( "ctfEnemyFlagReturned", other_team, undefined, "ctf_flag_enemy" );
}

function move_train_gates( opens )
{
	util::clientNotify( opens ? "gate_top_dust" : "gate_bot_dust" );
	for ( i = 0; i < level.train_gates.size; i++ )
	{
		level.train_gates[ i ] thread move_train_gate( opens );
	}

	wait 5;
	util::clientNotify( opens ? "gate_bot_dust" : "gate_top_dust" );
}

function move_train_gate( opens )
{
	self notify( "train_gate_moves" );
	self endon( "train_gate_moves" );
	self thread crush_at_train_gate( opens );
	if ( opens )
	{
		self MoveTo( self.start_origin - ( 0, 0, 186 ), 5 );
		self PlaySound( "%GATE_START%" );
		self PlayLoopSound( "%GATE_LOOP%" );
	}
	else
	{
		self MoveTo( self.start_origin, 5 );
		self PlaySound( "amb_gate_close" );
	}

	wait 5;
	self notify( "train_gate_stops" );
	if ( opens )
	{
		self StopLoopSound( 2 );
		self PlaySound( "%GATE_STOP%" );
	}
}

function crush_at_train_gate( opens )
{
	self endon( "train_gate_moves" );
	self endon( "train_gate_stops" );
	wait self.delay;
	while ( isdefined( self.clip ) )
	{
		wait 0.4;
		entities = GetDamageableEntArray( self.origin, 100 );
		for ( i = 0; i < entities.size; i++ )
		{
			entity = entities[ i ];
			if ( isdefined( entity ) && IsAlive( entity ) && !( opens && IsPlayer( entity ) ) && entity IsTouching( self.clip ) )
			{
				entity DoDamage( entity.health * 2, self.origin + ( 0, 0, 1 ), self, self, "none", "MOD_CRUSH" );
			}
		}

		corpses = GetCorpseArray();
		for ( i = 0; i < corpses.size; i++ )
		{
			if ( DistanceSquared( corpses[ i ].origin, self.origin ) < 10000 )
			{
				corpses[ i ] Delete();
			}
		}

		if ( level.gametype != "ctf" )
		{
			continue;
		}

		for ( i = 0; i < level.flags.size; i++ )
		{
			flag = level.flags[ i ];
			if ( !isdefined( flag.carrier ) && flag.visuals[ 0 ] IsTouching( self.clip ) )
			{
				flag return_train_flag();
			}
		}
	}
}
)";

		constexpr auto client_script = R"(
function set_train_rumble( client, old_value, new_value, is_new, is_first, field, was_jump )
{
	if ( new_value )
	{
		self PlayRumbleLoopOnEntity( client, "%RUMBLE%" );
		return;
	}

	self StopRumble( client, "%RUMBLE%" );
}

function set_train_dust( client, old_value, new_value, is_new, is_first, field, was_jump )
{
	if ( isdefined( self.train_dust ) )
	{
		StopFX( client, self.train_dust );
		self.train_dust = undefined;
	}

	if ( new_value )
	{
		self.train_dust = PlayFXOnTag( client, "%DUST%", self, "tag_origin" );
	}
}

function add_train_effect( event, effect, origin, forward, up )
{
	if ( !isdefined( level.train_effects ) )
	{
		level.train_effects = [];
	}

	if ( !isdefined( level.train_effects[ event ] ) )
	{
		level.train_effects[ event ] = [];
	}

	placed = SpawnStruct();
	placed.effect = effect;
	placed.origin = origin;
	placed.forward = forward;
	placed.up = up;
	level.train_effects[ event ][ level.train_effects[ event ].size ] = placed;
}

function run_train()
{
	add_train_effects();
	events = GetArrayKeys( level.train_effects );
	for ( i = 0; i < events.size; i++ )
	{
		level thread watch_train_effects( events[ i ] );
	}
}

function watch_train_effects( event )
{
	while ( true )
	{
		level waittill( event, client );
		if ( !isdefined( client ) )
		{
			client = 0;
		}

		playing = [];
		effects = level.train_effects[ event ];
		for ( i = 0; i < effects.size; i++ )
		{
			playing[ i ] = PlayFX( client, effects[ i ].effect, effects[ i ].origin, effects[ i ].forward, effects[ i ].up );
		}

		wait 8.75;
		for ( i = 0; i < playing.size; i++ )
		{
			StopFX( client, playing[ i ] );
		}
	}
}
)";

		const std::map<std::string, std::string> script_sounds // hashed names in the T9 script
		{
			{"%GATE_START%", "hash_0a9b40237bd6f7a8"},
			{"%GATE_LOOP%", "hash_2e622899c2b9f6fa"},
			{"%GATE_STOP%", "hash_7a3009b4e3648bb9"},
		};

		void replace(std::string& text, const std::string& from, const std::string& to)
		{
			for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size()))
			{
				text.replace(at, from.size(), to);
			}
		}
	}

	scripts make_scripts(const EntityList* entities, const StaticLevelFxList* effects, const std::string& map_name)
	{
		const auto nodes = find_nodes(entities);
		if (nodes.size() < 2)
		{
			return {};
		}

		const auto engine = dump_model(find_model(std::string(mapents::find_value(mapents::find_vehicle_nodes(entities).front(), "model"))));
		const auto car = dump_model(find_model(car_model));
		const auto rear = dump_model(find_model(rear_model));
		if (!engine || !car || !rear)
		{
			ZONETOOL_WARNING("train \"%s\": engine %d, car %d, rear %d loaded, the map has no train", map_name.data(), engine.has_value(), car.has_value(), rear.has_value());
			return {};
		}

		const auto path = make_path(nodes);
		scripts result;
		result.server = make_path_script(path) + "\nfunction add_train_cars()\n{\n";
		constexpr const char* loops[]{"amb_train_lp", "amb_train_lp_b", "amb_train_lp_c", "amb_train_lp_d"};
		for (auto i = 0; i < 21; i++)
		{
			const auto& model = i == 0 ? *engine : i == 20 ? *rear : *car;
			result.server += std::format("\tadd_train_car( \"{}\", {}, {}, {}, \"{}\" );\n", model.name, make_vector(model.mins), make_vector(model.maxs),
				i == 0 ? 0.0f : i == 1 ? 0.36f : i == 20 ? 0.46f : 0.41f, loops[i % 4]);
		}

		result.server += "\tlevel.train_beeps = [];\n\tlevel.train_beeps[ 0 ] = ( 1358, 2396, 163 );\n\tlevel.train_beeps[ 1 ] = ( 2, 81, 268 );\n\tlevel.train_beeps[ 2 ] = ( 1368, -2341, 180 );\n}\n\nfunction notify_train_place( frame )\n{\n";
		for (const auto& [name, frame] : path.notifies)
		{
			const auto action = name == "start_dust" ? "level.train_cars[ 0 ] clientfield::set( \"train_dust\", 1 );" : name == "stop_dust"
				? "level.train_cars[ 0 ] clientfield::set( \"train_dust\", 0 );" : std::format("util::clientNotify( \"{}\" );", name);
			result.server += std::format("\tif ( frame == {} )\n\t{{\n\t\t{}\n\t}}\n\n", frame, action);
		}

		result.server += "}\n";
		result.server += server_script;
		for (const auto& [key, name] : script_sounds)
		{
			replace(result.server, key, name);
		}

		const auto camera = mapents::find_named_entity(entities, "train_killcam_pos");
		replace(result.server, "%CAMERA%", make_vector(camera.empty() ? nodes[0].origin : mapents::parse_origin(mapents::find_value(camera, "origin"))));
		const auto crate = dump_effect(crate_effect, zonetool::t7::BGCACHE_SERVER_FX);
		replace(result.server, "%CRATE_EFFECT%", crate.empty() ? "" : std::format("\t\t\tPlayFX( \"{}\", crates[ i ].origin );\n", crate));

		result.client = client_script;
		replace(result.client, "%DUST%", dump_effect(dust_effect, zonetool::t7::BGCACHE_CLIENT_FX));
		replace(result.client, "%RUMBLE%", dump_rumble(rumble_name));

		auto placed_count = 0ull;
		result.client += "\nfunction add_train_effects()\n{\n\tlevel.train_effects = [];\n";
		for (const auto& [name, placed] : fx::dump_exploders(effects, "fxexp_trigger_train_"))
		{
			for (const auto& effect : placed)
			{
				result.client += std::format("\tadd_train_effect( \"{}\", \"{}\", {}, {}, {} );\n", name, effect.name, make_vector(effect.origin),
					make_vector(make_forward(effect.angles)), make_vector(make_up(effect.angles)));
				add_run_time_asset(zonetool::t7::BGCACHE_CLIENT_FX, effect.name);
				placed_count++;
			}
		}

		result.client += "}\n";
		ZONETOOL_INFO("train \"%s\": %zu path nodes, %zu frames, %zu events, %zu effects", map_name.data(), nodes.size(), path.frames.size(), path.notifies.size(), placed_count);
		return result;
	}

	std::vector<std::string> find_sounds(const EntityList* entities)
	{
		if (find_nodes(entities).size() < 2)
		{
			return {};
		}

		std::vector<std::string> sounds{"amb_train_incomming_beep", "amb_train_lp", "amb_train_lp_b", "amb_train_lp_c", "amb_train_lp_d", "amb_train_end", "amb_gate_close"};
		for (const auto& [key, name] : script_sounds)
		{
			sounds.push_back(name);
		}

		return sounds;
	}
}
