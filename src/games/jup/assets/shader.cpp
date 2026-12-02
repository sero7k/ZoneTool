#include <std_include.hpp>
#include "shader.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_program(Walk& walk, T*& field)
		{
			if (const auto program = walk.array(field, 1, 7))
			{
				walk.string(program->debugName);
				walk.array(program->program, program->programSize, 3);
			}
		}
	}

	template <typename Walk>
	void compute_shader::walk(Walk walk, ComputeShader& asset)
	{
		walk.string(asset.debugName);
		walk_program(walk, asset.unknown10);
		walk_program(walk, asset.unknown18);
		if (const auto programs = walk.array(asset.unknown28, asset.unknown28Count, 7))
		{
			for (auto i = 0u; i < asset.unknown28Count; i++)
			{
				walk_program(walk, programs[i]);
			}
		}
	}

	template <typename Walk>
	void lib_shader::walk(Walk walk, MaterialLibShader& asset)
	{
		walk.string(asset.debugName);
		walk.array(asset.program, asset.programSize, 3);
		if (const auto functions = walk.array(asset.functions, asset.functionCount, 7))
		{
			for (auto i = 0u; i < asset.functionCount; i++)
			{
				walk_program(walk, functions[i]);
			}
		}
	}

	template class walked_asset<compute_shader, ComputeShader, ASSET_TYPE_COMPUTESHADER>;
	template class walked_asset<lib_shader, MaterialLibShader, ASSET_TYPE_LIBSHADER>;
}
