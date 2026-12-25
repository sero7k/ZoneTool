#include <std_include.hpp>

#include "../../include.hpp"
#include "stage.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
		std::uint32_t get_code_texture(const std::uint32_t source)
		{
			switch (source)
			{
			case CODE_TEXTURE_SCENE_DEPTH:
				return target::TEXTURE_SRC_CODE_FLOATZ;
			case CODE_TEXTURE_EFFECT_LIGHTMAP_COLOR:
				return target::TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_COLOR;
			case CODE_TEXTURE_EFFECT_LIGHTMAP_SH:
				return target::TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH;
			case CODE_TEXTURE_RESOLVED_SCENE:
				return target::TEXTURE_SRC_CODE_RESOLVED_SCENE;
			default:
				if (source >= CODE_TEXTURE_FIRST_INTERFACE && source <= CODE_TEXTURE_LAST_INTERFACE || source == CODE_TEXTURE_DEBUG_OVERLAY) // not in IW7
				{
					return target::TEXTURE_SRC_CODE_BLACK;
				}

				throw std::runtime_error(utils::string::va("code texture %u has no IW7 texture", source));
			}
		}
	}

	std::uint32_t code_slot(const std::uint32_t source)
	{
		return CODE_SLOT_BASE + source;
	}

	constant_row code_row(const std::uint32_t source)
	{
		return {IW8_BUFFER_STABLE, CODE_ROW_BASE + source};
	}

	alys::shader::operand_proxy code_constant(const std::uint32_t source)
	{
		return constant_operand(code_row(source));
	}

	std::optional<std::uint32_t> find_stable_row(const shader_stage& stage, const std::uint32_t source)
	{
		const auto arg = std::ranges::find_if(stage.source_args, [&](const MaterialShaderArgument& entry)
		{
			return entry.type == MTL_ARG_CODE_CONST && entry.index == source;
		});

		return arg != stage.source_args.end() ? std::optional<std::uint32_t>(arg->dest) : std::nullopt;
	}

	std::optional<std::uint32_t> find_input(shader_stage& stage, const std::string& name, const std::uint32_t index)
	{
		for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_isgn])
		{
			if (element.name == name && element.semantic_index == index)
			{
				return element.register_;
			}
		}

		return {};
	}

	void replace_stable_constant(shader_stage& stage, const std::uint32_t source, const std::uint32_t code_constant)
	{
		if (const auto row = find_stable_row(stage, source))
		{
			replace_constant(stage.instructions(), {IW8_BUFFER_STABLE, *row}, code_row(code_constant));
		}
	}

	void replace_stable_constant(shader_stage& stage, const std::uint32_t source, const literal_row& values)
	{
		if (const auto row = find_stable_row(stage, source))
		{
			replace_constant(stage.instructions(), {IW8_BUFFER_STABLE, *row}, values);
		}
	}

	void insert_before_return(shader_stage& stage, const instruction_list& code)
	{
		auto& instructions = stage.instructions();
		dxbc::check_single_return(instructions, stage.name.data());
		const auto end = std::ranges::find_if(instructions, [](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_RET;
		});

		instructions.insert(end, code.begin(), code.end());
	}

	void bind_material_resources(shader_stage& stage)
	{
		const auto textures = collect_usage(stage.instructions()).textures;
		std::map<std::uint32_t, std::uint32_t> slots;
		for (const auto& arg : stage.source_args)
		{
			if (arg.type == MTL_ARG_MATERIAL_TEXTURE)
			{
				slots.emplace(arg.dest, LOCAL_SLOT_BASE + arg.index);
			}
			else if (arg.type == MTL_ARG_CODE_TEXTURE && textures.contains(arg.dest))
			{
				slots.emplace(arg.dest, code_slot(get_code_texture(arg.index)));
			}
		}

		auto& instructions = stage.instructions();
		relocate_slots(instructions, D3D10_SB_OPERAND_TYPE_RESOURCE, slots);
		for (auto& instruction : instructions)
		{
			for (const auto& [slot, local] : slots)
			{
				if (local >= CODE_SLOT_BASE || !dxbc::is_sample(instruction, local))
				{
					continue;
				}

				auto& sampler = instruction.operands[3].indices[0].value.uint32;
				stage.texture_samplers[local - LOCAL_SLOT_BASE].emplace(sampler);
				sampler += MATERIAL_SAMPLER_BASE;
				break;
			}
		}
	}

	void finish_stage(shader_stage& stage)
	{
		auto& instructions = stage.instructions();
		insert_prologue(instructions, stage.prologue);
		insert_prologue(instructions, stage.declarations);
		stage.prologue.clear();
		stage.declarations.clear();
		check_operands(instructions, stage.name);
		remove_dead_code(instructions);
		remove_unused_declarations(instructions);
		compact_temps(instructions);

		std::set<std::uint32_t> declared;
		for (const auto& instruction : instructions)
		{
			if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_SAMPLER)
			{
				declared.emplace(instruction.operands[0].indices[0].value.uint32);
			}
		}

		for (const auto sampler : collect_usage(instructions).samplers)
		{
			if (!declared.contains(sampler))
			{
				insert_prologue(instructions, assemble([&](auto& a)
				{
					a.dcl_sampler(asm_::s(sampler), asm_::mode_default);
				}));
			}
		}
	}
}
