#include <std_include.hpp>
#include "rawfile.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void write_file(const std::string& path, const void* data, const std::size_t size)
		{
			filesystem::file file(path);
			file.open("wb");
			if (file.get_fp() && data)
			{
				file.write(data, size, 1);
			}

			file.close();
		}
	}

	void rawfile::read(zone_reader& reader, RawFile* asset)
	{
		check_layout(reader, *asset, {&asset->buffer});
		reader.read_array(asset->buffer, 15, asset->len + 1);
	}

	void rawfile::dump(RawFile* asset)
	{
		write_file(std::format("rawfile/{}", xhash_name(asset->name)), asset->buffer, std::max(0, asset->len));
	}

	void script_parse_tree::read(zone_reader& reader, ScriptParseTree* asset)
	{
		check_layout(reader, *asset, {&asset->buffer});
		reader.read_array(asset->buffer, 31, asset->len + 1);
	}

	void script_parse_tree::dump(ScriptParseTree* asset)
	{
		write_file(std::format("scriptparsetree/{}.gscc", xhash_name(asset->name)), asset->buffer, std::max(0, asset->len));
	}

	void raw_string::read(zone_reader& reader, RawString* asset)
	{
		check_layout(reader, *asset, {&asset->string});
		reader.read_string(asset->string);
	}

	void localize::read(zone_reader& reader, LocalizeEntry* asset)
	{
		check_layout(reader, *asset, {&asset->value});
		reader.read_string(asset->value);
	}
}
