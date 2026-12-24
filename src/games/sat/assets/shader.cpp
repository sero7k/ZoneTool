#include <std_include.hpp>
#include "shader.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_compute_program(Walk& walk, ComputeShaderProgram*& field)
		{
			if (const auto program = walk.shared_array(field, 1, 7))
			{
				walk.shared_array(program->program, program->programSize, 3);
			}
		}

		template <typename Walk>
		void walk_compute_programs(Walk& walk, ComputeShaderPrograms*& field)
		{
			if (const auto variants = walk.shared_array(field, 1, 7))
			{
				for (auto& program : variants->programs)
				{
					walk_compute_program(walk, program);
				}
			}
		}

		template <typename Walk>
		void walk_lib_function(Walk& walk, LibShaderFunction*& field)
		{
			if (const auto function = walk.array(field, 1, 7))
			{
				walk.array(function->program, function->programSize, 3);
			}
		}
	}

	template <typename Walk>
	void compute_shader::walk(Walk walk, ComputeShader& asset)
	{
		walk_compute_programs(walk, asset.unknown10);
		walk_compute_programs(walk, asset.unknown18);
		if (const auto programs = walk.shared_array(asset.unknown20, asset.unknown20Count, 7))
		{
			for (auto i = 0u; i < asset.unknown20Count; i++)
			{
				walk_compute_programs(walk, programs[i]);
			}
		}
	}

	template <typename Walk>
	void lib_shader::walk(Walk walk, MaterialLibShader& asset)
	{
		walk.shared_array(asset.program, asset.programSize, 3);
		if (const auto functions = walk.array(asset.functions, asset.functionCount, 7))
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
