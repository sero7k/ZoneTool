#include <std_include.hpp>

#include "../../include.hpp"
#include "constants.hpp"
#include "vertex_depull.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
		const std::array<input_element, INPUT_COUNT> elements // in stream order
		{{
			{"SV_POSITION", 0, {target::STREAM_SRC_POSITION, target::STREAM_DST_POSITION, 0xF}},
			{"COLOR", 0, {target::STREAM_SRC_COLOR, target::STREAM_DST_COLOR_0, 0xF}},
			{"TEXCOORD", 0, {target::STREAM_SRC_TEXCOORD_0, target::STREAM_DST_TEXCOORD_0, 0xF}},
			{"NORMAL", 0, {target::STREAM_SRC_NORMAL, target::STREAM_DST_NORMAL, 0xF}},
			{"TEXCOORD", 2, {target::STREAM_SRC_TANGENT, target::STREAM_DST_TEXCOORD_2, 0xF}},
			{"TEXCOORD", 3, {target::STREAM_SRC_TEXCOORD_1, target::STREAM_DST_TEXCOORD_3, 0xF}},
			{"TEXCOORD", 4, {target::STREAM_SRC_TEXCOORD_2, target::STREAM_DST_TEXCOORD_4, 0x3}},
			{"TEXCOORD", 5, {target::STREAM_SRC_NORMAL_TRANSFORM_0, target::STREAM_DST_TEXCOORD_5, 0xF}},
			{"TEXCOORD", 6, {target::STREAM_SRC_NORMAL_TRANSFORM_1, target::STREAM_DST_TEXCOORD_6, 0xF}},
			{"TEXCOORD", 9, {target::STREAM_SRC_NORMAL_TRANSFORM_2, target::STREAM_DST_TEXCOORD_9, 0xF}},
			{"TEXCOORD", 7, {target::STREAM_SRC_SELF_VISIBILITY, target::STREAM_DST_TEXCOORD_7, 0x1}},
			{"TEXCOORD", 8, {target::STREAM_SRC_PROBE_INDICES, target::STREAM_DST_TEXCOORD_8, 0xF}},
			{"TEXCOORD", 9, {target::STREAM_SRC_PROBE_WEIGHTS, target::STREAM_DST_TEXCOORD_9, 0xF}},
		}};

		using input_registers = std::map<std::uint32_t, std::uint32_t>; // by input kind

		std::uint32_t get_surface_value(const std::uint32_t offset)
		{
			switch (offset)
			{
			case SURFACE_LAYER_COUNT:
				return 1;
			case SURFACE_FRAME:
				return TAG_FRAME;
			case SURFACE_LIGHTMAP:
				return TAG_LIGHTMAP;
			case SURFACE_COLOR:
				return TAG_COLOR;
			case SURFACE_COORDS:
				return TAG_COORDS;
			case SURFACE_TRANSFORMS:
			case SURFACE_TRANSFORMS + 4:
			case SURFACE_TRANSFORMS + 8:
				return TAG_TRANSFORMS + (offset - SURFACE_TRANSFORMS) / 4 * TAG_STRIDE;
			default:
				return 0;
			}
		}

		bool is_raw_load(const instruction_t& instruction, const std::uint32_t slot)
		{
			return instruction.opcode.type == D3D11_SB_OPCODE_LD_RAW && dxbc::is_resource(instruction.operands[2], slot);
		}

		void resolve_surface(shader_stage& stage, const std::uint32_t temp)
		{
			auto& instructions = stage.instructions();
			replace_constant(instructions, {IW8_BUFFER_WORLD_DRAW, 0}, literal_row{});
			rewrite(instructions, [&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, IW8_TEXTURE_WORLD_SURFACES))
				{
					return false;
				}

				const auto offset = literal_offset(instruction.operands[2]);
				a.mov(asm_::r(temp).select("xyzw"), dxbc::uint_literals(get_surface_value(offset), get_surface_value(offset + 4), get_surface_value(offset + 8),
					get_surface_value(offset + 12)));
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], temp));
				return true;
			});

			if (const auto vertex_id = find_input(stage, "SV_VertexID", 0))
			{
				const auto id = add_temps(instructions, 1);
				replace_input(instructions, *vertex_id, id);
				insert_prologue(instructions, assemble([&](auto& a)
				{
					a.mov(asm_::r(id).select("xyzw"), dxbc::uint_literals(0, 0, 0, 0));
				}));
			}

			fold_constants(instructions);
			remove_dead_code(instructions);
		}

		void emit_unit_vector(alys::shader::assembler& a, const std::uint32_t temp, const std::uint32_t input, const std::uint32_t scratch)
		{
			const auto result = asm_::r(temp);
			const auto value = asm_::r(scratch);
			a.mad(value.select("xyz"), asm_::v(input).select("xyzx"), asm_::l(2.0f, 2.0f, 2.0f, 0.0f), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
			a.dp3(value.select("w"), value.select("xyzx"), value.select("xyzx"));
			a.rsq(value.select("w"), value.select("w"));
			a.mul(value.select("xyz"), value.select("xyzx"), value.select("wwww"));
			for (auto i = 0u; i < 3; i++)
			{
				a.dp3(result.select(alys::shader::component_x + i), value.select("xyzx"), code_constant(target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 + i).select("xyzx"));
			}
		}

		void emit_packed_bytes(alys::shader::assembler& a, const std::uint32_t temp, const std::uint32_t input)
		{
			a.mov(asm_::r(temp).select("xyzw"), asm_::v(input).select("xyzw"));
			emit_bytes_to_dword(a, temp);
		}

		void write_inputs(shader_stage& stage, const input_registers& registers, vertex_layout& layout)
		{
			auto& signature = stage.program.get_signatures()[alys::shader::chunk_isgn];
			signature.clear();
			for (const auto& [kind, index] : registers)
			{
				auto element = elements[kind];
				if (kind == INPUT_POSITION && registers.size() == 1)
				{
					element.stream.mask = 0x7;
				}

				if (kind == INPUT_LAYER_COORDS && layout.layer_count == 2)
				{
					element.stream.mask = 0x3;
				}

				const auto packed = kind == INPUT_SELF_VISIBILITY || kind == INPUT_PROBE_INDICES;
				const auto* mask = kind == INPUT_SELF_VISIBILITY ? "x" : "xyzw";
				stage.program.add_input(element.name, element.index, mask, index, alys::shader::NONE, packed ? alys::shader::format_uint : alys::shader::format_float, mask);
				stage.declare([&](auto& a)
				{
					a.dcl_input(asm_::v(index).select(mask));
				});

				layout.streams.emplace_back(element.stream);
			}
		}

		void replace_model_loads(shader_stage& stage, const model_temps& temps, const std::set<std::uint32_t>& volume_slots)
		{
			auto& instructions = stage.instructions();
			rewrite(instructions, [&](auto& a, const instruction_t& instruction)
			{
				const auto raw = instruction.opcode.type == D3D11_SB_OPCODE_LD_RAW;
				if (!raw && instruction.opcode.type != D3D11_SB_OPCODE_LD_STRUCTURED)
				{
					return false;
				}

				const auto slot = instruction.operands[raw ? 2 : 3].indices[0].value.uint32;
				switch (slot)
				{
				case IW8_TEXTURE_SMODEL_DRAWS:
				case IW8_TEXTURE_SMODEL_CLUSTERS:
				case IW8_TEXTURE_SMODEL_SURFACES:
				case IW8_TEXTURE_SMODEL_COLOR_OFFSETS:
				case IW8_TEXTURE_SMODEL_LIGHTING:
				case IW8_TEXTURE_SMODEL_SKINNED:
				case IW8_TEXTURE_SKINNED_VERTICES:
					break;
				default:
					if (!volume_slots.contains(slot))
					{
						return false;
					}
				}

				a.mov(instruction.operands[0], dxbc::uint_literals(0, 0, 0, 0));
				return true;
			});
		}

		void emit_frame_dword(alys::shader::assembler& a, const model_temps& temps) // quaternion of tangent, binormal, normal
		{
			const auto t = asm_::r(temps.tangent);
			const auto b = asm_::r(temps.binormal);
			const auto n = asm_::r(temps.normal);
			const auto q = asm_::r(temps.rotation);
			const auto v = asm_::r(temps.scratch);
			const auto s = asm_::r(temps.select);
			const auto frame = asm_::r(temps.vertex);

			a.mul(b.select("xyz"), n.select("yzxy"), t.select("zxyz"));
			a.mad(b.select("xyz"), n.select("zxyz"), t.select("yzxy").neg(), b.select("xyzx"));

			a.add(v.select("x"), t.select("x"), b.select("y").neg());
			a.add(v.select("x"), v.select("x"), n.select("z").neg());
			a.add(v.select("y"), b.select("y"), t.select("x").neg());
			a.add(v.select("y"), v.select("y"), n.select("z").neg());
			a.add(v.select("z"), n.select("z"), t.select("x").neg());
			a.add(v.select("z"), v.select("z"), b.select("y").neg());
			a.add(v.select("w"), t.select("x"), b.select("y"));
			a.add(v.select("w"), v.select("w"), n.select("z"));
			a.add(v.select("xyzw"), v.select("xyzw"), asm_::l(1.0f, 1.0f, 1.0f, 1.0f)); // 4 times the squares
			a.max(s.select("x"), v.select("x"), v.select("y"));
			a.max(s.select("y"), v.select("z"), v.select("w"));
			a.max(s.select("x"), s.select("x"), s.select("y"));
			a.ge(s.select("xyz"), v.select("xyzx"), s.select("xxxx")); // the largest component

			a.add(q.select("x"), b.select("z"), n.select("y").neg());
			a.add(q.select("y"), n.select("x"), t.select("z").neg());
			a.add(q.select("z"), t.select("y"), b.select("x").neg());
			a.mov(q.select("w"), v.select("w"));

			a.add(b.select("w"), n.select("x"), t.select("z"));
			a.add(n.select("w"), b.select("z"), n.select("y"));
			a.add(b.select("x"), b.select("x"), t.select("y"));

			const auto candidate = asm_::r(temps.binormal);
			a.mov(asm_::r(temps.probe).select("xyzw"), q.select("xyzw"));
			const auto w = asm_::r(temps.probe);
			a.mov(asm_::r(temps.probe + 1).select("x"), candidate.select("w")); // xz
			a.mov(asm_::r(temps.probe + 1).select("y"), n.select("w")); // yz
			a.mov(asm_::r(temps.probe + 1).select("z"), v.select("z"));
			a.mov(asm_::r(temps.probe + 1).select("w"), w.select("z"));
			a.movc(q.select("xyzw"), s.select("zzzz"), asm_::r(temps.probe + 1).select("xyzw"), q.select("xyzw"));
			a.mov(asm_::r(temps.probe + 1).select("x"), candidate.select("x")); // xy
			a.mov(asm_::r(temps.probe + 1).select("y"), v.select("y"));
			a.mov(asm_::r(temps.probe + 1).select("z"), n.select("w"));
			a.mov(asm_::r(temps.probe + 1).select("w"), w.select("y"));
			a.movc(q.select("xyzw"), s.select("yyyy"), asm_::r(temps.probe + 1).select("xyzw"), q.select("xyzw"));
			a.mov(asm_::r(temps.probe + 1).select("x"), v.select("x"));
			a.mov(asm_::r(temps.probe + 1).select("y"), candidate.select("x"));
			a.mov(asm_::r(temps.probe + 1).select("z"), candidate.select("w"));
			a.mov(asm_::r(temps.probe + 1).select("w"), w.select("x"));
			a.movc(q.select("xyzw"), s.select("xxxx"), asm_::r(temps.probe + 1).select("xyzw"), q.select("xyzw"));
			a.dp4(v.select("x"), q.select("xyzw"), q.select("xyzw"));
			a.rsq(v.select("x"), v.select("x"));
			a.mul(q.select("xyzw"), q.select("xyzw"), v.select("xxxx"));

			a.mov(v.select("xyz"), q.select("xyzx")); // the largest component is dropped: w, z, y, x
			a.mov(v.select("w"), dxbc::uint_literal(3));
			a.movc(v.select("z"), s.select("z"), q.select("w"), v.select("z"));
			a.movc(v.select("w"), s.select("z"), dxbc::uint_literal(2), v.select("w"));
			a.movc(v.select("yz"), s.select("yyyy"), q.select("zzwz"), v.select("yyzy"));
			a.movc(v.select("w"), s.select("y"), dxbc::uint_literal(1), v.select("w"));
			a.movc(v.select("xyz"), s.select("xxxx"), q.select("yzwy"), v.select("xyzx"));
			a.movc(v.select("w"), s.select("x"), dxbc::uint_literal(0), v.select("w"));

			a.mul(v.select("xyz"), v.select("xyzx"), asm_::l(1.414214f, 1.414214f, 1.414214f, 0.0f));
			a.mad_sat(v.select("xyz"), v.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.mad(v.select("xyz"), v.select("xyzx"), asm_::l(1023.0f, 1023.0f, 511.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.ftou(v.select("xyz"), v.select("xyzx"));
			a.ishl(v.select("yzw"), v.select("yyzw"), dxbc::uint_literals(0, 10, 20, 30));
			a.or_(frame.select("y"), v.select("x"), v.select("y"));
			a.or_(frame.select("y"), frame.select("y"), v.select("z"));
			a.or_(frame.select("y"), frame.select("y"), v.select("w"));
		}

		void emit_model_probe(alys::shader::assembler& a, const model_temps& temps, const std::optional<std::uint32_t> instance, const input_registers& registers)
		{
			const auto blended = registers.contains(INPUT_PROBE_WEIGHTS);
			const auto address = asm_::r(temps.scratch);
			const auto buffer = asm_::create_operand<D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER>(IW7_BUFFER_INSTANCES_LIGHTING);
			for (auto probe = 0u; probe < (blended ? 4u : 1u); probe++)
			{
				if (instance)
				{
					a.mov(address.select("x"), asm_::v(*instance).select("x"));
					a.ftoi(address.select("xy"), buffer[address.select("x") + 0u].select("ywyy"));
				}
				else
				{
					a.ftoi(address.select("xy"), code_constant(target::CONST_SRC_CODE_SH_PROBE_PARAMS).select("ywyy"));
				}

				const auto weight = alys::shader::component_x + probe;
				if (blended)
				{
					a.iadd(address.select("x"), address.select("x"), asm_::v(registers.at(INPUT_PROBE_INDICES)).select(weight));
					a.iadd(address.select("x"), address.select("x"), dxbc::uint_literal(1));
				}
				else
				{
					a.iadd(address.select("x"), address.select("x"), address.select("y"));
				}

				a.ishl(address.select("x"), address.select("x"), dxbc::uint_literal(6));
				a.iadd(address.select("xyzw"), address.select("xxxx"), dxbc::uint_literals(0u - 64, 0u - 48, 0u - 32, 0u - 16));
				for (auto i = 0u; i < 4; i++)
				{
					a.ld_raw(asm_::r(temps.probe + i).select("xyzw"), address.select(alys::shader::component_x + i), asm_::t(IW7_SLOT_MODEL_PROBES).select("xyzw"));
				}

				const auto pair = asm_::r(temps.scratch);
				for (auto i = 0u; i < 14; i++)
				{
					const auto source = asm_::r(temps.probe + i / 4).select(alys::shader::component_x + i % 4);
					a.ushr(pair.select("y"), source, dxbc::uint_literal(16));
					a.and_(pair.select("x"), source, dxbc::uint_literal(0xFFFF));
					a.f16tof32(pair.select("xy"), pair.select("xyxx"));
					for (auto half = 0u; half < 2; half++)
					{
						const auto index = i * 2 + half;
						if (index >= 28)
						{
							continue;
						}

						const auto dest = asm_::r(temps.coefficients + index % 9).select(alys::shader::component_x + index / 9);
						const auto value = pair.select(alys::shader::component_x + half);
						if (!blended)
						{
							a.mov(dest, value);
						}
						else if (!probe)
						{
							a.mul(dest, value, asm_::v(registers.at(INPUT_PROBE_WEIGHTS)).select(weight));
						}
						else
						{
							a.mad(dest, value, asm_::v(registers.at(INPUT_PROBE_WEIGHTS)).select(weight), dest);
						}
					}
				}
			}

			const auto scale = asm_::r(temps.scratch);
			a.max(scale.select("xyz"), asm_::r(temps.coefficients).select("xyzx"), asm_::l(0.000001f, 0.000001f, 0.000001f, 0.0f));
			a.div(scale.select("xyz"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f), scale.select("xyzx"));
			for (auto entry = 0u; entry < 24; entry++)
			{
				const auto coefficient = light_grid_coefficient_order[entry / 3];
				const auto channel = alys::shader::component_x + entry % 3;
				const auto dest = asm_::r(temps.tiles + entry / 4).select(alys::shader::component_x + entry % 4);
				a.mul(dest, asm_::r(temps.coefficients + coefficient).select(channel), scale.select(channel));
				a.mad(dest, dest, asm_::l(1.0f / std::sqrt(coefficient < 4 ? 3.0f : 5.0f)), asm_::l(0.5f));
			}
		}

		bool replace_model_matrix(shader_stage& stage, const std::uint32_t matrix) // rows 2 to 5 of the draw
		{
			auto found = false;
			for (auto& instruction : stage.instructions())
			{
				if (is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != IW8_BUFFER_PER_PRIM || !operand.indices[1].extra_operand)
					{
						continue;
					}

					const auto row = operand.indices[1].value.uint32 - 2;
					if (row > 3)
					{
						throw std::runtime_error("vertex shader uses the previous model matrix");
					}

					operand = dxbc::as_temp(operand, matrix + row);
					found = true;
				}
			}

			return found;
		}

		bool replace_volume_samples(shader_stage& stage, const model_temps& temps)
		{
			auto found = false;
			auto tile = 0u;
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_VOLUME_COLOR) || dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_GRID_COLOR))
				{
					found = true;
					a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.coefficients));
					return true;
				}

				if (dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_VOLUME_SH) || dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_GRID_SH))
				{
					a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.tiles + tile++ % 6)); // the tiles are sampled in order
					return true;
				}

				return false;
			});

			if (tile % 6)
			{
				throw std::runtime_error("light volume samples are not known");
			}

			return found;
		}

		bool is_position_write(const instruction_t& instruction)
		{
			const auto is_dot = instruction.opcode.type == D3D10_SB_OPCODE_DP4 || instruction.opcode.type == D3D10_SB_OPCODE_DP3;
			return is_dot && dxbc::writes_operand(instruction, D3D10_SB_OPERAND_TYPE_OUTPUT, 0) && instruction.operands[0].components.mask == 0x1;
		}
	}

	vertex_layout convert_world_vertex(shader_stage& stage, const bool lit)
	{
		auto writes_position = false;
		auto& instructions = stage.instructions();
		const auto first = add_temps(instructions, 9);
		const vertex_temps temps{first, first + 1, first + 2, first + 3, first + 4, first + 5, first + 6};

		resolve_surface(stage, temps.value);

		std::map<std::uint32_t, std::string> frame_outputs;
		auto output_count = 0u;
		for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
		{
			output_count = std::max(output_count, element.register_ + 1);
			if (element.name == "NORMAL" || element.name == "TANGENT")
			{
				frame_outputs.emplace(element.register_, element.name);
			}
		}

		std::erase_if(instructions, [&](const instruction_t& instruction)
		{
			return !is_declaration(instruction) && std::ranges::any_of(frame_outputs, [&](const auto& output)
			{
				return dxbc::writes_operand(instruction, D3D10_SB_OPERAND_TYPE_OUTPUT, output.first);
			});
		});

		remove_dead_code(instructions);

		vertex_layout layout;
		std::set<std::uint32_t> kinds{INPUT_POSITION};
		const auto require = [&](const std::uint32_t address, const std::uint8_t components)
		{
			for (auto i = 0u; i < 4; i++)
			{
				const auto dword = address + i * 4;
				if (!(components & (1u << i)))
				{
					continue;
				}

				if (dword >= TAG_COORDS)
				{
					const auto layer = (dword - TAG_COORDS) / 8;
					layout.layer_count = std::max(layout.layer_count, layer + 1);
					kinds.emplace(layer == 0 ? INPUT_COORDS : layer < 3 ? INPUT_LAYER_COORDS : INPUT_LAYER_COORDS_3);
				}
				else if (dword >= TAG_TRANSFORMS)
				{
					const auto layer = (dword - TAG_TRANSFORMS) / TAG_STRIDE;
					layout.transform_mask |= 1u << layer;
					kinds.emplace(INPUT_TRANSFORM_0 + layer);
				}
				else if (dword >= TAG_COLOR)
				{
					kinds.emplace(INPUT_COLOR);
				}
				else if (dword >= TAG_LIGHTMAP)
				{
					kinds.emplace(INPUT_COORDS);
				}
				else
				{
					throw std::runtime_error("vertex shader uses the tangent frame");
				}
			}
		};

		for (const auto& instruction : instructions)
		{
			if (is_raw_load(instruction, IW8_TEXTURE_WORLD_VERTEX_DATA))
			{
				require(literal_offset(instruction.operands[1]), dxbc::read_components(instruction.operands[2], instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV));
			}
		}

		if (!frame_outputs.empty())
		{
			kinds.emplace(INPUT_NORMAL);
		}

		if (std::ranges::any_of(frame_outputs, [](const auto& output) { return output.second == "TANGENT"; }))
		{
			kinds.emplace(INPUT_TANGENT);
		}

		if (lit) // the stock world declarations hold the full frame
		{
			kinds.insert({INPUT_COORDS, INPUT_NORMAL, INPUT_TANGENT});
		}

		input_registers registers;
		for (const auto kind : kinds)
		{
			const auto index = static_cast<std::uint32_t>(registers.size());
			registers.emplace(kind, index);
		}

		const auto emit_dword = [&](auto& a, const char* component, const std::uint32_t dword)
		{
			const auto dest = asm_::r(temps.value).select(component);
			if (dword >= TAG_COORDS)
			{
				const auto index = (dword - TAG_COORDS) / 4;
				const auto layer = index / 2;
				const auto kind = layer == 0 ? INPUT_COORDS : layer < 3 ? INPUT_LAYER_COORDS : INPUT_LAYER_COORDS_3;
				const auto offset = layer == 2 ? 2 : 0;
				a.mov(dest, asm_::v(registers.at(kind)).select(alys::shader::component_x + offset + index % 2));
			}
			else if (dword >= TAG_TRANSFORMS)
			{
				a.mov(dest, asm_::r(temps.transforms + (dword - TAG_TRANSFORMS) / TAG_STRIDE).select("x"));
			}
			else if (dword >= TAG_COLOR)
			{
				a.mov(dest, asm_::r(temps.color).select("x"));
			}
			else
			{
				a.mov(dest, asm_::v(registers.at(INPUT_COORDS)).select(dword == TAG_LIGHTMAP ? "z" : "w"));
			}
		};

		const auto output = output_count;
		rewrite(instructions, [&](auto& a, const instruction_t& instruction)
		{
			if (is_raw_load(instruction, IW8_TEXTURE_WORLD_POSITIONS))
			{
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.position));
				return true;
			}

			if (is_raw_load(instruction, IW8_TEXTURE_WORLD_VERTEX_DATA))
			{
				const auto address = literal_offset(instruction.operands[1]);
				const auto read = dxbc::read_components(instruction.operands[2], instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV);
				for (auto i = 0u; i < 4; i++)
				{
					if (read & (1u << i))
					{
						emit_dword(a, std::array{"x", "y", "z", "w"}[i], address + i * 4);
					}
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.value));
				return true;
			}

			if (lit && is_position_write(instruction))
			{
				writes_position = true;
				a.mov(asm_::o(output).select("xyz"), instruction.operands[1]);
				a(instruction);
				return true;
			}

			return false;
		});

		if (lit && !writes_position)
		{
			throw std::runtime_error("vertex shader has no camera relative position");
		}

		if (const auto row = find_stable_row(stage, CONST_SRC_CODE_CAMERA_OFFSET))
		{
			redirect_constant(instructions, {IW8_BUFFER_STABLE, *row}, temps.camera_offset);
		}

		replace_known_constants(stage);
		convert_scene_constants(stage, {});

		stage.add_prologue([&](auto& a)
		{
			const auto position = asm_::r(temps.position);
			const auto offset = asm_::r(temps.camera_offset);
			for (auto i = 0u; i < 3; i++)
			{
				const auto component = alys::shader::component_x + i;
				const auto row = code_constant(target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 + i);
				a.dp3(position.select(component), asm_::v(registers.at(INPUT_POSITION)).select("xyzx"), row.select("xyzx"));
				a.add(offset.select(component), code_constant(target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET).select(component), row.select("w").neg());
			}

			a.mul(offset.select("xyz"), offset.select("xyzx"), asm_::l(4096.0f, 4096.0f, 4096.0f, 0.0f));
			a.ftoi(offset.select("xyz"), offset.select("xyzx"));
			a.mov(offset.select("w"), dxbc::uint_literal(0));

			if (registers.contains(INPUT_COLOR))
			{
				emit_packed_bytes(a, temps.color, registers.at(INPUT_COLOR));
			}

			for (auto i = 0u; i < 3; i++)
			{
				if (registers.contains(INPUT_TRANSFORM_0 + i))
				{
					emit_packed_bytes(a, temps.transforms + i, registers.at(INPUT_TRANSFORM_0 + i));
				}
			}

			if (registers.contains(INPUT_NORMAL))
			{
				emit_unit_vector(a, temps.normal, registers.at(INPUT_NORMAL), temps.value);
			}

			if (registers.contains(INPUT_TANGENT))
			{
				emit_unit_vector(a, temps.tangent, registers.at(INPUT_TANGENT), temps.value);
				a.lt(asm_::r(temps.tangent).select("w"), asm_::l(0.0f), asm_::v(registers.at(INPUT_TANGENT)).select("w"));
				a.movc(asm_::r(temps.tangent).select("w"), asm_::r(temps.tangent).select("w"), asm_::l(-1.0f), asm_::l(1.0f));
			}
		});

		insert_before_return(stage, assemble([&](auto& a)
		{
			for (const auto& [index, name] : frame_outputs)
			{
				if (name == "NORMAL")
				{
					a.mov(asm_::o(index).select("xyz"), asm_::r(temps.normal).select("xyzx"));
				}
				else
				{
					a.mov(asm_::o(index).select("xyzw"), asm_::r(temps.tangent).select("xyzw"));
				}
			}
		}));

		if (lit)
		{
			layout.position_output = output;
			stage.program.add_output("TEXCOORD", 5, "xyz", output, alys::shader::NONE, alys::shader::format_float, "");
			stage.declare([&](auto& a)
			{
				a.dcl_output(asm_::o(output).select("xyz"));
			});
		}

		write_inputs(stage, registers, layout);
		return layout;
	}

	vertex_layout convert_quad_vertex(shader_stage& stage)
	{
		vertex_layout layout;
		for (auto& element : stage.program.get_signatures()[alys::shader::chunk_isgn])
		{
			if (element.name == "POSITION")
			{
				element.name = "SV_POSITION";
				layout.streams.emplace_back(target::STREAM_SRC_POSITION, target::STREAM_DST_POSITION, 0xF);
			}
			else if (element.name == "COLOR" && !element.semantic_index)
			{
				layout.streams.emplace_back(target::STREAM_SRC_COLOR, target::STREAM_DST_COLOR_0, 0xF);
			}
			else if (element.name == "TEXCOORD" && !element.semantic_index)
			{
				layout.streams.emplace_back(target::STREAM_SRC_TEXCOORD_0, target::STREAM_DST_TEXCOORD_0, 0x3);
			}
			else
			{
				throw std::runtime_error(utils::string::va("quad vertex input %s%u", element.name.data(), element.semantic_index));
			}
		}

		auto& instructions = stage.instructions();
		const auto world = std::ranges::find_if(stage.source_args, [](const MaterialShaderArgument& arg)
		{
			return arg.type == MTL_ARG_CODE_CONST && arg.index == CONST_SRC_CODE_WORLD_MATRIX;
		});

		if (world != stage.source_args.end())
		{
			const auto rows = add_temps(instructions, 3);
			for (auto i = 0u; i < 3; i++)
			{
				redirect_constant(instructions, {IW8_BUFFER_PER_PRIM, i}, rows + i);
			}

			replace_constant(instructions, {IW8_BUFFER_PER_PRIM, 3}, code_row(target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 + 3));
			replace_stable_constant(stage, CONST_SRC_CODE_CAMERA_OFFSET, literal_row{});
			stage.add_prologue([&](auto& a)
			{
				for (auto i = 0u; i < 3; i++)
				{
					const auto row = asm_::r(rows + i);
					const auto component = alys::shader::component_x + i;
					a.mov(row.select("xyzw"), code_constant(target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 + i).select("xyzw"));
					a.add(row.select("w"), row.select("w"), code_constant(target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET).select(component).neg());
					a.mul(row.select("w"), row.select("w"), asm_::l(4096.0f));
					a.ftoi(row.select("w"), row.select("w"));
				}
			});
		}
		else
		{
			replace_stable_constant(stage, CONST_SRC_CODE_CAMERA_POSITION, target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET);
		}

		replace_known_constants(stage);
		convert_scene_constants(stage, {});
		return layout;
	}

	vertex_layout convert_model_vertex(shader_stage& stage, const bool lit, const bool instanced, const std::uint32_t pixel_tiles, const bool vertex_lit)
	{
		auto writes_position = false;
		auto& instructions = stage.instructions();
		const auto first = add_temps(instructions, 36);
		const model_temps temps{first, first + 1, first + 2, first + 3, first + 4, first + 5, first + 6, first + 7, first + 8, first + 9, first + 10, first + 14, first + 23, first + 29, first + 32};

		std::set<std::uint32_t> volume_slots;
		for (const auto& arg : stage.source_args)
		{
			if (arg.type == MTL_ARG_CODE_BUFFER)
			{
				volume_slots.emplace(arg.dest);
			}
		}

		const auto vertex_id = find_input(stage, "SV_VertexID", 0);
		if (!vertex_id)
		{
			throw std::runtime_error("vertex shader has no vertex id");
		}

		const auto dynamic = replace_model_matrix(stage, temps.matrix);
		replace_model_loads(stage, temps, volume_slots);
		replace_constant(instructions, {IW8_BUFFER_PER_PRIM, 0}, literal_row{});
		replace_constant(instructions, {IW8_BUFFER_PER_PRIM, 1}, literal_row{});
		replace_constant(instructions, {IW8_BUFFER_SCENE, SCENE_ROW_VOLUME_FADE}, literal_row{1, 1, 1, 1});
		replace_known_constants(stage);
		replace_input(instructions, *vertex_id, temps.scratch);
		insert_prologue(instructions, assemble([&](auto& a)
		{
			a.mov(asm_::r(temps.scratch).select("xyzw"), dxbc::uint_literals(0, 0, 0, 0));
		}));

		fold_constants(instructions);
		remove_dead_code(instructions);

		vertex_layout layout;
		layout.probe_tiles = pixel_tiles;
		layout.reads_probes = replace_volume_samples(stage, temps) || pixel_tiles;
		remove_dead_code(instructions);

		std::set<std::uint32_t> kinds{INPUT_POSITION};
		auto output = 0u;
		for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
		{
			output = std::max(output, element.register_ + 1);
		}

		const auto copy_dwords = [&](auto& a, const instruction_t& instruction, const std::uint32_t resource, const std::uint32_t offset, auto&& map)
		{
			const auto read = dxbc::read_components(instruction.operands[resource], instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV);
			for (auto i = 0u; i < 4; i++)
			{
				if (read & (1u << i))
				{
					map(a, asm_::r(temps.scratch).select(alys::shader::component_x + i), offset + i * 4);
				}
			}

			a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[resource], temps.scratch));
		};

		rewrite(instructions, [&](auto& a, const instruction_t& instruction)
		{
			const auto raw = instruction.opcode.type == D3D11_SB_OPCODE_LD_RAW;
			if (raw && reads_resource(instruction, IW8_TEXTURE_SMODEL_VERTICES))
			{
				copy_dwords(a, instruction, 2, literal_offset(instruction.operands[1]), [&](auto& b, const auto& dest, const std::uint32_t dword)
				{
					switch (dword)
					{
					case 0: // the instance holds the position
					case 4:
						b.mov(dest, dxbc::uint_literal(0));
						break;
					case MODEL_POOL_VISIBILITY:
						kinds.emplace(INPUT_SELF_VISIBILITY);
						b.mov(dest, asm_::r(temps.vertex).select("x"));
						break;
					case MODEL_POOL_VISIBILITY + 4:
						kinds.insert({INPUT_NORMAL, INPUT_TANGENT});
						b.mov(dest, asm_::r(temps.vertex).select("y"));
						break;
					case MODEL_POOL_VISIBILITY + 8:
						kinds.emplace(INPUT_COORDS);
						b.mov(dest, asm_::r(temps.vertex).select("z"));
						break;
					default:
						throw std::runtime_error(utils::string::va("model vertex data 0x%X", dword));
					}
				});

				return true;
			}

			if (raw && reads_resource(instruction, IW8_TEXTURE_SMODEL_COLORS))
			{
				kinds.emplace(INPUT_COLOR);
				a.mov(instruction.operands[0], asm_::r(temps.color).select("xxxx"));
				return true;
			}

			if (is_structured_load(instruction, IW8_TEXTURE_SMODEL_INSTANCES))
			{
				copy_dwords(a, instruction, 3, literal_offset(instruction.operands[2]), [&](auto& b, const auto& dest, const std::uint32_t dword)
				{
					if (dword < 12)
					{
						b.mov(dest, asm_::r(temps.instance).select(alys::shader::component_x + dword / 4));
					}
					else
					{
						b.mov(dest, dxbc::uint_literal(dword == 12 ? 0x80008000 : dword == 16 ? 0xFFFF8000 : std::bit_cast<std::uint32_t>(1.0f)));
					}
				});

				return true;
			}

			if (lit && is_position_write(instruction))
			{
				writes_position = true;
				a.mov(asm_::o(output).select("xyz"), instruction.operands[1]);
				a(instruction);
				return true;
			}

			return false;
		});

		if (lit && !writes_position)
		{
			throw std::runtime_error("vertex shader has no camera relative position");
		}

		if (const auto row = find_stable_row(stage, CONST_SRC_CODE_CAMERA_OFFSET))
		{
			redirect_constant(instructions, {IW8_BUFFER_STABLE, *row}, temps.camera_offset);
		}

		convert_scene_constants(stage, {});

		if (lit)
		{
			kinds.insert({INPUT_COORDS, INPUT_NORMAL, INPUT_TANGENT});
		}

		if (vertex_lit && layout.reads_probes)
		{
			kinds.insert({INPUT_PROBE_INDICES, INPUT_PROBE_WEIGHTS});
		}

		input_registers registers;
		for (const auto kind : kinds)
		{
			const auto index = static_cast<std::uint32_t>(registers.size());
			registers.emplace(kind, index);
		}

		const auto instance = instanced ? std::optional(static_cast<std::uint32_t>(registers.size())) : std::nullopt;
		stage.add_prologue([&](auto& a)
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto buffer = asm_::create_operand<D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER>(IW7_BUFFER_INSTANCES);
			if (instanced)
			{
				a.ishl(scratch.select("x"), asm_::v(*instance).select("x"), dxbc::uint_literal(2));
			}

			for (auto i = 0u; i < 3; i++)
			{
				const auto row = asm_::r(temps.world + i);
				const auto source = instanced ? buffer[scratch.select("x") + i] : code_constant(target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 + i);
				a.mov(row.select("xyzw"), source.select("xyzw"));
			}

			const auto position = asm_::r(temps.instance);
			for (auto i = 0u; i < 3; i++)
			{
				const auto component = alys::shader::component_x + i;
				const auto row = asm_::r(temps.world + i);
				a.add(scratch.select("x"), row.select("w"), code_constant(target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET).select(component).neg());
				a.dp3(position.select(component), asm_::v(registers.at(INPUT_POSITION)).select("xyzx"), row.select("xyzx"));
				a.add(position.select(component), position.select(component), scratch.select("x"));
			}

			a.mul(position.select("xyz"), position.select("xyzx"), asm_::l(4096.0f, 4096.0f, 4096.0f, 0.0f));
			a.ftoi(position.select("xyz"), position.select("xyzx"));
			a.mov(asm_::r(temps.camera_offset).select("xyzw"), dxbc::uint_literals(0, 0, 0, 0));
			for (auto i = 0u; dynamic && i < 4; i++)
			{
				a.mov(asm_::r(temps.matrix + i).select("xyzw"), asm_::l(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f, i == 3 ? 1.0f : 0.0f));
				if (i < 3)
				{
					a.mov(asm_::r(temps.matrix + i).select("w"), position.select(alys::shader::component_x + i));
				}
			}

			if (registers.contains(INPUT_COLOR))
			{
				emit_packed_bytes(a, temps.color, registers.at(INPUT_COLOR));
			}

			if (registers.contains(INPUT_COORDS))
			{
				a.f32tof16(scratch.select("xy"), asm_::v(registers.at(INPUT_COORDS)).select("xyxx"));
				a.ishl(scratch.select("y"), scratch.select("y"), dxbc::uint_literal(16));
				a.or_(asm_::r(temps.vertex).select("z"), scratch.select("x"), scratch.select("y"));
			}

			if (registers.contains(INPUT_SELF_VISIBILITY))
			{
				a.mov(asm_::r(temps.vertex).select("x"), asm_::v(registers.at(INPUT_SELF_VISIBILITY)).select("x"));
			}

			if (registers.contains(INPUT_NORMAL))
			{
				for (const auto& [kind, dest] : std::initializer_list<std::pair<std::uint32_t, std::uint32_t>>{{INPUT_NORMAL, temps.normal}, {INPUT_TANGENT, temps.tangent}})
				{
					const auto value = asm_::r(dest);
					a.mad(scratch.select("xyz"), asm_::v(registers.at(kind)).select("xyzx"), asm_::l(2.0f, 2.0f, 2.0f, 0.0f), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
					for (auto i = 0u; i < 3; i++)
					{
						a.dp3(value.select(alys::shader::component_x + i), scratch.select("xyzx"), asm_::r(temps.world + i).select("xyzx"));
					}

					a.dp3(value.select("w"), value.select("xyzx"), value.select("xyzx"));
					a.rsq(value.select("w"), value.select("w"));
					a.mul(value.select("xyz"), value.select("xyzx"), value.select("wwww"));
				}

				emit_frame_dword(a, temps);
				a.lt(scratch.select("x"), asm_::l(0.0f), asm_::v(registers.at(INPUT_TANGENT)).select("w"));
				a.and_(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(1u << 29));
				a.or_(asm_::r(temps.vertex).select("y"), asm_::r(temps.vertex).select("y"), scratch.select("x"));
			}

			if (layout.reads_probes)
			{
				emit_model_probe(a, temps, instance, registers);
				for (auto i = 0u; i < layout.probe_tiles; i++)
				{
					a.mov(asm_::o(output + 2 + i).select("xyzw"), asm_::r(temps.tiles + i).select("xyzw"));
				}

				if (layout.probe_tiles)
				{
					a.mov(asm_::o(output + 1).select("xyzw"), asm_::r(temps.coefficients).select("xyzw")); // w is the sun visibility
				}
			}
		});

		if (lit)
		{
			layout.position_output = output;
			stage.program.add_output("TEXCOORD", 5, "xyz", output, alys::shader::NONE, alys::shader::format_float, "");
			stage.declare([&](auto& a)
			{
				a.dcl_output(asm_::o(output).select("xyz"));
			});
		}

		if (layout.probe_tiles)
		{
			layout.probe_output = output + 1;
			for (auto i = 0u; i <= layout.probe_tiles; i++)
			{
				const auto index = layout.probe_output + i;
				stage.program.add_output("TEXCOORD", TEXCOORD_PROBE + i, "xyzw", index, alys::shader::NONE, alys::shader::format_float, "");
				stage.declare([&](auto& a)
				{
					a.dcl_output(asm_::o(index).select("xyzw"));
				});
			}
		}

		write_inputs(stage, registers, layout);
		if (instanced)
		{
			stage.program.add_input("SV_InstanceID", 0, "x", *instance, alys::shader::INSTID, alys::shader::format_uint, "x");
			stage.declare([&](auto& a)
			{
				a.dcl_input_sgv(asm_::v(*instance).select("x"), asm_::instance_id);
				a.dcl_constantbuffer(asm_::cb(IW7_BUFFER_INSTANCES, IW7_INSTANCE_ROWS), asm_::dynamic_indexed);
				if (layout.reads_probes)
				{
					a.dcl_constantbuffer(asm_::cb(IW7_BUFFER_INSTANCES_LIGHTING, IW7_INSTANCE_LIGHTING_ROWS), asm_::dynamic_indexed);
				}
			});
		}

		if (layout.reads_probes)
		{
			stage.declare([&](auto& a)
			{
				a.dcl_resource_raw(asm_::t(IW7_SLOT_MODEL_PROBES));
			});
		}

		return layout;
	}
}
