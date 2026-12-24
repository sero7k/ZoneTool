#include <std_include.hpp>
#include "shaderset.hpp"
#include "material.hpp"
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
				reader.read_array(program.bytecode, 0xFF, program.bytecodeSize);
				reader.read_array(program.args, 3, program.argCount);
				read_texture_table(reader, program.textureTable, program.textureCount);
				reader.read_array(program.samplerTable, 15, program.samplerCount);
			}
		}
	}

	namespace
	{
		void read_render_targets_unknown18_unknown18(zone_reader& reader, RenderTargetsUnknown18Unknown18& value)
		{
			if (const auto unknown20 = reader.read_array(value.unknown20, 7))
			{
				read_render_targets_unknown18_unknown18(reader, *unknown20);
			}
			if (const auto unknown28 = reader.read_array(value.unknown28, 7))
			{
				reader.read_array(unknown28->unknown10, 7);
			}
		}
	}

	void hw_platform::read(zone_reader& reader, HwPlatform* asset)
	{
		for (auto& entry : asset->unknown10)
		{
			reader.read_array(entry.unknown8, 7, entry.unknown8Count);
		}
	}

	void render_targets::read(zone_reader& reader, RenderTargets* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			if (const auto unknown18_data = reader.read_array(unknown18[i].unknown18, 7))
			{
				read_render_targets_unknown18_unknown18(reader, *unknown18_data);
			}

			const auto unknown28 = reader.read_array(unknown18[i].unknown28, 7, unknown18[i].unknown28Count);
			for (auto j = 0ull; unknown28 && j < unknown18[i].unknown28Count; j++)
			{
				if (const auto unknown0 = reader.read_array(unknown28[j].unknown0, 7))
				{
					read_render_targets_unknown18_unknown18(reader, *unknown0);
				}
			}
		}
	}
}
