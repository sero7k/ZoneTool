#include <std_include.hpp>
#include "shader.hpp"

namespace zonetool::t10
{
	namespace
	{
		template <typename Walk>
		void walk_compute_program(Walk& walk, ComputeShaderProgram*& field) // sub_28682A0
		{
			if (const auto program = walk.keyed(field, 1, 7))
			{
				walk.keyed(program->program, program->programSize, 3); // sub_28722F0
			}
		}

		template <typename Walk>
		void walk_lib_function(Walk& walk, LibShaderFunction*& field)
		{
			if (const auto function = walk.keyed(field, 1, 7))
			{
				walk.keyed(function->program, function->programSize, 3); // sub_2874370
			}
		}
	}

	template <typename Walk>
	void compute_shader::walk(Walk walk, ComputeShader& asset) // sub_2867F40
	{
		walk_compute_program(walk, asset.unknown8);
		walk_compute_program(walk, asset.unknown10);
		if (const auto programs = walk.keyed(asset.unknown20, asset.unknown20Count, 7))
		{
			for (auto i = 0u; i < asset.unknown20Count; i++)
			{
				walk_compute_program(walk, programs[i]);
			}
		}
	}

	template <typename Walk>
	void lib_shader::walk(Walk walk, MaterialLibShader& asset) // sub_28805F0
	{
		walk.keyed(asset.program, asset.programSize, 3); // sub_2874370
		if (const auto functions = walk.keyed(asset.functions, asset.functionCount, 7))
		{
			for (auto i = 0u; i < asset.functionCount; i++)
			{
				walk_lib_function(walk, functions[i]);
			}
		}
	}

	template class walked_asset<compute_shader, ComputeShader, ASSET_TYPE_COMPUTESHADER>;
	template class walked_asset<lib_shader, MaterialLibShader, ASSET_TYPE_LIBSHADER>;
}
