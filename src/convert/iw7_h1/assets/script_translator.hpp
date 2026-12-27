#pragma once

#include <xsk/gsc/engine/iw7.hpp>

namespace zonetool::iw7::converter::h1::script_translator
{
	struct function_name
	{
		std::string path;
		std::string name;

		auto operator<=>(const function_name&) const = default;
	};

	struct counterpart
	{
		std::string_view source;
		std::string_view target;
		std::vector<std::string_view> functions;
	};

	enum class link_kind
	{
		builtin,
		counterpart,
		translated,
		generated,
		missing,
	};

	struct link
	{
		link_kind kind;
		function_name target;
	};

	enum class verdict
	{
		keep,
		drop,
		fail,
	};

	struct source_script
	{
		xsk::gsc::program::ptr tree;
		std::unordered_map<std::string, xsk::gsc::decl_function*> functions;
	};

	struct translated_script
	{
		std::string name;
		std::string source;
	};

	struct translation
	{
		std::vector<translated_script> scripts;
		std::set<std::string> models;
		std::set<std::string> visions;
		bool has_main;
		bool has_out_of_bounds;
	};

	std::string read(const std::string& path);
	translation translate(const std::string& map);
	void check(const translated_script& script);
}
