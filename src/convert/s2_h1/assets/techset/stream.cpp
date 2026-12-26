#include <std_include.hpp>

#include "../../include.hpp"
#include "stream.hpp"

#include <formats/dxbc.hpp>

namespace zonetool::s2::converter::h1::techset
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;

		constexpr auto object_buffer = 1u;
		constexpr auto material_buffer = 4u;
		constexpr auto tangent_scale = 1.0f / 2048.0f;
		constexpr auto start_width_scale = 1.0f / 256.0f;
		constexpr auto end_width_scale = 16.0f;
		constexpr auto displacement_scale = 2.0f;

		struct stream_rows
		{
			std::uint32_t start;
			std::uint32_t end;
			std::uint32_t width;
			std::uint32_t twist;
		};

		std::optional<std::uint32_t> find_row(const MaterialPass& pass, const std::int32_t constant)
		{
			for (auto i = 0; i < pass.perObjArgCount; i++)
			{
				const auto& arg = pass.args[pass.perPrimArgCount + i];
				if (arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == constant)
				{
					return arg.dest;
				}
			}

			return {};
		}

		bool reads_displacement(const instruction_t& instruction)
		{
			return !dxbc::is_declaration(instruction) && instruction.opcode.type == D3D10_SB_OPCODE_MUL
				&& std::ranges::any_of(instruction.operands, [](const operand_t& operand)
			{
				return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == material_buffer
					&& operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE && operand.components.names[0] == 0;
			});
		}

		void redirect_row(operand_t& operand, const std::uint32_t row, const std::uint32_t temp)
		{
			if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == object_buffer
				&& operand.indices[1].value.uint32 == row)
			{
				operand = dxbc::as_temp(operand, temp);
			}
		}

		std::string unpack_curve(const MaterialVertexShader* source, const stream_rows& rows)
		{
			auto shader = alys::shader::shader_object::parse({reinterpret_cast<const char*>(source->prog.loadDef.program), source->prog.loadDef.programSize});
			auto& instructions = shader.get_instructions();
			const auto temps = std::ranges::find_if(instructions, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS;
			});

			const auto displacement = std::ranges::find_if(instructions, reads_displacement);
			if (temps == instructions.end() || displacement == instructions.end())
			{
				throw std::runtime_error(utils::string::va("stream shader \"%s\" has no displacement", source->name));
			}

			const auto first_temp = temps->operands[0].custom.u.value;
			temps->operands[0].custom.u.value = first_temp + 5;
			const auto packed = asm_::r(first_temp);
			const auto start_tangent = asm_::r(first_temp + 1);
			const auto end_tangent = asm_::r(first_temp + 2);
			const auto width = asm_::r(first_temp + 3);
			const auto twist = asm_::r(first_temp + 4);
			const auto start = asm_::cb(object_buffer, rows.start);
			const auto end = asm_::cb(object_buffer, rows.end);

			alys::shader::shader_object scratch;
			auto a = scratch.get_assembler();
			a.frc(packed.select("xyzw"), start.select("xyzw").swz());
			a.add(start_tangent.select("xyzw"), start.select("xyzw").swz(), dxbc::negate(packed.select("xyzw").swz()));
			a.mul(width.select("xy"), start_tangent.select("wwww").swz(), asm_::l(start_width_scale, start_width_scale, 0.0f, 0.0f));
			a.mul(width.select("zw"), packed.select("wwww").swz(), asm_::l(0.0f, 0.0f, end_width_scale, end_width_scale));
			a.mul(start_tangent.x(), start_tangent.select("xxxx").swz(), asm_::l(tangent_scale));
			a.mov(start_tangent.select("yz"), start.select("xyzx").swz());
			a.frc(end_tangent.w(), end.select("xxxx").swz());
			a.add(end_tangent.x(), end.select("xxxx").swz(), dxbc::negate(end_tangent.select("wwww").swz()));
			a.mul(end_tangent.x(), end_tangent.select("xxxx").swz(), asm_::l(tangent_scale));
			a.mov(end_tangent.select("yz"), end.select("xyzx").swz());
			a.mov(twist.select("xyzw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));

			for (auto& instruction : instructions)
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					redirect_row(operand, rows.start, first_temp + 1);
					redirect_row(operand, rows.end, first_temp + 2);
					redirect_row(operand, rows.width, first_temp + 3);
					redirect_row(operand, rows.twist, first_temp + 4);
				}
			}

			alys::shader::shader_object scale;
			auto b = scale.get_assembler();
			b.mul(packed.x(), packed.select("xxxx").swz(), asm_::l(displacement_scale));
			auto& scale_code = scale.get_instructions();
			instruction_t apply{};
			apply.opcode = alys::shader::detail::create_opcode(D3D10_SB_OPCODE_MUL);
			apply.operands = {displacement->operands[0], displacement->operands[1], packed.select(0).scalar()};
			const auto next = instructions.insert(displacement + 1, apply);
			instructions.insert(next, scale_code.begin(), scale_code.end());

			const auto first = std::ranges::find_if_not(instructions, dxbc::is_declaration);
			auto& code = scratch.get_instructions();
			instructions.insert(first, code.begin(), code.end());
			return shader.serialize();
		}

		std::string unpack_fade(const MaterialPixelShader* source, const std::uint32_t row)
		{
			auto shader = alys::shader::shader_object::parse({reinterpret_cast<const char*>(source->prog.loadDef.program), source->prog.loadDef.programSize});
			auto& instructions = shader.get_instructions();
			const auto temps = std::ranges::find_if(instructions, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS;
			});

			if (temps == instructions.end())
			{
				return {reinterpret_cast<const char*>(source->prog.loadDef.program), source->prog.loadDef.programSize};
			}

			const auto temp = temps->operands[0].custom.u.value;
			temps->operands[0].custom.u.value = temp + 1;
			for (auto& instruction : instructions)
			{
				if (!dxbc::is_declaration(instruction))
				{
					for (auto& operand : instruction.operands)
					{
						redirect_row(operand, row, temp);
					}
				}
			}

			alys::shader::shader_object scratch;
			auto a = scratch.get_assembler();
			a.frc(asm_::r(temp).select("xyzw"), asm_::cb(object_buffer, row).select("xxxx").swz());
			const auto first = std::ranges::find_if_not(instructions, dxbc::is_declaration);
			auto& code = scratch.get_instructions();
			instructions.insert(first, code.begin(), code.end());
			return shader.serialize();
		}

		template <typename Shader, typename Patch>
		Shader* patch_shader(Shader* source, utils::memory::allocator& allocator, const Patch& patch)
		{
			static std::unordered_map<const Shader*, Shader*> patched;
			auto& shader = patched[source];
			if (!shader)
			{
				const auto program = patch(source);
				shader = allocator.allocate<Shader>();
				*shader = *source;
				shader->prog.loadDef.program = allocator.allocate_array<unsigned char>(program.size());
				shader->prog.loadDef.programSize = static_cast<unsigned int>(program.size());
				std::memcpy(shader->prog.loadDef.program, program.data(), program.size());
			}

			return shader;
		}
	}

	MaterialPass unpack_stream(const MaterialPass& pass, utils::memory::allocator& allocator)
	{
		const auto start = find_row(pass, CONST_SRC_CODE_FLAMETHROWER_PARAMS_2);
		const auto end = find_row(pass, CONST_SRC_CODE_FLAMETHROWER_PARAMS_3);
		const auto width = find_row(pass, CONST_SRC_CODE_FLAMETHROWER_PARAMS_5);
		const auto fade = find_row(pass, CONST_SRC_CODE_FLAMETHROWER_PARAMS_6);
		if (!start || !end || !width || !fade)
		{
			return pass;
		}

		auto result = pass;
		if (pass.vertexShader && pass.vertexShader->prog.loadDef.program)
		{
			result.vertexShader = patch_shader(pass.vertexShader, allocator, [&](const MaterialVertexShader* source)
			{
				return unpack_curve(source, {*start, *end, *width, *fade});
			});
		}

		if (pass.pixelShader && pass.pixelShader->prog.loadDef.program)
		{
			result.pixelShader = patch_shader(pass.pixelShader, allocator, [&](const MaterialPixelShader* source)
			{
				return unpack_fade(source, *fade);
			});
		}

		return result;
	}
}
