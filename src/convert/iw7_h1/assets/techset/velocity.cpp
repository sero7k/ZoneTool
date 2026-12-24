#include <std_include.hpp>

#include "../../include.hpp"
#include "velocity.hpp"

#include "args.hpp"
#include "program_analysis.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		std::uint32_t next_register(shader_stage& stage, const std::uint32_t signature)
		{
			auto result = 0u;
			for (const auto& element : stage.program.get_signatures()[signature])
			{
				result = std::max(result, element.register_ + 1);
			}

			return result;
		}

		std::uint32_t copy_clip_position(shader_stage& stage)
		{
			const auto output = dxbc::find_signature_element(stage.program, alys::shader::chunk_osgn, [](const dxbc::signature_element& element)
			{
				return element.name == "SV_POSITION";
			}, "SV_POSITION").register_;

			const auto temp = add_temps(stage, 1);
			instruction_list code;
			for (const auto& instruction : stage.program.get_instructions())
			{
				code.emplace_back(instruction);
				if (!dxbc::is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT
					&& instruction.operands[0].indices[0].value.uint32 == output)
				{
					auto copy = instruction;
					copy.operands[0] = dxbc::as_temp(copy.operands[0], temp);
					code.emplace_back(copy);
				}
			}

			stage.program.get_instructions() = std::move(code);
			return temp;
		}

		std::uint32_t add_vertex_id(shader_stage& stage)
		{
			const auto input = next_register(stage, alys::shader::chunk_isgn);
			stage.program.add_input("SV_VertexID", 0, "x", input, alys::shader::VERTID, alys::shader::format_uint, "x");
			insert_prologue(stage, assemble([&](auto& a)
			{
				a.dcl_input_sgv(asm_::v(input).select("x"), asm_::vertex_id);
			}));

			return input;
		}

		instruction_list load_previous_position(shader_stage& stage, const std::uint32_t position, const velocity_type type)
		{
			if (type == velocity_type::rigid)
			{
				const auto input = find_input(stage, "SV_POSITION", 0);
				return assemble([&](auto& a)
				{
					a.mov(asm_::r(position).select("xyz"), asm_::v(input).select("xyzx"));
				});
			}

			const auto parms = constant_operand(bind_code_constant(stage, ARG_GROUP_PER_PRIM, target::CONST_SRC_CODE_MODEL_VELOCITY_SKINNED_PARMS));
			const auto vertex = add_vertex_id(stage);
			insert_prologue(stage, assemble([&](auto& a)
			{
				a.dcl_resource_raw(asm_::t(SLOT_PREVIOUS_POSITIONS));
			}));

			return assemble([&](auto& a)
			{
				const auto offset = asm_::r(position);
				a.ftou(offset.select("xy"), parms.select("wzww"));
				a.imad(offset.select("x"), asm_::v(vertex).select("x"), offset.select("y"), offset.select("x"));
				a.ld_raw(offset.select("xyz"), offset.select("x"), asm_::t(SLOT_PREVIOUS_POSITIONS).select("xyzx"));
			});
		}

		void add_clip_output(shader_stage& stage, const std::uint32_t index, const std::uint32_t output)
		{
			stage.program.add_output("TEXCOORD", index, "xyzw", output, alys::shader::NONE, alys::shader::format_float, "");
			insert_prologue(stage, assemble([&](auto& a)
			{
				a.dcl_output(asm_::o(output).select("xyzw"));
			}));
		}

		void patch_vertex(shader_stage& stage, const std::uint32_t output, const velocity_type type)
		{
			auto& instructions = stage.program.get_instructions();
			dxbc::check_single_return(instructions, "velocity");

			const auto matrix = bind_code_constant(stage, ARG_GROUP_PER_PRIM, target::CONST_SRC_CODE_PREV_FRAME_TRANSPOSE_WORLD_MATRIX, 4);
			const auto clip = copy_clip_position(stage);
			const auto position = add_temps(stage, 4);
			const auto world = position + 1;
			const auto row = position + 2;
			const auto previous = position + 3;
			auto code = load_previous_position(stage, position, type);
			add_clip_output(stage, 14, output);
			add_clip_output(stage, 15, output + 1);

			const auto eye_offset = constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_PREV_FRAME_WORLD_MATRIX_EYE_OFFSET));
			const auto view_projection = std::to_array(
			{
				constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_PREV_FRAME_VIEWPROJECTION_MATRIX_R0)),
				constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_PREV_FRAME_VIEWPROJECTION_MATRIX_R1)),
				constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_PREV_FRAME_VIEWPROJECTION_MATRIX_R2)),
				constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_PREV_FRAME_VIEWPROJECTION_MATRIX_R3)),
			});

			const auto transform = assemble([&](auto& a)
			{
				a.mov(asm_::r(position).select("w"), asm_::l(1.0f));
				for (auto i = 0u; i < 4; i++)
				{
					const std::string component(1, "xyzw"[i]);
					const auto world_row = asm_::cb(matrix.buffer, matrix.row + i);
					a.mov(asm_::r(row).select("xyzw"), world_row.select("xyzw"));
					if (i < 3)
					{
						a.add(asm_::r(row).select("w"), world_row.select("w"), eye_offset.select(component).neg());
					}

					a.dp4(asm_::r(world).select(component), asm_::r(position).select("xyzw"), asm_::r(row).select("xyzw"));
				}

				a.mul(asm_::r(previous).select("xyzw"), asm_::r(world).select("xxxx"), view_projection[0].select("xyzw"));
				a.mad(asm_::r(previous).select("xyzw"), asm_::r(world).select("yyyy"), view_projection[1].select("xyzw"), asm_::r(previous).select("xyzw"));
				a.mad(asm_::r(previous).select("xyzw"), asm_::r(world).select("zzzz"), view_projection[2].select("xyzw"), asm_::r(previous).select("xyzw"));
				a.mad(asm_::r(previous).select("xyzw"), asm_::r(world).select("wwww"), view_projection[3].select("xyzw"), asm_::r(previous).select("xyzw"));
				a.mov(asm_::o(output).select("xyzw"), asm_::r(clip).select("xyzw"));
				a.mov(asm_::o(output + 1).select("xyzw"), asm_::r(previous).select("xyzw"));
			});

			code.insert(code.end(), transform.begin(), transform.end());
			instructions.insert(instructions.end() - 1, code.begin(), code.end());
			stage.name += velocity_suffix(type);
		}

		void add_clip_input(shader_stage& stage, const std::uint32_t index, const std::uint32_t input)
		{
			stage.program.add_input("TEXCOORD", index, "xyzw", input, alys::shader::NONE, alys::shader::format_float, "xyw");
			read_pixel_input(stage, "TEXCOORD", index, 0xB);
		}

		void remove_color_writes(instruction_list& instructions)
		{
			std::erase_if(instructions, [](const instruction_t& instruction)
			{
				return !dxbc::is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT;
			});
		}

		void patch_pixel(shader_stage& stage, const std::uint32_t input)
		{
			auto& instructions = stage.program.get_instructions();
			dxbc::check_single_return(instructions, "velocity");
			dxbc::check_writes_only_o0(stage.program, "velocity");
			remove_color_writes(instructions);

			add_clip_input(stage, 14, input);
			add_clip_input(stage, 15, input + 1);
			const auto parms = constant_operand(bind_code_constant(stage, ARG_GROUP_PER_OBJECT, target::CONST_SRC_CODE_MODEL_VELOCITY_PARMS));
			const auto size = constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_RENDER_TARGET_SIZE));
			const auto first_temp = add_temps(stage, 3);
			const auto code = assemble([&](auto& a) // encoding of vertcol_simple_zp_vel_nc
			{
				const auto velocity = asm_::r(first_temp);
				const auto linear = asm_::r(first_temp + 1);
				const auto root = asm_::r(first_temp + 2);
				a.div(velocity.select("xy"), asm_::v(input).select("xyxx"), asm_::v(input).select("wwww"));
				a.div(linear.select("xy"), asm_::v(input + 1).select("xyxx"), asm_::v(input + 1).select("wwww"));
				a.add(velocity.select("xy"), velocity.select("xyxx"), linear.select("xyxx").neg());
				a.mul(linear.select("xy"), parms.select("xxxx"), asm_::l(0.5f, -0.5f, 0.0f, 0.0f));
				a.mul(velocity.select("xy"), velocity.select("xyxx"), linear.select("xyxx"));
				a.mul(velocity.select("xy"), velocity.select("xyxx"), size.select("xyxx"));
				a.mul(linear.select("xy"), velocity.select("xyxx").abs(), asm_::l(0.25f, 0.25f, 0.0f, 0.0f));
				a.min(linear.select("xy"), linear.select("xyxx"), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
				a.add(root.select("xy"), velocity.select("xyxx").abs(), asm_::l(-4.0f, -4.0f, 0.0f, 0.0f));
				a.mul_sat(root.select("xy"), root.select("xyxx"), asm_::l(1.0f / 36.0f, 1.0f / 36.0f, 0.0f, 0.0f));
				a.sqrt(root.select("xy"), root.select("xyxx"));
				a.add(linear.select("xy"), linear.select("xyxx"), root.select("xyxx").neg());
				a.mad(linear.select("xy"), linear.select("xyxx"), asm_::l(0.5f, 0.5f, 0.0f, 0.0f), root.select("xyxx"));
				a.ge(velocity.select("xy"), velocity.select("xyxx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.movc(asm_::o(0).select("xy"), velocity.select("xyxx"), linear.select("xyxx"), linear.select("xyxx").neg());
				a.mov(asm_::o(0).select("zw"), asm_::l(0.0f, 0.0f, 0.0f, 1.0f));
			});

			instructions.insert(instructions.end() - 1, code.begin(), code.end());
			remove_dead_code(instructions);
			remove_unread_args(stage);
			stage.name += "_velocity";
		}
	}

	const char* velocity_suffix(const velocity_type type)
	{
		return type == velocity_type::rigid ? "_vrgd" : "_vskn";
	}

	shader_stage make_velocity_pixel(group_rows& rows)
	{
		shader_stage stage
		{
			.flag = target::MTL_SHADER_STAGE_PIXEL,
			.name = "opaque",
			.program = alys::shader::shader_object(alys::shader::pixelshader),
			.source_args = {},
			.target_args = {},
			.rows = &rows,
		};

		stage.program.add_output("SV_TARGET", 0, "xyzw", 0, alys::shader::TARGET, alys::shader::format_float, "");
		stage.program.get_instructions() = assemble([](auto& a)
		{
			a.dcl_globalFlags(asm_::refactoring_allowed);
			a.dcl_output(asm_::o(0).select("xyzw"));
			a.ret();
		});

		return stage;
	}

	void patch_velocity(shader_stage& vertex, shader_stage& pixel, const velocity_type type)
	{
		const auto first = next_register(vertex, alys::shader::chunk_osgn);
		patch_vertex(vertex, first, type);
		patch_pixel(pixel, first);
	}
}
