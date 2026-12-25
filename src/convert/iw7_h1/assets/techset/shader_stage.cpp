#include <std_include.hpp>

#include "../../include.hpp"
#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		void insert_declaration(shader_stage& stage, const instruction_list& declaration)
		{
			auto& instructions = stage.program.get_instructions();
			instructions.insert(instructions.begin() + first_code(instructions), declaration.begin(), declaration.end());
		}

		void remove_declaration(instruction_list& instructions, const std::uint32_t type, const std::uint32_t slot)
		{
			std::erase_if(instructions, [&](const instruction_t& instruction)
			{
				return dxbc::is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == type
					&& instruction.operands[0].indices[0].value.uint32 == slot;
			});
		}

		std::uint32_t find_free_slot(shader_stage& stage, const std::uint32_t operand_type)
		{
			std::set<std::uint32_t> taken;
			for (const auto& instruction : stage.program.get_instructions())
			{
				if (dxbc::is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == operand_type)
				{
					taken.insert(instruction.operands[0].indices[0].value.uint32);
				}
			}

			auto slot = 5u; // 1 to 4 are engine slots
			while (taken.contains(slot))
			{
				slot++;
			}

			return slot;
		}

		const source_arg* find_arg(const shader_stage& stage, const std::uint8_t type, const std::function<bool(const MaterialShaderArgument&)>& accept)
		{
			const auto entry = std::ranges::find_if(stage.source_args, [&](const source_arg& source)
			{
				return source.arg.type == type && accept(source.arg);
			});

			return entry != stage.source_args.end() ? &*entry : nullptr;
		}

		std::optional<std::uint32_t> find_slot(const shader_stage& stage, const std::uint8_t type, const std::uint32_t source)
		{
			const auto* entry = find_arg(stage, type, [&](const MaterialShaderArgument& arg)
			{
				return arg.u.codeSampler == source;
			});

			return entry ? std::optional<std::uint32_t>(entry->arg.dest) : std::nullopt;
		}

		target::MaterialShaderArgument make_arg(const shader_stage& stage, const target::MaterialShaderArgumentType type, const std::uint32_t slot)
		{
			target::MaterialShaderArgument arg{};
			arg.type = type;
			arg.shader = stage.flag;
			arg.dest = static_cast<unsigned short>(slot);
			return arg;
		}

		std::uint32_t next_material_row(const shader_stage& stage)
		{
			auto row = 0u;
			for (const auto& source : stage.source_args)
			{
				row = source.arg.type == MTL_ARG_MATERIAL_CONST ? std::max(row, source.arg.dest + 1u) : row;
			}

			for (const auto& target_arg : stage.target_args)
			{
				row = target_arg.arg.type == target::MTL_ARG_MATERIAL_CONST ? std::max(row, target_arg.arg.dest + 1u) : row;
			}

			return row;
		}
	}

	std::uint32_t add_temps(shader_stage& stage, const std::uint32_t count)
	{
		return dxbc::add_temps(stage.program.get_instructions(), count);
	}

	std::uint32_t find_input(shader_stage& stage, const char* name, const std::uint32_t index)
	{
		return dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [&](const dxbc::signature_element& element)
		{
			return element.name == name && element.semantic_index == index;
		}, name).register_;
	}

	bool has_input(shader_stage& stage, const char* name, const std::uint32_t index)
	{
		return std::ranges::any_of(stage.program.get_signatures()[alys::shader::chunk_isgn], [&](const dxbc::signature_element& element)
		{
			return element.name == name && element.semantic_index == index;
		});
	}

	alys::shader::operand_proxy::with_components position_input(shader_stage& stage)
	{
		const auto& element = dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
		{
			return entry.name == "TEXCOORD" && entry.semantic_index == 5;
		}, "TEXCOORD5");

		const auto x = alys::shader::component_x + static_cast<std::uint32_t>(std::countr_zero(static_cast<std::uint32_t>(element.mask)));
		return asm_::v(element.register_).select(x, x + 1, x + 2, x);
	}

	std::uint32_t read_pixel_input(shader_stage& stage, const char* name, const std::uint32_t index, const std::uint8_t mask)
	{
		auto& element = dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [&](const dxbc::signature_element& entry)
		{
			return entry.name == name && entry.semantic_index == index;
		}, name);

		element.mask |= mask;
		element.rw_mask |= mask;

		auto& instructions = stage.program.get_instructions();
		const auto declaration = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
		{
			return dxbc::is_input_ps_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == element.register_
				&& (instruction.operands[0].components.mask & element.mask);
		});

		if (declaration != instructions.end())
		{
			declaration->operands[0].components.mask |= mask;
			return element.register_;
		}

		operand_t input = asm_::v(element.register_).select("x").mask();
		input.components.mask = mask;
		insert_declaration(stage, assemble([&](auto& a)
		{
			a.dcl_input_ps(input, asm_::linear);
		}));

		return element.register_;
	}

	std::uint32_t find_free_texture(shader_stage& stage)
	{
		return find_free_slot(stage, D3D10_SB_OPERAND_TYPE_RESOURCE);
	}

	std::uint32_t find_free_sampler(shader_stage& stage)
	{
		return find_free_slot(stage, D3D10_SB_OPERAND_TYPE_SAMPLER);
	}

	std::optional<constant_row> find_code_constant(const shader_stage& stage, const std::int32_t source)
	{
		const auto* entry = find_arg(stage, MTL_ARG_CODE_CONST, [&](const MaterialShaderArgument& arg)
		{
			return arg.u.codeConst.index == source;
		});

		return entry ? std::optional<constant_row>({entry->group, entry->arg.dest}) : std::nullopt;
	}

	std::optional<std::uint32_t> find_code_texture(const shader_stage& stage, const std::int32_t source)
	{
		return find_slot(stage, MTL_ARG_CODE_TEXTURE, source);
	}

	std::optional<std::uint32_t> find_code_sampler(const shader_stage& stage, const std::int32_t source)
	{
		return find_slot(stage, MTL_ARG_CODE_SAMPLER, source);
	}

	std::optional<std::uint32_t> find_material_texture(const shader_stage& stage, const std::uint32_t name_hash)
	{
		return find_slot(stage, MTL_ARG_MATERIAL_TEXTURE, name_hash);
	}

	void remove_source_arg(shader_stage& stage, const std::uint8_t type, const std::uint32_t slot)
	{
		std::erase_if(stage.source_args, [&](const source_arg& source)
		{
			return source.arg.type == type && source.arg.dest == slot;
		});
	}

	void add_code_constant(shader_stage& stage, const constant_row& constant, const std::int32_t source, const std::uint32_t row_count)
	{
		auto arg = make_arg(stage, target::MTL_ARG_CODE_CONST, constant.row);
		arg.u.codeConst = {static_cast<unsigned short>(source), 0, static_cast<unsigned char>(row_count)};
		stage.target_args.emplace_back(static_cast<arg_group>(constant.buffer), arg);
	}

	constant_row bind_code_constant(shader_stage& stage, const arg_group group, const std::int32_t source, const std::uint32_t row_count)
	{
		const auto existing = std::ranges::find_if(stage.target_args, [&](const target_arg& entry)
		{
			return entry.group == group && entry.arg.type == target::MTL_ARG_CODE_CONST && entry.arg.u.codeConst.index == source;
		});

		if (existing != stage.target_args.end())
		{
			return {group, existing->arg.dest};
		}

		const constant_row constant{group, stage.rows->at(group)};
		stage.rows->at(group) += row_count;
		add_code_constant(stage, constant, source, row_count);
		return constant;
	}

	constant_row bind_material_constant(shader_stage& stage, const char* name)
	{
		const auto hash = hash_name(name);
		const auto existing = std::ranges::find_if(stage.target_args, [&](const target_arg& entry)
		{
			return entry.arg.type == target::MTL_ARG_MATERIAL_CONST && entry.arg.u.nameHash == hash;
		});

		if (existing != stage.target_args.end())
		{
			return {MATERIAL_CONSTANT_BUFFER, existing->arg.dest};
		}

		auto arg = make_arg(stage, target::MTL_ARG_MATERIAL_CONST, next_material_row(stage));
		arg.u.nameHash = hash;
		stage.target_args.emplace_back(ARG_GROUP_STABLE, arg);
		return {MATERIAL_CONSTANT_BUFFER, arg.dest};
	}

	void bind_code_texture(shader_stage& stage, const std::uint32_t slot, const std::int32_t source)
	{
		auto arg = make_arg(stage, target::MTL_ARG_CODE_TEXTURE, slot);
		arg.u.codeSampler = static_cast<unsigned int>(source);
		stage.target_args.emplace_back(ARG_GROUP_STABLE, arg);
	}

	void bind_code_sampler(shader_stage& stage, const std::uint32_t slot, const std::int32_t source)
	{
		auto arg = make_arg(stage, target::MTL_ARG_CODE_SAMPLER, slot);
		arg.u.codeSampler = static_cast<unsigned int>(source);
		stage.target_args.emplace_back(ARG_GROUP_STABLE, arg);
	}

	void bind_material_texture(shader_stage& stage, const std::uint32_t slot, const char* name)
	{
		auto arg = make_arg(stage, target::MTL_ARG_MATERIAL_TEXTURE, slot);
		arg.u.nameHash = hash_name(name);
		stage.target_args.emplace_back(ARG_GROUP_STABLE, arg);
	}

	void bind_material_sampler(shader_stage& stage, const std::uint32_t slot, const char* name)
	{
		auto arg = make_arg(stage, target::MTL_ARG_MATERIAL_SAMPLER, slot);
		arg.u.nameHash = hash_name(name);
		stage.target_args.emplace_back(ARG_GROUP_STABLE, arg);
	}

	void declare_texture(shader_stage& stage, const std::uint32_t slot, const std::uint32_t dimension)
	{
		remove_declaration(stage.program.get_instructions(), D3D10_SB_OPERAND_TYPE_RESOURCE, slot);
		insert_declaration(stage, assemble([&](auto& a)
		{
			a.dcl_resource(asm_::t(slot), dimension, dxbc::float4_type);
		}));
	}

	void declare_sampler(shader_stage& stage, const std::uint32_t slot, const std::uint32_t mode)
	{
		remove_declaration(stage.program.get_instructions(), D3D10_SB_OPERAND_TYPE_SAMPLER, slot);
		insert_declaration(stage, assemble([&](auto& a)
		{
			a.dcl_sampler(asm_::s(slot), mode);
		}));
	}

	void insert_prologue(shader_stage& stage, const instruction_list& code)
	{
		dxbc::insert_prologue(stage.program.get_instructions(), code);
	}
}
