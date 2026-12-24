#include <std_include.hpp>
#include "techset.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_program(zone_reader& reader, MaterialShaderProgram*& field)
		{
			if (const auto program = reader.read_array(field, 7))
			{
				check_layout(reader, *program, {&program->bytecode});
				reader.read_array(program->bytecode, 0xFF, program->bytecodeSize);
			}
		}

		void read_shader_set(zone_reader& reader, MaterialShaderSet*& field)
		{
			const auto shader_set = reader.read_array(field, 7);
			if (!shader_set)
			{
				return;
			}

			reader.read_array(shader_set->layout, 7);
			for (const auto stage : {0, 3, 1, 2, 4, 5})
			{
				read_program(reader, shader_set->programs[stage]);
			}
			reader.read_array(shader_set->info, 7);
		}

		void read_draw_method(zone_reader& reader, MaterialDrawMethod& method)
		{
			reader.read_array(method.args, 3, method.argCounts[0] + method.argCounts[1]);
			reader.read_array(method.values, 3, method.valueCount);
			read_shader_set(reader, method.shaderSet);

			if (const auto debug_data = reader.read_array(method.debugData, 7))
			{
				reader.read_array(debug_data->data, 0);
			}
		}
	}

	void techset::read(zone_reader& reader, MaterialTechniqueSet* asset)
	{
		check_pointers(reader, asset, offsetof(MaterialTechniqueSet, techniques), {});
		for (auto& field : asset->techniques)
		{
			const auto technique = reader.read_array(field, 7);
			if (!technique)
			{
				continue;
			}

			for (auto& method : technique->drawMethods)
			{
				read_draw_method(reader, method);
			}
			reader.read_array(technique->hashes, 7, technique->hashCount);
		}
	}
}
