#pragma once

#include "../../include.hpp"

#undef CONST // windows macro, a token of the script parser
#include <xsk/arc/engine/t7.hpp>

namespace zonetool::t7::converter::h1::scripts::script_source
{
	namespace arc = xsk::arc;

	using vec3 = std::array<float, 3>;
	using value = std::variant<std::monostate, float, std::string, vec3>;

	struct function
	{
		std::string script; // scripts/mp/<map>.gsc
		std::string space;
		std::string name;
		const arc::decl_function* code;

		std::string label() const;
	};

	struct call
	{
		const arc::node* node{};
		const arc::expr* object{};
		std::string space;
		std::string name;
		const std::vector<arc::expr::ptr>* arguments{};
		bool thread{};
		bool reference{}; // &function

		value argument(std::size_t index) const;
	};

	class library
	{
	public:
		explicit library(const map_source& source);

		const function* find(const function& caller, const call& call) const;
		std::vector<const function*> entry_points() const;
		bool reads(const std::string& variable) const;
		bool calls(const std::string& space) const;

	private:
		void add(const ScriptParseTree* asset);

		std::vector<arc::program::ptr> programs_;
		std::vector<std::unique_ptr<function>> functions_;
	};

	value evaluate(const arc::expr& expression);
	std::optional<call> get_call(const arc::expr& expression);
	std::string get_variable(const arc::expr& expression); // "name", "level.name", else empty
	void walk(const arc::node& node, const std::function<void(const arc::node&)>& visit); // no /# #/ blocks
	std::vector<call> find_calls(const arc::node& node);
}
