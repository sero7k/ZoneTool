#include <std_include.hpp>

#include "../../include.hpp"
#include "scene_depth.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		bool is_single_read(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_LD:
			case D3D10_SB_OPCODE_SAMPLE:
			case D3D10_SB_OPCODE_SAMPLE_L:
			case D3D10_SB_OPCODE_SAMPLE_B:
				return true;
			default:
				return false;
			}
		}

		instruction_list make_linear_read(instruction_t read, const std::uint32_t slot, const std::uint32_t temp, const constant_row& near_plane)
		{
			const auto destination = read.operands[0];
			const auto depth = asm_::r(temp);
			read.operands[0] = depth.select("x").mask();
			read.operands[2] = asm_::t(slot).select("xyzw").swz();
			return assemble([&](auto& a)
			{
				a(read);
				a.lt(depth.select("y"), asm_::l(0.984375f), depth.select("x")); // view model depth range
				a.movc(depth.select("zw"), depth.select("yyyy"), asm_::l(0.0f, 0.0f, 64.0f, -63.0f), asm_::l(0.0f, 0.0f, 1.0f, 0.0f));
				a.mad(depth.select("x"), depth.select("z"), depth.select("x"), depth.select("w"));
				a.max(depth.select("x"), depth.select("x"), asm_::l(0.0f));
				a.movc(depth.select("y"), depth.select("y"), asm_::l(-0.1f), constant_operand(near_plane).select("x"));
				a.div(depth.select("x"), depth.select("y"), depth.select("x"));
				a.mov(destination, depth.select("xxxx"));
			});
		}

		void patch_depth_image(shader_stage& stage, const std::uint32_t slot)
		{
			remove_source_arg(stage, MTL_ARG_CODE_TEXTURE, slot);
			bind_code_texture(stage, slot, target::TEXTURE_SRC_CODE_FLOATZ);

			const auto temp = add_temps(stage, 1);
			const auto near_plane = bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_ZNEAR);
			auto& instructions = stage.program.get_instructions();
			instruction_list result;
			for (const auto& instruction : instructions)
			{
				if (!reads_resource(instruction, slot))
				{
					result.emplace_back(instruction);
					continue;
				}

				if (!is_single_read(instruction))
				{
					throw std::runtime_error(utils::string::va("scene depth read by opcode %u", instruction.opcode.type));
				}

				std::ranges::move(make_linear_read(instruction, slot, temp, near_plane), std::back_inserter(result));
			}

			instructions = std::move(result);
		}
	}

	void patch_scene_depth(shader_stage& stage)
	{
		for (const auto source : {TEXTURE_SRC_CODE_FLOATZ, TEXTURE_SRC_CODE_FLOATZ_HALF, TEXTURE_SRC_CODE_FLOATZ_QUARTER})
		{
			if (const auto slot = find_code_texture(stage, source))
			{
				patch_depth_image(stage, *slot);
			}
		}
	}
}
