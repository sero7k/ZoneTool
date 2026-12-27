#include <std_include.hpp>

#include "../../include.hpp"
#include "effect_vertex.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		void append(instruction_list& code, const instruction_list& more)
		{
			code.insert(code.end(), more.begin(), more.end());
		}

		instruction_list make_axes(const std::uint32_t record)
		{
			const auto position = asm_::r(record + PARTICLE_POSITION);
			const auto normal = asm_::r(record + PARTICLE_NORMAL);
			const auto axis_u = asm_::r(record + PARTICLE_AXIS_U);
			const auto axis_v = asm_::r(record + PARTICLE_AXIS_V);
			return assemble([&](auto& a)
			{
				a.mov(position.select("xyz"), asm_::v(EFFECT_INPUT_POSITION).select("xyzx"));
				a.mov(position.select("w"), asm_::l(0.0f));
				a.mad(normal.select("xyz"), asm_::v(EFFECT_INPUT_NORMAL).select("xyzx"), asm_::l(2.0f, 2.0f, 2.0f, 0.0f), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
				a.mad(axis_u.select("xyz"), asm_::v(EFFECT_INPUT_TANGENT).select("xyzx"), asm_::l(2.0f, 2.0f, 2.0f, 0.0f), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
				a.mul(axis_v.select("xyz"), normal.select("zxyz"), axis_u.select("yzxy"));
				a.mad(axis_v.select("xyz"), normal.select("yzxy"), axis_u.select("zxyz"), axis_v.select("xyzx").neg());
				a.mov(axis_v.select("w"), asm_::l(0.0f));
			});
		}

		instruction_list make_color(shader_stage& stage, const std::uint32_t record, const usage target_usage)
		{
			const auto input = asm_::v(EFFECT_INPUT_COLOR);
			const auto color = asm_::r(record + PARTICLE_COLOR);
			const auto emissive = asm_::r(record + PARTICLE_NORMAL).select("w");
			if (target_usage != usage::effect_emissive)
			{
				return assemble([&](auto& a)
				{
					a.mov(color.select("xyzw"), input.select("xyzw"));
					a.mov(emissive, asm_::l(1.0f));
				});
			}

			const auto first = constant_operand(bind_material_constant(stage, "effectColor0"));
			const auto second = constant_operand(bind_material_constant(stage, "effectColor1"));
			return assemble([&](auto& a)
			{
				a.mul(color.select("xyz"), input.select("xxxx"), first.select("xyzx"));
				a.mad(color.select("xyz"), input.select("yyyy"), second.select("xyzx"), color.select("xyzx"));
				a.mov(color.select("w"), input.select("w"));
				a.mov(emissive, input.select("z"));
			});
		}

		instruction_list make_atlas_frame(shader_stage& stage, const std::uint32_t record)
		{
			const auto atlas = constant_operand(bind_material_constant(stage, "effectAtlas"));
			const auto blend = asm_::r(record + PARTICLE_AXIS_U).select("w");
			const auto uv = asm_::r(record + PARTICLE_UV);
			const auto cell = asm_::r(record + PARTICLE_NEXT_FRAME);
			const auto frame = asm_::r(record + PARTICLE_SIZE);
			return assemble([&](auto& a)
			{
				a.mul(frame.select("x"), atlas.select("x"), atlas.select("y"));
				a.div(frame.select("y"), asm_::v(EFFECT_INPUT_POSITION).select("w"), frame.select("x"));
				a.frc(frame.select("y"), frame.select("y"));
				a.mul(frame.select("y"), frame.select("y"), frame.select("x"));
				a.round_ni(cell.select("x"), frame.select("y"));
				a.add(blend, frame.select("y"), cell.select("x").neg());
				a.add(cell.select("y"), cell.select("x"), asm_::l(1.0f));
				a.lt(frame.select("x"), cell.select("y"), frame.select("x"));
				a.and_(cell.select("y"), cell.select("y"), frame.select("x"));
				a.div(cell.select("zw"), cell.select("xxxy"), atlas.select("xxxx"));
				a.round_ni(cell.select("zw"), cell.select("zzzw"));
				a.mad(cell.select("xy"), cell.select("zwzz"), atlas.select("xxxx").neg(), cell.select("xyxx"));
				a.div(uv.select("zw"), asm_::l(1.0f, 1.0f, 1.0f, 1.0f), atlas.select("xxxy"));
				a.mul(uv.select("xy"), cell.select("xzxx"), uv.select("zwzz"));
				a.add(cell.select("xy"), cell.select("ywyy"), cell.select("xzxx").neg());
				a.mul(cell.select("xy"), cell.select("xyxx"), uv.select("zwzz"));
				a.mov(cell.select("zw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.mov(frame.select("xyzw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f)); // corners are final
			});
		}

		void redirect_register(shader_stage& stage, const std::uint32_t input, const std::uint32_t temp)
		{
			for (auto& instruction : stage.program.get_instructions())
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					dxbc::redirect_input(operand, input, temp);
				}
			}
		}

		instruction_list replace_vertex_id(shader_stage& stage)
		{
			const auto& inputs = stage.program.get_signatures()[alys::shader::chunk_isgn];
			if (inputs.size() != 1 || inputs.front().name != "SV_VertexID")
			{
				throw std::runtime_error("particle shader has more inputs than the vertex id");
			}

			const auto temp = add_temps(stage, 1);
			redirect_register(stage, inputs.front().register_, temp);
			return assemble([&](auto& a)
			{
				const auto corner = asm_::r(temp);
				const auto uv = asm_::v(EFFECT_INPUT_UV);
				a.lt(corner.select("x"), asm_::l(0.5f), uv.select("x"));
				a.add(corner.select("y"), uv.select("y"), asm_::l(2.0f));
				a.add(corner.select("z"), uv.select("y").neg(), asm_::l(1.0f));
				a.movc(corner.select("x"), corner.select("x"), corner.select("y"), corner.select("z"));
				a.ftou(corner.select("x"), corner.select("x"));
			});
		}

		std::uint32_t find_load_offset(const instruction_list& instructions, const std::size_t load)
		{
			const auto& address = instructions[load].operands[1];
			const auto temp = address.indices[0].value.uint32;
			const auto component = address.components.names[0];
			for (auto i = load; i-- > 0;)
			{
				const auto& instruction = instructions[i];
				if (!writes_temp(instruction, temp, static_cast<std::uint8_t>(1u << component)))
				{
					continue;
				}

				if (instruction.opcode.type == D3D10_SB_OPCODE_IMUL)
				{
					return 0;
				}

				if (instruction.opcode.type != D3D10_SB_OPCODE_IMAD || instruction.operands[3].type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
				{
					break;
				}

				const auto& offset = instruction.operands[3];
				return offset.immediate_values[offset.components.type == D3D10_SB_OPERAND_4_COMPONENT ? component : 0].uint32;
			}

			throw std::runtime_error("particle load has an unknown offset");
		}

		instruction_list make_particle_read(const instruction_t& load, const std::uint32_t record, const std::uint32_t offset)
		{
			return assemble([&](auto& a)
			{
				for (auto component = 0u; component < 4; component++)
				{
					const auto mask = static_cast<std::uint8_t>(1u << component);
					if (!(load.operands[0].components.mask & mask))
					{
						continue;
					}

					const auto value = offset / 4 + load.operands[2].components.names[component];
					auto destination = load.operands[0];
					destination.components.mask = mask;
					a.mov(destination, asm_::r(record + value / 4).select(alys::shader::component_x + value % 4));
				}
			});
		}

		void replace_particle_loads(shader_stage& stage, const std::uint32_t record)
		{
			auto& instructions = stage.program.get_instructions();
			instruction_list result;
			for (auto i = 0u; i < instructions.size(); i++)
			{
				if (!reads_resource(instructions[i], SLOT_PARTICLES))
				{
					result.emplace_back(instructions[i]);
					continue;
				}

				if (instructions[i].opcode.type != D3D11_SB_OPCODE_LD_RAW)
				{
					throw std::runtime_error(utils::string::va("particle read by opcode %u", instructions[i].opcode.type));
				}

				append(result, make_particle_read(instructions[i], record, find_load_offset(instructions, i)));
			}

			instructions = std::move(result);
		}

		bool has_output(shader_stage& stage, const char* name, const std::uint32_t index)
		{
			return std::ranges::any_of(stage.program.get_signatures()[alys::shader::chunk_osgn], [&](const dxbc::signature_element& element)
			{
				return element.name == name && element.semantic_index == index;
			});
		}

		packed_half find_packed_half(shader_stage& stage, const std::uint32_t position)
		{
			if (has_output(stage, "TEXCOORD", 6))
			{
				return packed_half::tangent_sign;
			}

			const auto unpacks = std::ranges::any_of(stage.program.get_instructions(), [&](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_AND && std::ranges::any_of(instruction.operands, [&](const operand_t& operand)
				{
					return operand.type == D3D10_SB_OPERAND_TYPE_INPUT && operand.indices[0].value.uint32 == position;
				});
			});

			return unpacks ? packed_half::frame_blend : packed_half::none;
		}

		void emit_packed_half(alys::shader::assembler& a, const alys::shader::operand_proxy::with_components& destination, const std::uint32_t record, const packed_half half)
		{
			switch (half)
			{
			case packed_half::frame_blend:
				a.f32tof16(destination, asm_::r(record + PARTICLE_AXIS_U).select("w"));
				break;
			case packed_half::tangent_sign:
				a.f32tof16(destination, asm_::l(-1.0f));
				break;
			case packed_half::none:
				a.mov(destination, dxbc::uint_literal(0));
				break;
			}
		}

		void emit_frame_delta(alys::shader::assembler& a, const std::uint32_t temp, const std::uint32_t record, const char* component)
		{
			const auto value = asm_::r(temp);
			const auto delta = asm_::r(record + PARTICLE_NEXT_FRAME).select(component);
			a.mad(value.select("z"), delta.neg(), delta, asm_::l(1.0f));
			a.sqrt(value.select("z"), value.select("z"));
			a.mov(value.select("x"), delta);
			a.mov(value.select("yw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.mad(value.select("xyz"), value.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.mov(value.select("w"), asm_::l(1.0f));
		}

		void emit_axis(alys::shader::assembler& a, const std::uint32_t temp, const effect_input input)
		{
			a.mov(asm_::r(temp).select("xyz"), asm_::v(input).select("xyzx"));
			a.mov(asm_::r(temp).select("w"), asm_::l(1.0f));
		}

		void emit_sprite_input(alys::shader::assembler& a, const dxbc::signature_element& element, const std::uint32_t temp, const std::uint32_t record,
			const packed_half half)
		{
			const auto semantic = element.name + std::to_string(element.semantic_index);
			const auto value = asm_::r(temp);
			if (semantic == "SV_POSITION0")
			{
				const auto packed = asm_::r(record + PARTICLE_POSITION);
				a.mov(value.select("xyz"), asm_::v(EFFECT_INPUT_POSITION).select("xyzx"));
				a.f32tof16(packed.select("x"), asm_::r(record + PARTICLE_NORMAL).select("w"));
				emit_packed_half(a, packed.select("y"), record, half);
				a.imad(value.select("w"), packed.select("x"), dxbc::uint_literal(0x10000), packed.select("y"));
			}
			else if (semantic == "COLOR0")
			{
				a.mov(value.select("xyzw"), asm_::r(record + PARTICLE_COLOR).select("xyzw"));
			}
			else if (semantic == "TEXCOORD0")
			{
				const auto uv = asm_::r(record + PARTICLE_UV);
				a.mad(value.select("xy"), asm_::v(EFFECT_INPUT_UV).select("xyxx"), uv.select("zwzz"), uv.select("xyxx"));
			}
			else if (semantic == "NORMAL0" || semantic == "TEXCOORD1")
			{
				const auto is_normal = semantic == "NORMAL0";
				if (half == packed_half::frame_blend)
				{
					emit_frame_delta(a, temp, record, is_normal ? "x" : "y");
				}
				else
				{
					emit_axis(a, temp, is_normal ? EFFECT_INPUT_NORMAL : EFFECT_INPUT_TANGENT);
				}
			}
			else if (semantic == "TEXCOORD2")
			{
				a.mov(value.select("xyzw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f)); // effect lightmap uv
			}
			else
			{
				throw std::runtime_error(utils::string::va("effect shader input %s is not known", semantic.data()));
			}
		}

		instruction_list replace_sprite_inputs(shader_stage& stage, const std::uint32_t record)
		{
			const auto inputs = stage.program.get_signatures()[alys::shader::chunk_isgn];
			const auto half = find_packed_half(stage, find_input(stage, "SV_POSITION", 0));
			instruction_list code;
			for (const auto& element : inputs)
			{
				const auto temp = add_temps(stage, 1);
				redirect_register(stage, element.register_, temp);
				append(code, assemble([&](auto& a)
				{
					emit_sprite_input(a, element, temp, record, half);
				}));
			}

			return code;
		}

		void add_effect_input(shader_stage& stage, const effect_input input, const char* name, const std::uint32_t index, const std::string& mask)
		{
			stage.program.add_input(name, index, mask, input, alys::shader::NONE, alys::shader::format_float, mask);
			insert_prologue(stage, assemble([&](auto& a)
			{
				a.dcl_input(asm_::v(input).select(mask));
			}));
		}

		void declare_effect_inputs(shader_stage& stage)
		{
			std::erase_if(stage.program.get_instructions(), dxbc::is_input_declaration);
			stage.program.get_signatures()[alys::shader::chunk_isgn].clear();
			add_effect_input(stage, EFFECT_INPUT_POSITION, "SV_POSITION", 0, "xyzw");
			add_effect_input(stage, EFFECT_INPUT_COLOR, "COLOR", 0, "xyzw");
			add_effect_input(stage, EFFECT_INPUT_UV, "TEXCOORD", 0, "xy");
			add_effect_input(stage, EFFECT_INPUT_NORMAL, "NORMAL", 0, "xyz");
			add_effect_input(stage, EFFECT_INPUT_TANGENT, "TEXCOORD", 1, "xyz");
		}
	}

	void patch_effect_vertex(shader_stage& stage, const usage target_usage)
	{
		const auto record = add_temps(stage, PARTICLE_ROW_COUNT);
		auto code = make_axes(record);
		append(code, make_color(stage, record, target_usage));
		append(code, make_atlas_frame(stage, record));
		if (dxbc::declares_resource(stage.program.get_instructions(), SLOT_PARTICLES))
		{
			append(code, replace_vertex_id(stage));
			replace_particle_loads(stage, record);
		}
		else
		{
			append(code, replace_sprite_inputs(stage, record));
		}

		declare_effect_inputs(stage);
		insert_prologue(stage, code);
	}
}
