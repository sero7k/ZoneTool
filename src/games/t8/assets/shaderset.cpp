#include <std_include.hpp>
#include "shaderset.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void compute_shader_set::read(zone_reader& reader, ComputeShaderSet* asset)
	{
		check_layout(reader, *asset, {&asset->shaders});
		const auto shaders = reader.read_array(asset->shaders, 7, asset->shaderCount);
		for (auto i = 0u; shaders && i < asset->shaderCount; i++)
		{
			const auto shader = reader.read_array(shaders[i], 7);
			if (!shader)
			{
				continue;
			}

			for (auto& program : shader->programs)
			{
				check_layout(reader, program, {&program.bytecode, &program.args});
				reader.read_array(program.bytecode, 0xFF, program.bytecodeSize);
				reader.read_array(program.args, 3, program.argCount);
			}
		}
	}
}
