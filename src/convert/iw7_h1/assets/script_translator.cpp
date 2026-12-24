#include <std_include.hpp>

#include "../include.hpp"
#include "script_translator.hpp"
#include "material.hpp"
#include "particle_system.hpp"
#include "sound.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <utils/compression.hpp>
#include <utils/string.hpp>

#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::iw7::converter::h1::script_translator
{
	namespace
	{
		namespace gsc = xsk::gsc;

		const std::vector<counterpart> counterparts
		{
			{"scripts/common/createfx", "common_scripts/_createfx", {"createexploder", "createintervalsound", "createloopsound", "createnewexploder",
				"createreactiveent", "set_origin_and_angles"}},
			{"scripts/engine/utility", "common_scripts/utility", {"array_add", "array_combine", "array_remove", "array_thread", "cointoss",
				"createoneshoteffect", "getfx", "getstruct", "getstructarray", "random", "spawn_tag_origin", "trigger_off", "trigger_on",
				"waittill_any_return"}},
			{"scripts/engine/utility", "common_scripts/_exploder", {"exploder"}},
			{"scripts/engine/utility", "maps/mp/_utility", {"is_true"}},
			{"scripts/mp/compass", "maps/mp/_compass", {"setupminimap"}},
			{"scripts/mp/load", "maps/mp/_load", {"main"}},
			{"scripts/mp/movers", "maps/mp/_movers", {"mover_suicide"}},
			{"scripts/mp/spawnlogic", "maps/mp/gametypes/_spawnlogic", {"addalternatespawnpoint", "getspawnpointarray", "spawnpointinit"}},
			{"scripts/mp/utility", "maps/mp/_utility", {"_suicide", "isreallyalive"}},
		};

		const std::unordered_set<std::string_view> library_scripts
		{
			"scripts/engine/utility",
			"scripts/mp/animation_suite",
			"scripts/mp/utility",
		};

		template <typename Context>
		Context& shared_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<Context>(gsc::instance::server);
				result->init(gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		gsc::iw7::context& source_context()
		{
			return shared_context<gsc::iw7::context>();
		}

		gsc::h1::context& target_context()
		{
			return shared_context<gsc::h1::context>();
		}

		gsc::program::ptr decompile_tree(const ScriptFile* asset)
		{
			auto& context = source_context();
			const auto stack = utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
			const auto assembly = context.disassembler().disassemble(
				std::vector<std::uint8_t>{asset->bytecode, asset->bytecode + asset->bytecodeLen},
				std::vector<std::uint8_t>{stack.begin(), stack.end()});
			return context.decompiler().decompile(*assembly);
		}

		std::string print(gsc::context& context, const gsc::program& tree)
		{
			const auto source = context.printer().print(tree);
			return {source.begin(), source.end()};
		}

		const ScriptFile* find_script_asset(const std::string& path)
		{
			if (const auto* asset = static_cast<const ScriptFile*>(db_find_asset(ASSET_TYPE_SCRIPTFILE, path)))
			{
				return asset;
			}

			const auto id = source_context().token_id(path);
			return id ? static_cast<const ScriptFile*>(db_find_asset(ASSET_TYPE_SCRIPTFILE, std::to_string(id))) : nullptr;
		}

		template <typename F>
		void visit(gsc::expr::ptr& value, const F& callback);

		template <typename F>
		void visit(gsc::expr_arguments::ptr& arguments, const F& callback)
		{
			for (auto& argument : arguments->list)
			{
				visit(argument, callback);
			}
		}

		template <typename F>
		void visit(gsc::call::ptr& value, const F& callback)
		{
			if (value->is<gsc::expr_function>())
			{
				visit(value->as<gsc::expr_function>().args, callback);
				return;
			}

			auto& pointer = value->as<gsc::expr_pointer>();
			visit(pointer.func, callback);
			visit(pointer.args, callback);
		}

		template <typename F>
		void visit(gsc::expr::ptr& value, const F& callback)
		{
			if (!value)
			{
				return;
			}

			switch (value->kind())
			{
			case gsc::node::expr_vector:
			{
				auto& vector = value->as<gsc::expr_vector>();
				visit(vector.x, callback);
				visit(vector.y, callback);
				visit(vector.z, callback);
				break;
			}
			case gsc::node::expr_paren:
				visit(value->as<gsc::expr_paren>().value, callback);
				break;
			case gsc::node::expr_size:
				visit(value->as<gsc::expr_size>().obj, callback);
				break;
			case gsc::node::expr_field:
				visit(value->as<gsc::expr_field>().obj, callback);
				break;
			case gsc::node::expr_array:
				visit(value->as<gsc::expr_array>().obj, callback);
				visit(value->as<gsc::expr_array>().key, callback);
				break;
			case gsc::node::expr_tuple:
				for (auto& entry : value->as<gsc::expr_tuple>().list)
				{
					visit(entry, callback);
				}
				break;
			case gsc::node::expr_istrue:
				visit(value->as<gsc::expr_istrue>().value, callback);
				break;
			case gsc::node::expr_isdefined:
				visit(value->as<gsc::expr_isdefined>().value, callback);
				break;
			case gsc::node::expr_add_array:
				visit(value->as<gsc::expr_add_array>().args, callback);
				break;
			case gsc::node::expr_method:
				visit(value->as<gsc::expr_method>().obj, callback);
				visit(value->as<gsc::expr_method>().value, callback);
				break;
			case gsc::node::expr_call:
				visit(value->as<gsc::expr_call>().value, callback);
				break;
			case gsc::node::expr_complement:
				visit(value->as<gsc::expr_complement>().rvalue, callback);
				break;
			case gsc::node::expr_negate:
				visit(value->as<gsc::expr_negate>().rvalue, callback);
				break;
			case gsc::node::expr_not:
				visit(value->as<gsc::expr_not>().rvalue, callback);
				break;
			case gsc::node::expr_binary:
				visit(value->as<gsc::expr_binary>().lvalue, callback);
				visit(value->as<gsc::expr_binary>().rvalue, callback);
				break;
			case gsc::node::expr_ternary:
				visit(value->as<gsc::expr_ternary>().test, callback);
				visit(value->as<gsc::expr_ternary>().true_expr, callback);
				visit(value->as<gsc::expr_ternary>().false_expr, callback);
				break;
			case gsc::node::expr_assign:
				visit(value->as<gsc::expr_assign>().lvalue, callback);
				visit(value->as<gsc::expr_assign>().rvalue, callback);
				break;
			case gsc::node::expr_increment:
				visit(value->as<gsc::expr_increment>().lvalue, callback);
				break;
			case gsc::node::expr_decrement:
				visit(value->as<gsc::expr_decrement>().lvalue, callback);
				break;
			default:
				break;
			}

			callback(value);
		}

		template <typename F>
		void visit_expressions(gsc::stmt& statement, const F& callback)
		{
			const auto visit_event = [&](auto& event)
			{
				visit(event.obj, callback);
				visit(event.event, callback);
				visit(event.args, callback);
			};

			switch (statement.kind())
			{
			case gsc::node::stmt_expr:
				visit(statement.as<gsc::stmt_expr>().value, callback);
				break;
			case gsc::node::stmt_endon:
				visit(statement.as<gsc::stmt_endon>().obj, callback);
				visit(statement.as<gsc::stmt_endon>().event, callback);
				break;
			case gsc::node::stmt_notify:
				visit_event(statement.as<gsc::stmt_notify>());
				break;
			case gsc::node::stmt_waittill:
				visit_event(statement.as<gsc::stmt_waittill>());
				break;
			case gsc::node::stmt_waittillmatch:
				visit_event(statement.as<gsc::stmt_waittillmatch>());
				break;
			case gsc::node::stmt_wait:
				visit(statement.as<gsc::stmt_wait>().time, callback);
				break;
			case gsc::node::stmt_if:
				visit(statement.as<gsc::stmt_if>().test, callback);
				break;
			case gsc::node::stmt_ifelse:
				visit(statement.as<gsc::stmt_ifelse>().test, callback);
				break;
			case gsc::node::stmt_while:
				visit(statement.as<gsc::stmt_while>().test, callback);
				break;
			case gsc::node::stmt_dowhile:
				visit(statement.as<gsc::stmt_dowhile>().test, callback);
				break;
			case gsc::node::stmt_for:
				visit(statement.as<gsc::stmt_for>().test, callback);
				break;
			case gsc::node::stmt_foreach:
				visit(statement.as<gsc::stmt_foreach>().container, callback);
				visit(statement.as<gsc::stmt_foreach>().value, callback);
				visit(statement.as<gsc::stmt_foreach>().index, callback);
				visit(statement.as<gsc::stmt_foreach>().key, callback);
				break;
			case gsc::node::stmt_switch:
				visit(statement.as<gsc::stmt_switch>().test, callback);
				break;
			case gsc::node::stmt_case:
				visit(statement.as<gsc::stmt_case>().value, callback);
				break;
			case gsc::node::stmt_return:
				visit(statement.as<gsc::stmt_return>().value, callback);
				break;
			default:
				break;
			}
		}

		template <typename F>
		void visit_statements(gsc::stmt_list& list, const F& callback);

		template <typename F>
		void visit_statement(gsc::stmt::ptr& slot, const F& callback)
		{
			if (!slot)
			{
				return;
			}

			if (!callback(slot))
			{
				return;
			}

			const auto location = slot->loc();
			const auto visit_body = [&](gsc::stmt::ptr& body)
			{
				visit_statement(body, callback);
				if (!body)
				{
					body = gsc::stmt_empty::make(location);
				}
			};

			switch (slot->kind())
			{
			case gsc::node::stmt_list:
				visit_statements(slot->as<gsc::stmt_list>(), callback);
				break;
			case gsc::node::stmt_comp:
				visit_statements(*slot->as<gsc::stmt_comp>().block, callback);
				break;
			case gsc::node::stmt_if:
				visit_body(slot->as<gsc::stmt_if>().body);
				break;
			case gsc::node::stmt_ifelse:
				visit_body(slot->as<gsc::stmt_ifelse>().stmt_if);
				visit_body(slot->as<gsc::stmt_ifelse>().stmt_else);
				break;
			case gsc::node::stmt_while:
				visit_body(slot->as<gsc::stmt_while>().body);
				break;
			case gsc::node::stmt_dowhile:
				visit_body(slot->as<gsc::stmt_dowhile>().body);
				break;
			case gsc::node::stmt_for:
				visit_body(slot->as<gsc::stmt_for>().init);
				visit_body(slot->as<gsc::stmt_for>().iter);
				visit_body(slot->as<gsc::stmt_for>().body);
				break;
			case gsc::node::stmt_foreach:
				visit_body(slot->as<gsc::stmt_foreach>().body);
				break;
			case gsc::node::stmt_switch:
				visit_statements(*slot->as<gsc::stmt_switch>().body->block, callback);
				break;
			case gsc::node::stmt_case:
				visit_statements(*slot->as<gsc::stmt_case>().body, callback);
				break;
			case gsc::node::stmt_default:
				visit_statements(*slot->as<gsc::stmt_default>().body, callback);
				break;
			default:
				break;
			}
		}

		template <typename F>
		void visit_statements(gsc::stmt_list& list, const F& callback)
		{
			for (auto& statement : list.list)
			{
				visit_statement(statement, callback);
			}

			std::erase_if(list.list, [](const auto& statement) { return !statement; });
		}

		const std::string* literal_argument(gsc::call& value, const std::size_t index)
		{
			if (!value.is<gsc::expr_function>())
			{
				return nullptr;
			}

			const auto& arguments = value.as<gsc::expr_function>().args->list;
			return index < arguments.size() && arguments[index]->is<gsc::expr_string>() ? &arguments[index]->as<gsc::expr_string>().value : nullptr;
		}

		bool calls(gsc::call& value, const std::string_view name)
		{
			return value.is<gsc::expr_function>() && value.as<gsc::expr_function>().path->value.empty() && value.as<gsc::expr_function>().name->value == name;
		}

		std::string effect_name(const std::string& path)
		{
			return path.ends_with(".vfx") ? path.substr(0, path.size() - 4) : path;
		}

		class linker
		{
		public:
			explicit linker(std::string map)
				: map_(std::move(map)), map_folder_(std::format("scripts/mp/maps/{}/", this->map_)), root_{this->map_folder_ + this->map_, "main"}
			{
			}

			translation run()
			{
				translation result{};
				if (!this->has_function(this->root_))
				{
					return result;
				}

				while (this->drop_unusable_functions())
				{
				}

				std::map<std::string, gsc::program::ptr> programs;
				for (const auto& name : this->reachable_functions())
				{
					this->rewrite(name, result);
				}

				for (const auto& name : this->emitted_)
				{
					auto& tree = programs[this->target_path(name.path)];
					if (!tree)
					{
						tree = gsc::program::make();
					}

					this->move_function(name, *tree);
				}

				for (const auto& [path, tree] : programs)
				{
					result.scripts.emplace_back(path + ".gsc", print(target_context(), *tree));
				}

				result.has_main = true;
				return result;
			}

		private:
			source_script* find_script(const std::string& path)
			{
				const auto found = this->scripts_.find(path);
				if (found != this->scripts_.end())
				{
					return found->second.tree ? &found->second : nullptr;
				}

				auto& script = this->scripts_[path];
				if (!path.starts_with(this->map_folder_) && !library_scripts.contains(path))
				{
					return nullptr;
				}

				const auto* asset = find_script_asset(path);
				if (!asset || !asset->buffer || !asset->bytecode)
				{
					return nullptr;
				}

				try
				{
					script.tree = decompile_tree(asset);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("script \"%s\" does not decompile: %s", path.data(), e.what());
					return nullptr;
				}

				for (auto& declaration : script.tree->declarations)
				{
					if (declaration->is<gsc::decl_function>())
					{
						auto& function = declaration->as<gsc::decl_function>();
						script.functions.emplace(function.name->value, &function);
					}
				}

				return &script;
			}

			bool has_function(const function_name& name)
			{
				const auto* script = this->find_script(name.path);
				return script && script->functions.contains(name.name);
			}

			gsc::stmt_list& body_of(const function_name& name)
			{
				return *this->find_script(name.path)->functions.at(name.name)->body->block;
			}

			link resolve(const std::string& script, const std::string& path, const std::string& name, const bool is_method)
			{
				const function_name source{path.empty() ? script : path, name};
				if (path.empty() && !this->has_function(source))
				{
					const auto named = !name.starts_with("_func_") && !name.starts_with("_meth_");
					const auto exists = is_method ? target_context().meth_exists(name) : target_context().func_exists(name);
					return {named && exists ? link_kind::builtin : link_kind::missing, {"", name}};
				}

				if (source.path == this->map_folder_ + this->map_ + "_fx" || source.path == this->map_folder_ + "gen/" + this->map_ + "_fx"
					|| source.path == this->map_folder_ + "gen/" + this->map_ + "_art")
				{
					return {link_kind::generated, source};
				}

				for (const auto& entry : counterparts)
				{
					if (source.path == entry.source && std::ranges::find(entry.functions, source.name) != entry.functions.end())
					{
						return {link_kind::counterpart, {std::string(entry.target), source.name}};
					}
				}

				if (this->unusable_.contains(source) || !this->has_function(source))
				{
					return {link_kind::missing, source};
				}

				return {link_kind::translated, source};
			}

			link resolve(const std::string& script, const gsc::expr_function& function, const bool is_method)
			{
				return this->resolve(script, function.path->value, function.name->value, is_method);
			}

			template <typename F>
			void for_each_link(const std::string& script, gsc::stmt& statement, const F& callback)
			{
				visit_expressions(statement, [&](gsc::expr::ptr& value)
				{
					if (value->is<gsc::expr_call>() || value->is<gsc::expr_method>())
					{
						const auto is_method = value->is<gsc::expr_method>();
						auto& target = is_method ? *value->as<gsc::expr_method>().value : *value->as<gsc::expr_call>().value;
						if (target.is<gsc::expr_function>())
						{
							auto& function = target.as<gsc::expr_function>();
							callback(this->resolve(script, function, is_method), *function.path, *function.name);
						}
					}
					else if (value->is<gsc::expr_reference>())
					{
						auto& reference = value->as<gsc::expr_reference>();
						auto resolved = this->resolve(script, reference.path->value, reference.name->value, false);
						if (resolved.kind == link_kind::missing && reference.path->value.empty())
						{
							resolved = this->resolve(script, reference.path->value, reference.name->value, true);
						}

						callback(resolved, *reference.path, *reference.name);
					}
				});
			}

			static bool is_effect_load(gsc::expr& value)
			{
				return value.is<gsc::expr_call>() && calls(*value.as<gsc::expr_call>().value, "loadfx");
			}

			static bool can_drop(gsc::stmt& statement)
			{
				if (!statement.is<gsc::stmt_expr>())
				{
					return false;
				}

				auto& value = *statement.as<gsc::stmt_expr>().value;
				if (value.is<gsc::expr_call>() || value.is<gsc::expr_method>())
				{
					return true;
				}

				return value.is<gsc::expr_assign>() && is_effect_load(*value.as<gsc::expr_assign>().rvalue);
			}

			static bool sets_renderer_dvar(gsc::stmt& statement)
			{
				if (!statement.is<gsc::stmt_expr>() || !statement.as<gsc::stmt_expr>().value->is<gsc::expr_call>())
				{
					return false;
				}

				auto& target = *statement.as<gsc::stmt_expr>().value->as<gsc::expr_call>().value;
				const auto* dvar = literal_argument(target, 0);
				return dvar && dvar->starts_with("r_") && (calls(target, "setdvar") || calls(target, "setdynamicdvar") || calls(target, "setsaveddvar"));
			}

			verdict judge(const std::string& script, gsc::stmt& statement, std::string* reason = nullptr)
			{
				if (sets_renderer_dvar(statement))
				{
					return verdict::drop;
				}

				auto generated = false;
				std::string missing;
				this->for_each_link(script, statement, [&](const link& resolved, const auto&, const auto&)
				{
					generated |= resolved.kind == link_kind::generated;
					if (resolved.kind == link_kind::missing)
					{
						missing = resolved.target.path.empty() ? resolved.target.name : resolved.target.path + "::" + resolved.target.name;
					}
				});

				visit_expressions(statement, [&](gsc::expr::ptr& value)
				{
					if (value->is<gsc::expr_animtree>() || value->is<gsc::expr_animation>())
					{
						missing = "an animtree";
					}
					else if (is_effect_load(*value))
					{
						const auto* path = literal_argument(*value->as<gsc::expr_call>().value, 0);
						if (path && !particle_system::dump_used(effect_name(*path)))
						{
							missing = *path;
						}
					}
				});

				if (missing.empty())
				{
					return generated ? verdict::drop : verdict::keep;
				}

				if (reason)
				{
					*reason = missing;
				}

				return can_drop(statement) ? verdict::drop : verdict::fail;
			}

			std::set<function_name> reachable_functions()
			{
				std::set<function_name> result{this->root_};
				std::vector<function_name> pending{this->root_};
				while (!pending.empty())
				{
					const auto current = pending.back();
					pending.pop_back();
					visit_statements(this->body_of(current), [&](gsc::stmt::ptr& statement)
					{
						if (this->judge(current.path, *statement) != verdict::keep)
						{
							return false;
						}

						this->for_each_link(current.path, *statement, [&](const link& resolved, const auto&, const auto&)
						{
							if (resolved.kind == link_kind::translated && result.insert(resolved.target).second)
							{
								pending.push_back(resolved.target);
							}
						});
						return true;
					});
				}

				return result;
			}

			bool drop_unusable_functions()
			{
				const auto known = this->unusable_.size();
				for (const auto& name : this->reachable_functions())
				{
					if (name == this->root_)
					{
						continue;
					}

					std::string reason;
					auto usable = true;
					visit_statements(this->body_of(name), [&](gsc::stmt::ptr& statement)
					{
						usable = usable && this->judge(name.path, *statement, &reason) != verdict::fail;
						return usable;
					});

					if (!usable)
					{
						ZONETOOL_WARNING("script \"%s\": %s needs %s, H1 has no counterpart, so its calls are left out", name.path.data(), name.name.data(), reason.data());
						this->unusable_.insert(name);
					}
				}

				return this->unusable_.size() != known;
			}

			std::string target_path(const std::string& path) const
			{
				auto name = path.starts_with(this->map_folder_) ? path.substr(this->map_folder_.size()) : path.substr(std::string_view("scripts/").size());
				if (name.starts_with("gen/"))
				{
					name = name.substr(4);
				}

				std::ranges::replace(name, '/', '_');
				return "maps/mp/" + (name.starts_with(this->map_) ? convert_map_name(name) : get_map_name() + "_" + name);
			}

			std::string target_name(const function_name& name) const
			{
				if (name == this->root_)
				{
					return "map_main";
				}

				const auto text = target_identifier(name.name);
				return target_context().func_exists(text) || target_context().meth_exists(text) ? text + "_iw7" : text;
			}

			static std::string target_identifier(const std::string& name)
			{
				return name.starts_with("_id_") ? "iw7_" + utils::string::to_lower(name.substr(4)) : name;
			}

			static void convert_literal(std::string& value, translation& result)
			{
				if (value == "tag_origin" || value.find('_') == std::string::npos)
				{
					return;
				}

				if (db_find_asset(ASSET_TYPE_XANIMPARTS, value))
				{
					xanim::dump_used(value);
				}
				else if (db_find_asset(ASSET_TYPE_XMODEL, value))
				{
					xmodel::dump_used(value);
					result.models.insert(value);
				}
				else if (sound::exists(value))
				{
					sound::dump_used(value);
				}
			}

			static void convert_value(gsc::expr::ptr& value, translation& result)
			{
				if (value->is<gsc::expr_string>())
				{
					auto& text = value->as<gsc::expr_string>().value;
					text.ends_with(".vfx") ? void(text = effect_name(text)) : convert_literal(text, result);
				}
				else if (value->is<gsc::expr_identifier>())
				{
					auto& identifier = value->as<gsc::expr_identifier>().value;
					identifier = target_identifier(identifier);
				}
				else if (value->is<gsc::expr_field>())
				{
					auto& field = value->as<gsc::expr_field>().field->value;
					result.has_out_of_bounds |= field == "outofboundstriggers";
					field = target_identifier(field);
				}
				else if (value->is<gsc::expr_method>() || value->is<gsc::expr_call>())
				{
					const auto is_method = value->is<gsc::expr_method>();
					auto& target = is_method ? *value->as<gsc::expr_method>().value : *value->as<gsc::expr_call>().value;
					const auto* text = literal_argument(target, 0);
					if (!text || text->empty())
					{
						return;
					}

					const auto& function = target.as<gsc::expr_function>().name->value;
					if (function == "visionsetnaked" || function == "visionsetnakedforplayer")
					{
						result.visions.insert(*text);
					}
					else if (function == "setupminimap" || function == "precacheshader")
					{
						material::dump_used(*text);
					}
				}
			}

			void rewrite(const function_name& name, translation& result)
			{
				visit_statements(this->body_of(name), [&](gsc::stmt::ptr& statement)
				{
					if (this->is_frame_wait(*statement))
					{
						statement = gsc::stmt_waitframe::make(statement->loc());
						return false;
					}

					std::string reason;
					if (this->judge(name.path, *statement, &reason) != verdict::keep)
					{
						if (!reason.empty())
						{
							ZONETOOL_WARNING("script \"%s\": %s: a statement with %s is left out, H1 has no counterpart", name.path.data(), name.name.data(),
								reason.data());
						}

						statement.reset();
						return false;
					}

					this->for_each_link(name.path, *statement, [&](const link& resolved, gsc::expr_path& path, gsc::expr_identifier& identifier)
					{
						if (resolved.kind == link_kind::counterpart)
						{
							path.value = resolved.target.path;
						}
						else if (resolved.kind == link_kind::translated)
						{
							path.value = resolved.target.path == name.path ? "" : this->target_path(resolved.target.path);
							identifier.value = this->target_name(resolved.target);
						}
					});

					visit_expressions(*statement, [&](gsc::expr::ptr& value) { convert_value(value, result); });
					return true;
				});

				for (auto& parameter : this->find_script(name.path)->functions.at(name.name)->params->list)
				{
					parameter->value = target_identifier(parameter->value);
				}

				this->emitted_.push_back(name);
			}

			bool is_frame_wait(gsc::stmt& statement) const
			{
				if (!statement.is<gsc::stmt_expr>() || !statement.as<gsc::stmt_expr>().value->is<gsc::expr_call>())
				{
					return false;
				}

				auto& target = *statement.as<gsc::stmt_expr>().value->as<gsc::expr_call>().value;
				if (!target.is<gsc::expr_function>())
				{
					return false;
				}

				const auto& function = target.as<gsc::expr_function>();
				return function.path->value == "scripts/engine/utility" && function.name->value == "waitframe";
			}

			void move_function(const function_name& name, gsc::program& tree)
			{
				auto* script = this->find_script(name.path);
				auto* function = script->functions.at(name.name);
				const auto declaration = std::ranges::find_if(script->tree->declarations, [&](const auto& entry) { return entry.get() == function; });
				function->name->value = this->target_name(name);
				tree.declarations.push_back(std::move(*declaration));
				script->tree->declarations.erase(declaration);
			}

			std::string map_;
			std::string map_folder_;
			function_name root_;
			std::unordered_map<std::string, source_script> scripts_;
			std::set<function_name> unusable_;
			std::vector<function_name> emitted_;
		};
	}

	std::string read(const std::string& path)
	{
		const auto* asset = find_script_asset(path);
		return asset && asset->buffer && asset->bytecode ? print(source_context(), *decompile_tree(asset)) : "";
	}

	translation translate(const std::string& map)
	{
		return linker(map).run();
	}

	void check(const translated_script& script)
	{
		try
		{
			std::vector<std::uint8_t> data(script.source.begin(), script.source.end());
			target_context().compiler().compile(script.name, data);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("the H1 compiler rejects \"%s\": %s", script.name.data(), e.what());
		}
	}
}
