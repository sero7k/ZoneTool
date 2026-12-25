#include <std_include.hpp>
#include "script_source.hpp"

namespace zonetool::t7::converter::h1::scripts::script_source
{
	namespace
	{
		template <typename T>
		const T& get(const arc::node& node)
		{
			return static_cast<const T&>(node);
		}

		std::string to_text(const arc::node* node)
		{
			switch (node ? node->kind() : arc::node::node_null)
			{
			case arc::node::expr_identifier:
				return get<arc::expr_identifier>(*node).value;
			case arc::node::expr_path:
				return get<arc::expr_path>(*node).value;
			case arc::node::expr_string:
				return get<arc::expr_string>(*node).value;
			case arc::node::expr_hash:
				return get<arc::expr_hash>(*node).value;
			default:
				return "";
			}
		}

		std::string last_part(std::string path)
		{
			std::ranges::replace(path, '/', '\\');
			return path.substr(path.rfind('\\') + 1);
		}

		value scale(const value& v, const float factor)
		{
			if (const auto* number = std::get_if<float>(&v))
			{
				return *number * factor;
			}

			if (const auto* vector = std::get_if<vec3>(&v))
			{
				return vec3{(*vector)[0] * factor, (*vector)[1] * factor, (*vector)[2] * factor};
			}

			return {};
		}

		value add(const value& a, const value& b)
		{
			if (std::holds_alternative<float>(a) && std::holds_alternative<float>(b))
			{
				return std::get<float>(a) + std::get<float>(b);
			}

			if (std::holds_alternative<vec3>(a) && std::holds_alternative<vec3>(b))
			{
				const auto& x = std::get<vec3>(a);
				const auto& y = std::get<vec3>(b);
				return vec3{x[0] + y[0], x[1] + y[1], x[2] + y[2]};
			}

			return {};
		}

		value evaluate_binary(const arc::expr_binary& binary)
		{
			const auto left = evaluate(*binary.lvalue);
			const auto right = evaluate(*binary.rvalue);
			switch (binary.oper)
			{
			case arc::expr_binary::op::add:
				return add(left, right);
			case arc::expr_binary::op::sub:
				return add(left, scale(right, -1.0f));
			case arc::expr_binary::op::mul:
				return std::holds_alternative<float>(right) ? scale(left, std::get<float>(right))
					: std::holds_alternative<float>(left) ? scale(right, std::get<float>(left)) : value{};
			default:
				return {};
			}
		}

		value make_vector(const arc::expr_vector& vector)
		{
			vec3 result{};
			const std::array parts{vector.x.get(), vector.y.get(), vector.z.get()};
			for (std::size_t axis = 0; axis < parts.size(); axis++)
			{
				const auto part = evaluate(*parts[axis]);
				if (!std::holds_alternative<float>(part))
				{
					return {};
				}

				result[axis] = std::get<float>(part);
			}

			return result;
		}

		call make_call(const arc::expr& node, const arc::call& target)
		{
			call result{.node = &node};
			switch (target.kind())
			{
			case arc::node::expr_function:
			{
				const auto& function = get<arc::expr_function>(target);
				result.space = last_part(to_text(function.path.get()));
				result.name = to_text(function.name.get());
				result.arguments = &function.args->list;
				result.thread = function.mode == arc::call::mode::thread;
				break;
			}
			case arc::node::expr_pointer:
			{
				const auto& pointer = get<arc::expr_pointer>(target);
				result.arguments = &pointer.args->list;
				result.thread = pointer.mode == arc::call::mode::thread;
				break;
			}
			case arc::node::expr_member:
			{
				const auto& member = get<arc::expr_member>(target);
				result.object = member.obj.get();
				result.name = to_text(member.name.get());
				result.arguments = &member.args->list;
				result.thread = member.mode == arc::call::mode::thread;
				break;
			}
			default:
				break;
			}

			return result;
		}
	}

	std::string function::label() const
	{
		return std::format("{}::{}", last_part(this->script), this->name);
	}

	value call::argument(const std::size_t index) const
	{
		return this->arguments && index < this->arguments->size() ? evaluate(*(*this->arguments)[index]) : value{};
	}

	library::library(const map_source& source)
	{
		for (const auto& [type, header] : source.others)
		{
			const auto* asset = type == ASSET_TYPE_SCRIPTPARSETREE ? static_cast<const ScriptParseTree*>(header) : nullptr;
			if (!asset || !asset->name || !asset->buffer || !asset->len)
			{
				continue;
			}

			try
			{
				this->add(asset);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("script \"%s\" is not read, its events are missing: %s", asset->name, e.what());
			}
		}
	}

	void library::add(const ScriptParseTree* asset)
	{
		const std::string name = asset->name;
		const auto client = name.ends_with(".csc");
		static std::array<std::unique_ptr<arc::t7::context>, 2> contexts;
		auto& context = contexts[client];
		if (!context)
		{
			context = std::make_unique<arc::t7::context>(client ? arc::instance::client : arc::instance::server);
			context->init(arc::build::prod, [](const std::string& include) -> std::vector<std::uint8_t> { throw std::runtime_error("include " + include); });
		}

		const auto assembly = context->disassembler().disassemble(asset->buffer, static_cast<std::size_t>(asset->len));
		auto program = context->decompiler().decompile(*assembly);
		std::string space;
		for (const auto& declaration : program->declarations)
		{
			if (declaration->kind() == arc::node::decl_namespace)
			{
				space = to_text(get<arc::decl_namespace>(*declaration).name.get());
			}
			else if (declaration->kind() == arc::node::decl_function)
			{
				const auto& code = get<arc::decl_function>(*declaration);
				this->functions_.push_back(std::make_unique<function>(name, space, to_text(code.name.get()), &code));
			}
		}

		this->programs_.push_back(std::move(program));
	}

	const function* library::find(const function& caller, const call& call) const
	{
		const auto& space = call.space.empty() ? caller.space : call.space;
		const auto is_client = caller.script.ends_with(".csc");
		const auto found = std::ranges::find_if(this->functions_, [&](const std::unique_ptr<function>& entry)
		{
			return entry->name == call.name && entry->space == space && entry->script.ends_with(".csc") == is_client;
		});
		return call.name.empty() || found == this->functions_.end() ? nullptr : found->get();
	}

	std::vector<const function*> library::entry_points() const
	{
		std::vector<const function*> result;
		std::set<std::string> called_scripts;
		for (const auto& entry : this->functions_)
		{
			const auto flags = static_cast<std::uint32_t>(entry->code->flags);
			if (flags & static_cast<std::uint32_t>(arc::export_flags::export_autoexec))
			{
				result.push_back(entry.get());
			}

			for (const auto& call : find_calls(*entry->code->body))
			{
				const auto* target = this->find(*entry, call);
				if (target && target->script != entry->script)
				{
					called_scripts.insert(target->script);
				}
			}
		}

		for (const auto& entry : this->functions_) // the engine starts main() of the map script
		{
			if (entry->name == "main" && !called_scripts.contains(entry->script))
			{
				result.push_back(entry.get());
			}
		}

		return result;
	}

	bool library::calls(const std::string& space) const
	{
		return std::ranges::any_of(this->functions_, [&](const std::unique_ptr<function>& entry)
		{
			return std::ranges::contains(find_calls(*entry->code->body), space, &call::space);
		});
	}

	bool library::reads(const std::string& variable) const
	{
		auto count = 0;
		for (const auto& entry : this->functions_)
		{
			walk(*entry->code->body, [&](const arc::node& node)
			{
				if (node.kind() == arc::node::expr_field)
				{
					count += get_variable(static_cast<const arc::expr&>(node)) == variable;
				}
				else if (node.kind() == arc::node::expr_assign)
				{
					count -= get_variable(*get<arc::expr_assign>(node).lvalue) == variable;
				}
			});
		}

		return count > 0;
	}

	value evaluate(const arc::expr& expression)
	{
		switch (expression.kind())
		{
		case arc::node::expr_paren:
			return evaluate(*get<arc::expr_paren>(expression).value);
		case arc::node::expr_true:
			return 1.0f;
		case arc::node::expr_false:
			return 0.0f;
		case arc::node::expr_integer:
			return std::strtof(get<arc::expr_integer>(expression).value.data(), nullptr);
		case arc::node::expr_float:
			return std::strtof(get<arc::expr_float>(expression).value.data(), nullptr);
		case arc::node::expr_string:
		case arc::node::expr_hash:
			return to_text(&expression);
		case arc::node::expr_vector:
			return make_vector(get<arc::expr_vector>(expression));
		case arc::node::expr_negate:
			return scale(evaluate(*get<arc::expr_negate>(expression).rvalue), -1.0f);
		case arc::node::expr_binary:
			return evaluate_binary(get<arc::expr_binary>(expression));
		case arc::node::expr_vectorscale:
		{
			const auto& scaled = get<arc::expr_vectorscale>(expression);
			const auto factor = evaluate(*scaled.arg2);
			return std::holds_alternative<float>(factor) ? scale(evaluate(*scaled.arg1), std::get<float>(factor)) : value{};
		}
		default:
			return {};
		}
	}

	std::optional<call> get_call(const arc::expr& expression)
	{
		switch (expression.kind())
		{
		case arc::node::expr_paren:
			return get_call(*get<arc::expr_paren>(expression).value);
		case arc::node::expr_call:
			return make_call(expression, *get<arc::expr_call>(expression).value);
		case arc::node::expr_method:
		{
			const auto& method = get<arc::expr_method>(expression);
			auto result = make_call(expression, *method.value);
			result.object = method.obj.get();
			return result;
		}
		case arc::node::expr_reference:
		{
			const auto& reference = get<arc::expr_reference>(expression);
			return call{.node = &expression, .space = last_part(to_text(reference.path.get())), .name = to_text(reference.name.get()), .reference = true};
		}
		default:
			return {};
		}
	}

	std::string get_variable(const arc::expr& expression)
	{
		if (expression.kind() == arc::node::expr_identifier)
		{
			return to_text(&expression);
		}

		if (expression.kind() == arc::node::expr_field)
		{
			const auto& field = get<arc::expr_field>(expression);
			const auto object = field.obj->kind() == arc::node::expr_level ? "level" : field.obj->kind() == arc::node::expr_self ? "self" : get_variable(*field.obj);
			return object.empty() ? "" : object + "." + to_text(field.field.get());
		}

		return "";
	}

	void walk(const arc::node& node, const std::function<void(const arc::node&)>& visit)
	{
		const auto next = [&](const auto&... children)
		{
			(..., (children ? walk(*children, visit) : void()));
		};
		const auto next_all = [&](const auto& list)
		{
			for (const auto& child : list)
			{
				next(child);
			}
		};

		visit(node);
		switch (node.kind())
		{
#define WALK(type, ...) case arc::node::type: { const auto& n = get<arc::type>(node); next(__VA_ARGS__); break; }
		WALK(expr_paren, n.value)
		WALK(expr_size, n.obj)
		WALK(expr_field, n.obj)
		WALK(expr_array, n.obj, n.key)
		WALK(expr_vector, n.x, n.y, n.z)
		WALK(expr_abs, n.arg)
		WALK(expr_vectortoangles, n.arg)
		WALK(expr_angleclamp180, n.arg)
		WALK(expr_anglestoforward, n.arg)
		WALK(expr_anglestoright, n.arg)
		WALK(expr_anglestoup, n.arg)
		WALK(expr_vectorscale, n.arg1, n.arg2)
		WALK(expr_isdefined, n.value)
		WALK(expr_method, n.obj, n.value)
		WALK(expr_call, n.value)
		WALK(expr_function, n.args)
		WALK(expr_pointer, n.func, n.args)
		WALK(expr_member, n.obj, n.args)
		WALK(expr_complement, n.rvalue)
		WALK(expr_negate, n.rvalue)
		WALK(expr_not, n.rvalue)
		WALK(expr_binary, n.lvalue, n.rvalue)
		WALK(expr_ternary, n.test, n.true_expr, n.false_expr)
		WALK(expr_const, n.rvalue)
		WALK(expr_assign, n.lvalue, n.rvalue)
		WALK(expr_increment, n.lvalue)
		WALK(expr_decrement, n.lvalue)
		WALK(stmt_comp, n.block)
		WALK(stmt_expr, n.value)
		WALK(stmt_endon, n.obj, n.event)
		WALK(stmt_notify, n.obj, n.event, n.args)
		WALK(stmt_wait, n.time)
		WALK(stmt_waitrealtime, n.time)
		WALK(stmt_waittill, n.obj, n.event, n.args)
		WALK(stmt_waittillmatch, n.obj, n.event, n.args)
		WALK(stmt_if, n.test, n.body)
		WALK(stmt_ifelse, n.test, n.stmt_if, n.stmt_else)
		WALK(stmt_while, n.test, n.body)
		WALK(stmt_dowhile, n.test, n.body)
		WALK(stmt_for, n.init, n.test, n.iter, n.body)
		WALK(stmt_foreach, n.container, n.body)
		WALK(stmt_switch, n.test, n.body)
		WALK(stmt_case, n.value, n.body)
		WALK(stmt_default, n.body)
		WALK(stmt_return, n.value)
#undef WALK
		case arc::node::stmt_list:
			next_all(get<arc::stmt_list>(node).list);
			break;
		case arc::node::expr_arguments:
			next_all(get<arc::expr_arguments>(node).list);
			break;
		default:
			break;
		}
	}

	std::vector<call> find_calls(const arc::node& node)
	{
		std::vector<call> calls;
		walk(node, [&](const arc::node& child)
		{
			const auto kind = child.kind();
			if (kind == arc::node::expr_call || kind == arc::node::expr_method || kind == arc::node::expr_reference)
			{
				if (auto found = get_call(static_cast<const arc::expr&>(child)))
				{
					calls.push_back(std::move(*found));
				}
			}
		});
		return calls;
	}
}
