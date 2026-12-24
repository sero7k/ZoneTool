#include <std_include.hpp>

#include "../../include.hpp"
#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		bool is_integer_instruction(const instruction_t& instruction)
		{
			switch (instruction.opcode.type)
			{
			case D3D10_SB_OPCODE_IADD:
			case D3D10_SB_OPCODE_IMAD:
			case D3D10_SB_OPCODE_IMAX:
			case D3D10_SB_OPCODE_IMIN:
			case D3D10_SB_OPCODE_IMUL:
			case D3D10_SB_OPCODE_IEQ:
			case D3D10_SB_OPCODE_IGE:
			case D3D10_SB_OPCODE_ILT:
			case D3D10_SB_OPCODE_INE:
			case D3D10_SB_OPCODE_ITOF:
				return true;
			default:
				return false;
			}
		}

		std::uint32_t apply_modifiers(const operand_t& operand, std::uint32_t value, const bool is_integer)
		{
			for (const auto& extension : operand.extensions)
			{
				if (extension.type != D3D10_SB_EXTENDED_OPERAND_MODIFIER)
				{
					continue;
				}

				const auto absolute = extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABS || extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABSNEG;
				const auto negative = extension.modifier == D3D10_SB_OPERAND_MODIFIER_NEG || extension.modifier == D3D10_SB_OPERAND_MODIFIER_ABSNEG;
				if (is_integer)
				{
					value = absolute ? static_cast<std::uint32_t>(std::abs(static_cast<std::int32_t>(value))) : value;
					value = negative ? 0u - value : value;
				}
				else
				{
					value = absolute ? value & 0x7FFFFFFFu : value;
					value = negative ? value ^ 0x80000000u : value;
				}
			}

			return value;
		}

		void replace_constant(operand_t& operand, const constant_row& constant, const literal_row& values, const bool is_integer)
		{
			if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != constant.buffer
				|| operand.indices[1].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32 || operand.indices[1].value.uint32 != constant.row)
			{
				return;
			}

			const auto value = [&](const std::uint32_t component)
			{
				return apply_modifiers(operand, values[operand.components.names[component]], is_integer);
			};

			operand = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE
				? dxbc::uint_literal(value(0)) : dxbc::uint_literals(value(0), value(1), value(2), value(3));
		}

		std::size_t first_code(const instruction_list& instructions)
		{
			const auto first = std::ranges::find_if(instructions, [](const instruction_t& instruction)
			{
				return !dxbc::is_declaration(instruction);
			});

			return static_cast<std::size_t>(first - instructions.begin());
		}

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

	literal_row float_row(const float x, const float y, const float z, const float w)
	{
		return {std::bit_cast<std::uint32_t>(x), std::bit_cast<std::uint32_t>(y), std::bit_cast<std::uint32_t>(z), std::bit_cast<std::uint32_t>(w)};
	}

	std::uint32_t add_temps(shader_stage& stage, const std::uint32_t count)
	{
		auto& instructions = stage.program.get_instructions();
		const auto declaration = std::ranges::find_if(instructions, [](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS;
		});

		if (declaration == instructions.end())
		{
			insert_declaration(stage, assemble([&](auto& a)
			{
				a.dcl_temps(count);
			}));

			return 0;
		}

		auto& temps = declaration->operands[0].custom.u.value;
		const auto first = temps;
		temps += count;
		return first;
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

	std::vector<source_arg> collect_args(const MaterialPass& pass, const std::uint8_t stage)
	{
		std::vector<source_arg> result;
		const auto counts = std::to_array<std::uint32_t>({pass.perPrimArgCount, pass.perObjArgCount, pass.stableArgCount});
		const auto* arg = pass.args;
		for (auto group = 0u; group < counts.size(); group++)
		{
			for (auto i = 0u; i < counts[group]; i++, arg++)
			{
				if (arg->shader & stage)
				{
					result.emplace_back(static_cast<arg_group>(group), *arg);
				}
			}
		}

		return result;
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

	std::uint32_t hash_name(const char* name)
	{
		auto hash = 0u;
		for (; *name; name++)
		{
			hash = (static_cast<unsigned char>(*name) | 0x20u) ^ (hash * 33u);
		}

		return hash;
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
		auto& instructions = stage.program.get_instructions();
		instructions.insert(instructions.begin() + first_code(instructions), code.begin(), code.end());
	}

	void replace_range(instruction_list& instructions, const std::size_t begin, const std::size_t end, const instruction_list& code)
	{
		instructions.erase(instructions.begin() + begin, instructions.begin() + end);
		instructions.insert(instructions.begin() + begin, code.begin(), code.end());
	}

	void replace_constant(instruction_list& instructions, const constant_row& constant, const literal_row& values)
	{
		for (auto& instruction : instructions)
		{
			if (dxbc::is_declaration(instruction))
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				replace_constant(operand, constant, values, is_integer_instruction(instruction));
			}
		}
	}

	void replace_constant(instruction_list& instructions, const constant_row& constant, const constant_row& value)
	{
		for (auto& instruction : instructions)
		{
			if (dxbc::is_declaration(instruction))
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				dxbc::relocate_constant_row(operand, constant.buffer, constant.row, value.row, value.buffer);
			}
		}
	}

	void remove_unused_declarations(instruction_list& instructions)
	{
		const auto usage = collect_usage(instructions);
		std::erase_if(instructions, [&](const instruction_t& instruction)
		{
			if (!dxbc::is_declaration(instruction) || instruction.operands.empty())
			{
				return false;
			}

			const auto slot = instruction.operands[0].indices[0].value.uint32;
			switch (instruction.operands[0].type)
			{
			case D3D10_SB_OPERAND_TYPE_RESOURCE:
				return !usage.textures.contains(slot);
			case D3D10_SB_OPERAND_TYPE_SAMPLER:
				return !usage.samplers.contains(slot);
			case D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER:
				return !usage.rows.contains(slot) && !usage.whole_buffers.contains(slot);
			default:
				return false;
			}
		});

		std::map<std::uint32_t, std::uint32_t> missing_buffers;
		for (const auto& [slot, rows] : usage.rows)
		{
			missing_buffers[slot] = *rows.rbegin() + 1;
		}

		for (auto& instruction : instructions)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER)
			{
				continue;
			}

			auto& size = instruction.operands[0].indices[1].value.uint32;
			const auto slot = instruction.operands[0].indices[0].value.uint32;
			const auto rows = missing_buffers.find(slot);
			if (rows != missing_buffers.end())
			{
				size = usage.whole_buffers.contains(slot) ? std::max(size, rows->second) : rows->second;
				missing_buffers.erase(rows);
			}
		}

		for (const auto& [slot, rows] : missing_buffers)
		{
			const auto declaration = assemble([&](auto& a)
			{
				a.dcl_constantbuffer(asm_::cb(slot, rows), asm_::immediate_indexed);
			});

			instructions.insert(instructions.begin() + first_code(instructions), declaration.begin(), declaration.end());
		}
	}

	bool reads_resource(const instruction_t& instruction, const std::uint32_t slot)
	{
		return !dxbc::is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return dxbc::is_resource(operand, slot);
		});
	}

	bool reads_temp(const instruction_t& instruction, const std::uint32_t temp, const std::uint8_t mask)
	{
		if (dxbc::is_declaration(instruction))
		{
			return false;
		}

		const auto written = !instruction.operands.empty() && dxbc::is_destination(instruction.operands[0]) ? instruction.operands[0].components.mask : std::uint8_t{0xF};
		return std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP && !dxbc::is_destination(operand) && operand.indices[0].value.uint32 == temp
				&& (dxbc::read_components(operand, written, instruction.opcode.type) & mask);
		});
	}

	bool writes_temp(const instruction_t& instruction, const std::uint32_t temp, const std::uint8_t mask)
	{
		return !dxbc::is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP && dxbc::is_destination(operand) && operand.indices[0].value.uint32 == temp
				&& (operand.components.mask & mask);
		});
	}

	bool reads_constant(const instruction_t& instruction, const constant_row& constant)
	{
		return !dxbc::is_declaration(instruction) && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == constant.buffer
				&& operand.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && operand.indices[1].value.uint32 == constant.row;
		});
	}

	bool is_structured_load(const instruction_t& instruction, const std::uint32_t slot)
	{
		return instruction.opcode.type == D3D11_SB_OPCODE_LD_STRUCTURED && dxbc::is_resource(instruction.operands[3], slot);
	}

	std::uint32_t literal_offset(const operand_t& operand)
	{
		if (operand.type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
		{
			throw std::runtime_error("structured load has a dynamic offset");
		}

		return operand.immediate_values[0].uint32;
	}

	std::size_t find_block_end(const instruction_list& instructions, const std::size_t begin)
	{
		auto depth = 0;
		for (auto i = begin; i < instructions.size(); i++)
		{
			switch (instructions[i].opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
				depth++;
				break;
			case D3D10_SB_OPCODE_ENDIF:
			case D3D10_SB_OPCODE_ENDLOOP:
			case D3D10_SB_OPCODE_ENDSWITCH:
				if (--depth == 0)
				{
					return i;
				}
				break;
			default:
				break;
			}
		}

		throw std::runtime_error("shader block has no end");
	}

	std::optional<std::size_t> find_block_else(const instruction_list& instructions, const std::size_t begin, const std::size_t end)
	{
		for (auto i = begin + 1; i < end; i++)
		{
			switch (instructions[i].opcode.type)
			{
			case D3D10_SB_OPCODE_IF:
			case D3D10_SB_OPCODE_LOOP:
			case D3D10_SB_OPCODE_SWITCH:
				i = find_block_end(instructions, i);
				break;
			case D3D10_SB_OPCODE_ELSE:
				return i;
			default:
				break;
			}
		}

		return {};
	}

	instruction_list get_else_code(const instruction_list& instructions, const std::size_t begin, const std::size_t end)
	{
		const auto else_position = find_block_else(instructions, begin, end);
		return else_position ? instruction_list(instructions.begin() + *else_position + 1, instructions.begin() + end) : instruction_list{};
	}

	alys::shader::operand_proxy constant_operand(const constant_row& constant)
	{
		return asm_::cb(constant.buffer, constant.row);
	}

	void emit_bytes_to_dword(alys::shader::assembler& a, const std::uint32_t temp)
	{
		const auto value = asm_::r(temp);
		a.mad(value.select("xyzw"), value.select("xyzw"), asm_::l(255.0f, 255.0f, 255.0f, 255.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
		a.ftou(value.select("xyzw"), value.select("xyzw"));
		a.ishl(value.select("yzw"), value.select("xyzw"), dxbc::uint_literals(0, 8, 16, 24));
		a.or_(value.select("xz"), value.select("xxzx"), value.select("yxwx"));
		a.or_(value.select("x"), value.select("x"), value.select("z"));
	}

	void emit_halves_to_dwords(alys::shader::assembler& a, const std::uint32_t temp)
	{
		const auto value = asm_::r(temp);
		a.mad(value.select("xyzw"), value.select("xyzw"), asm_::l(65535.0f, 65535.0f, 65535.0f, 65535.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
		a.ftou(value.select("xyzw"), value.select("xyzw"));
		a.ishl(value.select("yw"), value.select("xyzw"), dxbc::uint_literals(0, 16, 0, 16));
		a.or_(value.select("xy"), value.select("xzxx"), value.select("ywyy"));
	}
}
