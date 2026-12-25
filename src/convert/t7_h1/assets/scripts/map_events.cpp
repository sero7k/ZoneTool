#include <std_include.hpp>
#include "map_events.hpp"
#include "map_module.hpp"
#include "script_source.hpp"

namespace zonetool::t7::converter::h1::scripts::map_events
{
	namespace
	{
		namespace arc = script_source::arc;
		using script_source::call;
		using script_source::function;
		using script_source::value;

		const std::unordered_set<std::string> silent_calls // they change nothing that a player sees or hears
		{
			"abs", "array", "arrayinsert", "arrayremovevalue", "assert", "ceil", "clamp", "cos", "distance", "distance2d", "distance2dsquared",
			"distancesquared", "floor", "get_array", "getaiarchetypearray", "getactorarray", "getdvarfloat", "getdvarint", "getdvarstring", "getent",
			"getentarray", "getgametypesetting", "getnodearray", "getplayers", "getspawnerarray", "gettime", "getvehiclenode", "int", "isactor", "isalive",
			"isarray", "isinarray", "isplayer", "issubstr", "istouching", "isvehicle", "randomfloat", "randomfloatrange", "randomint", "randomintrange",
			"randomize", "sessionmodeisonlinegame", "sessionmodeisprivateonlinegame", "sin", "spawnstruct", "strtok", "tolower", "waitforclient",
		};

		const std::unordered_set<std::string> bo3_calls // H1 or another part of the converter does it
		{
			"init", "main", "precache", "register", "setupminimap", // loading, minimap, client fields
			"luiload", // menus
			"connectpaths", "disconnectpaths", "add_ball_return_trigger",
			"getnodesinradius", "setenablenode", "linktraversal", "unlinktraversal", // of BO3 nodes, aipaths makes its own graph
		};

		const std::unordered_set<std::string> bo3_dvars{"compassmaxrange", "phys_buoyancy", "phys_ragdoll_buoyancy"};

		const std::unordered_set<std::string> bo3_settings // of modes and killstreaks that H1 does not have
		{
			"level._effect", "level._enablelastvalidposition", "level.add_raps_drop_locations", "level.add_raps_omit_locations", "level.cleandepositpoints",
			"level.domflagbasefxoverride", "level.destructible_callbacks", "level.disablefxaniminsplitscreencount", "level.domflagcapfxoverride", "level.endgamexcamname", "level.escort_drop_accel", "level.escort_drop_height",
			"level.escort_drop_speed", "level.levelescortdisable", "level.end_game_video", "level.end_game_video.duration", "level.end_game_video.name", "level.raps_hurt_trigger_immune_duration_ms", "level.remotemissile_kill_z", "level.team_free_targeting",
			"level.update_escort_robot_path",
		};

		struct spawned_object
		{
			std::string classname;
			vec3 origin{};
			vec3 angles{};
			std::string model;
			float radius{};
			float height{};
		};

		class reader
		{
		public:
			explicit reader(const map_source& source) : library_(source)
			{
				if (source.map_ents && source.map_ents->entityString)
				{
					this->entity_text_ = {source.map_ents->entityString, strnlen(source.map_ents->entityString, source.map_ents->numEntityChars)};
				}

				for (const auto* entry : this->library_.entry_points())
				{
					this->read_function(*entry);
				}
			}

			const events& found() const
			{
				return this->events_;
			}

			bool starts_scenes() const
			{
				return this->library_.calls("scene");
			}

			void report(const std::unordered_set<std::string>& replaced) const
			{
				auto count = 0u;
				for (const auto* entry : this->find_reachable(replaced))
				{
					const auto lost = this->find_lost_calls(*entry);
					if (!lost.empty())
					{
						ZONETOOL_WARNING("map script: BO3 function %s is not converted:%s", entry->label().data(), lost.data());
						count++;
					}
				}

				std::string settings;
				for (const auto& name : this->settings_)
				{
					settings += bo3_settings.contains(name) || this->library_.reads(name) ? "" : " " + name;
				}

				if (!settings.empty())
				{
					ZONETOOL_WARNING("map script: settings without a use in H1:%s", settings.data());
				}

				const auto& found = this->events_;
				ZONETOOL_INFO("map script: %zu models, %zu collision models, %zu kill triggers, %zu out of bounds, %zu trigger sounds, %zu exploders, "
					"%u functions not converted", found.models.size(), found.clips.size(), found.kill_triggers.size(), found.out_of_bounds.size(),
					found.sounds.size(), found.exploders.size(), count);
			}

		private:
			script_source::library library_;
			std::string_view entity_text_;
			events events_;
			std::set<const function*> read_;
			std::set<const function*> converted_;
			std::set<const arc::node*> used_;
			std::set<std::string> settings_;
			std::map<std::string, spawned_object> objects_;

			void read_function(const function& code)
			{
				if (!this->read_.insert(&code).second)
				{
					return;
				}

				auto outer = std::exchange(this->objects_, {});
				this->read_statements(code, *code.code->body);
				for (const auto& object : this->objects_ | std::views::values)
				{
					this->finish_object(object);
				}

				this->objects_ = std::move(outer);
			}

			bool read_statements(const function& code, const arc::node& node) // false after a wait
			{
				switch (node.kind())
				{
				case arc::node::stmt_comp:
					return this->read_statements(code, *static_cast<const arc::stmt_comp&>(node).block);
				case arc::node::stmt_list:
					return std::ranges::all_of(static_cast<const arc::stmt_list&>(node).list, [&](const arc::stmt::ptr& statement)
					{
						return this->read_statements(code, *statement);
					});
				case arc::node::stmt_expr:
					this->read_expression(code, *static_cast<const arc::stmt_expr&>(node).value);
					return true;
				case arc::node::stmt_if:
				{
					const auto& condition = static_cast<const arc::stmt_if&>(node);
					const auto test = script_source::get_call(*condition.test);
					if (test && test->name == "getgametypesetting")
					{
						this->read_statements(code, *condition.body);
					}
					else if (test && test->name == "isprophuntgametype") // no mode of H1
					{
						for (const auto& call : script_source::find_calls(condition))
						{
							this->used_.insert(call.node);
						}
					}

					return true;
				}
				case arc::node::stmt_wait:
				case arc::node::stmt_waittill:
				case arc::node::stmt_while:
					return false;
				default:
					return true;
				}
			}

			void read_expression(const function& code, const arc::expr& expression)
			{
				if (expression.kind() == arc::node::expr_assign)
				{
					this->read_assignment(code, static_cast<const arc::expr_assign&>(expression));
				}
				else if (const auto found = script_source::get_call(expression))
				{
					this->read_call(code, *found);
				}
			}

			void read_assignment(const function& code, const arc::expr_assign& assignment)
			{
				const auto is_element = assignment.lvalue->kind() == arc::node::expr_array;
				const auto& target = is_element ? *static_cast<const arc::expr_array&>(*assignment.lvalue).obj : *assignment.lvalue;
				const auto name = script_source::get_variable(target);
				if (name.starts_with("level."))
				{
					this->settings_.insert(name);
				}

				const auto made = script_source::get_call(*assignment.rvalue);
				if (made && made->name == "spawn")
				{
					const auto object = make_object(*made);
					if (bo3_settings.contains(name) || (object && !name.starts_with("level.")))
					{
						this->used_.insert(made->node);
					}

					if (object && !name.starts_with("level."))
					{
						if (const auto old = this->objects_.find(name); old != this->objects_.end())
						{
							this->finish_object(old->second);
						}

						this->objects_[name] = *object;
					}
				}
				else if (made && !made->reference)
				{
					this->read_call(code, *made);
				}

				if (name.ends_with(".angles"))
				{
					const auto object = this->objects_.find(name.substr(0, name.size() - 7));
					const auto angles = script_source::evaluate(*assignment.rvalue);
					if (object != this->objects_.end() && std::holds_alternative<vec3>(angles))
					{
						object->second.angles = std::get<vec3>(angles);
					}
				}
			}

			static std::optional<spawned_object> make_object(const call& call)
			{
				const auto classname = call.argument(0);
				const auto origin = call.argument(1);
				const auto radius = call.argument(3);
				const auto height = call.argument(4);
				if (!std::holds_alternative<std::string>(classname) || !std::holds_alternative<vec3>(origin))
				{
					return {};
				}

				spawned_object result{.classname = std::get<std::string>(classname), .origin = std::get<vec3>(origin)};
				result.radius = std::holds_alternative<float>(radius) ? std::get<float>(radius) : 0.0f;
				result.height = std::holds_alternative<float>(height) ? std::get<float>(height) : 0.0f;
				const auto is_trigger = result.classname.starts_with("trigger_radius") && result.radius > 0.0f && result.height > 0.0f;
				return is_trigger || result.classname == "script_model" ? std::optional(result) : std::nullopt;
			}

			void finish_object(const spawned_object& object)
			{
				if (!object.model.empty())
				{
					this->events_.models.push_back({object.model, object.origin, object.angles});
				}
			}

			void read_call(const function& code, const call& call)
			{
				if (this->read_object_call(code, call) || this->read_fixed_call(call))
				{
					this->used_.insert(call.node);
					return;
				}

				const auto* target = this->library_.find(code, call);
				if (!target || !target->code->params->list.empty())
				{
					return;
				}

				if (const auto sound = find_trigger_sound(*target))
				{
					this->converted_.insert(target);
					this->events_.sounds.push_back(*sound);
					return;
				}

				this->read_function(*target);
			}

			bool read_object_call(const function& code, const call& call)
			{
				const auto found = call.object ? this->objects_.find(script_source::get_variable(*call.object)) : this->objects_.end();
				if (found == this->objects_.end())
				{
					return false;
				}

				auto& object = found->second;
				const auto argument = call.argument(0);
				if (call.name == "setmodel" && std::holds_alternative<std::string>(argument))
				{
					object.model = std::get<std::string>(argument);
					return true;
				}

				const auto* target = this->library_.find(code, call);
				const script_trigger trigger{object.origin, object.radius, object.height};
				if (call.name == "run_oob_trigger")
				{
					this->events_.out_of_bounds.push_back(trigger);
					return true;
				}

				if (target && object.radius > 0.0f && kills_players(*target))
				{
					this->converted_.insert(target);
					this->events_.kill_triggers.push_back(trigger);
					return true;
				}

				return false;
			}

			bool read_fixed_call(const call& call)
			{
				const auto name = call.argument(0);
				if (!std::holds_alternative<std::string>(name))
				{
					return false;
				}

				const auto origin = call.argument(2);
				const auto angles = call.argument(3);
				if (call.name == "spawncollision" && std::holds_alternative<vec3>(origin) && std::holds_alternative<vec3>(angles))
				{
					this->events_.clips.push_back({std::get<std::string>(name), std::get<vec3>(origin), std::get<vec3>(angles)});
					return true;
				}

				if (call.name == "exploder")
				{
					this->events_.exploders.insert(std::get<std::string>(name));
					return true;
				}

				return call.name == "setdvar" && bo3_dvars.contains(std::get<std::string>(name));
			}

			static bool waits_for_trigger(const function& code)
			{
				auto waits = false;
				script_source::walk(*code.code->body, [&](const arc::node& node)
				{
					if (node.kind() == arc::node::stmt_waittill)
					{
						const auto event = script_source::evaluate(*static_cast<const arc::stmt_waittill&>(node).event);
						waits = waits || event == value("trigger");
					}
				});
				return waits;
			}

			static bool kills_players(const function& code)
			{
				const auto calls = script_source::find_calls(*code.code->body);
				return waits_for_trigger(code) && std::ranges::any_of(calls, [](const call& call)
				{
					const auto damage = call.argument(0);
					return call.name == "dodamage" && std::holds_alternative<float>(damage) && std::get<float>(damage) >= 1000.0f;
				});
			}

			static std::optional<trigger_sound> find_trigger_sound(const function& code)
			{
				trigger_sound result{};
				for (const auto& call : script_source::find_calls(*code.code->body))
				{
					const auto name = call.argument(0);
					if ((call.name == "getent" || call.name == "playsound") && std::holds_alternative<std::string>(name))
					{
						(call.name == "getent" ? result.targetname : result.alias) = std::get<std::string>(name);
					}
					else if (!silent_calls.contains(call.name))
					{
						return {};
					}
				}

				script_source::walk(*code.code->body, [&](const arc::node& node)
				{
					if (node.kind() == arc::node::stmt_wait)
					{
						const auto time = script_source::evaluate(*static_cast<const arc::stmt_wait&>(node).time);
						result.wait = std::holds_alternative<float>(time) ? std::get<float>(time) : result.wait;
					}
				});
				return result.targetname.empty() || result.alias.empty() || !waits_for_trigger(code) ? std::nullopt : std::optional(result);
			}

			std::vector<const function*> find_reachable(const std::unordered_set<std::string>& replaced) const
			{
				std::vector<const function*> result;
				std::set<const function*> seen;
				auto waiting = this->library_.entry_points();
				while (!waiting.empty())
				{
					const auto* entry = waiting.back();
					waiting.pop_back();
					if (replaced.contains(entry->label()) || this->converted_.contains(entry) || !seen.insert(entry).second)
					{
						continue;
					}

					result.push_back(entry);
					for (const auto& call : script_source::find_calls(*entry->code->body))
					{
						if (const auto* target = this->library_.find(*entry, call))
						{
							waiting.push_back(target);
						}
					}
				}

				return result;
			}

			bool names_no_exploder(const call& call) const // BO3 finds nothing to start then
			{
				const auto name = call.argument(0);
				return (call.name == "exploder" || call.name == "kill_exploder" || call.name == "stop_exploder") && std::holds_alternative<std::string>(name)
					&& this->entity_text_.find(std::get<std::string>(name)) == std::string_view::npos;
			}

			std::string find_lost_calls(const function& code) const
			{
				std::set<std::string> names;
				for (const auto& call : script_source::find_calls(*code.code->body))
				{
					const auto is_known = silent_calls.contains(call.name) || bo3_calls.contains(call.name) || this->used_.contains(call.node);
					if (!is_known && !this->library_.find(code, call) && !this->names_no_exploder(call))
					{
						names.insert(call.name.empty() ? "a function pointer" : call.name);
					}
				}

				std::string result;
				for (const auto& name : names)
				{
					result += " " + name;
				}

				return result;
			}
		};

		std::unique_ptr<reader> current;

		const reader& get_reader(const map_source& source)
		{
			if (!current)
			{
				current = std::make_unique<reader>(source);
			}

			return *current;
		}
	}

	const events& get(const map_source& source)
	{
		return get_reader(source).found();
	}

	bool starts_scenes(const map_source& source)
	{
		return get_reader(source).starts_scenes();
	}

	void report(const map_source& source)
	{
		const auto* module = map_module::find(source);
		get_reader(source).report(module ? module->replaced : std::unordered_set<std::string>{});
	}

	void clear()
	{
		current.reset();
	}
}
