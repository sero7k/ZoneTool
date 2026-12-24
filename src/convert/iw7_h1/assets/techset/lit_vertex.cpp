#include <std_include.hpp>

#include "../../include.hpp"
#include "lit_vertex.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		dxbc::signature_element& find_element(shader_stage& stage, const char* name, const std::uint32_t index)
		{
			return dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [&](const dxbc::signature_element& element)
			{
				return element.name == name && element.semantic_index == index;
			}, name);
		}

		void remove_input(shader_stage& stage, const char* name, const std::uint32_t index)
		{
			const auto input = find_element(stage, name, index).register_;
			std::erase_if(stage.program.get_instructions(), [&](const instruction_t& instruction)
			{
				return dxbc::is_input_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == input;
			});

			std::erase_if(stage.program.get_signatures()[alys::shader::chunk_isgn], [&](const dxbc::signature_element& element)
			{
				return element.register_ == input;
			});
		}

		void redirect_input_to_temp(shader_stage& stage, const char* name, const std::uint32_t index, const std::uint32_t temp)
		{
			const auto input = find_element(stage, name, index).register_;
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

		std::uint32_t extend_input(shader_stage& stage, const char* name, const std::uint32_t index, const std::uint8_t mask)
		{
			auto& element = find_element(stage, name, index);
			element.mask |= mask;
			element.rw_mask |= mask;
			for (auto& instruction : stage.program.get_instructions())
			{
				if (dxbc::is_input_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == element.register_)
				{
					instruction.operands[0].components.mask |= mask;
				}
			}

			return element.register_;
		}

		std::uint32_t reuse_texcoord(shader_stage& stage, const std::uint32_t from, const std::uint32_t to, const std::uint32_t mask)
		{
			auto& element = find_element(stage, "TEXCOORD", from);
			element.semantic_index = to;
			element.component_type = D3D10_SB_REGISTER_COMPONENT_FLOAT32;
			element.mask = mask;
			element.rw_mask = mask;
			for (auto& instruction : stage.program.get_instructions())
			{
				if (dxbc::is_input_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == element.register_)
				{
					instruction.operands[0].components.mask = static_cast<std::uint8_t>(mask);
				}
			}

			return element.register_;
		}

		void emit_table_load(alys::shader::assembler& a, const std::uint32_t slot, const std::uint32_t value, const std::uint32_t texel, const operand_t& index)
		{
			a.ushr(asm_::r(texel).select("y"), index, dxbc::uint_literal(11));
			a.and_(asm_::r(texel).select("x"), index, dxbc::uint_literal(2047));
			a.mov(asm_::r(texel).select("zw"), dxbc::uint_literals(0, 0, 0, 0));
			a.ld_indexable(asm_::r(value).select("xyzw"), asm_::r(texel).select("xyzw"), asm_::t(slot).select("xyzw"));
		}

		template <typename Callback>
		void replace_probe_loads(shader_stage& stage, Callback&& emit)
		{
			instruction_list result;
			for (const auto& instruction : stage.program.get_instructions())
			{
				if (!reads_resource(instruction, SLOT_MODEL_PROBES))
				{
					result.emplace_back(instruction);
					continue;
				}

				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_RAW)
				{
					throw std::runtime_error(utils::string::va("model probe read by opcode %u", instruction.opcode.type));
				}

				auto code = assemble([&](auto& a)
				{
					emit(a, instruction);
				});

				std::ranges::move(code, std::back_inserter(result));
			}

			stage.program.get_instructions() = std::move(result);
		}

		template <typename Callback>
		void replace_probe_params(shader_stage& stage, const constant_row& params, Callback&& redirect)
		{
			for (auto& instruction : stage.program.get_instructions())
			{
				if (!reads_constant(instruction, params))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != params.buffer
						|| operand.indices[1].value.uint32 != params.row)
					{
						continue;
					}

					const auto scalar = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE;
					const auto names = std::span(operand.components.names).first(scalar ? 1 : 4);
					if (std::ranges::all_of(names, [](const auto name) { return name == 2; }))
					{
						operand = dxbc::uint_literal(4);
						continue;
					}

					for (auto& name : names)
					{
						if (name != 1 && name != 3)
						{
							throw std::runtime_error("model probe parameters are read in an unknown way");
						}

						name = name == 1 ? 0 : 1;
					}

					redirect(operand);
				}
			}
		}

		constant_row get_probe_params(shader_stage& stage)
		{
			const auto params = find_code_constant(stage, CONST_SRC_CODE_SH_PROBE_PARAMS);
			if (!params)
			{
				throw std::runtime_error("model shader has no probe parameters");
			}

			return *params;
		}

		constant_row get_eye_constant(shader_stage& stage, const std::int32_t source, const std::int32_t h1_source)
		{
			const auto constant = find_code_constant(stage, source);
			return constant ? *constant : bind_code_constant(stage, ARG_GROUP_STABLE, h1_source);
		}

		constant_row get_world_matrix(shader_stage& stage)
		{
			const auto matrix = find_code_constant(stage, CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0);
			if (!matrix || matrix->buffer != ARG_GROUP_PER_PRIM || matrix->row != 0)
			{
				throw std::runtime_error("model shader has no world matrix in the first rows");
			}

			return *matrix;
		}

		void check_free_row(shader_stage& stage, const constant_row& row, const constant_row& params)
		{
			const auto taken = std::ranges::any_of(stage.source_args, [&](const source_arg& source)
			{
				const auto last = source.arg.dest + (source.arg.type == MTL_ARG_CODE_CONST ? std::max<std::uint32_t>(source.arg.u.codeConst.rowCount, 1) : 1);
				return source.group == row.buffer && (source.arg.type == MTL_ARG_CODE_CONST || source.arg.type == MTL_ARG_LITERAL_CONST)
					&& source.arg.dest != params.row && source.arg.dest <= row.row && row.row < last;
			});

			if (taken)
			{
				throw std::runtime_error("model shader has no free row for the lighting constant");
			}
		}

		bool reads_probe_tuple(shader_stage& stage)
		{
			return has_input(stage, "TEXCOORD", 8) && has_input(stage, "TEXCOORD", 9);
		}

		void load_static_probes(shader_stage& stage, const std::uint32_t temps)
		{
			const auto texel = temps;
			const auto low = temps + 1;
			const auto high = temps + 2;
			replace_probe_loads(stage, [&](auto& a, const instruction_t& instruction)
			{
				const auto read = dxbc::read_components(instruction.operands[2], instruction.operands[0].components.mask, instruction.opcode.type);
				a.ushr(asm_::r(high).select("w"), instruction.operands[1], dxbc::uint_literal(3));
				emit_table_load(a, SLOT_MODEL_PROBES, low, texel, asm_::r(high).select("w").scalar());
				emit_halves_to_dwords(a, low);
				if (read & 0xC)
				{
					a.iadd(asm_::r(high).select("w"), asm_::r(high).select("w"), dxbc::uint_literal(1));
					emit_table_load(a, SLOT_MODEL_PROBES, high, texel, asm_::r(high).select("w").scalar());
					emit_halves_to_dwords(a, high);
					a.mov(asm_::r(low).select("zw"), asm_::r(high).select("xxxy"));
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], low));
			});

			declare_texture(stage, SLOT_MODEL_PROBES, asm_::texture2d);
			bind_material_texture(stage, SLOT_MODEL_PROBES, "modelProbes");
		}

		template <typename Callback>
		void load_probe_tuple(shader_stage& stage, const std::uint32_t temps, Callback&& emit_tuple_index)
		{
			const auto texel = temps;
			const auto value = temps + 1;
			const auto indices = temps + 3;
			const auto weights = temps + 4;
			const auto tuple_slot = find_free_texture(stage);
			declare_texture(stage, tuple_slot, asm_::texture2d);
			bind_material_texture(stage, tuple_slot, "modelProbeTuples");
			insert_prologue(stage, assemble([&](auto& a)
			{
				const auto tuple = asm_::r(value);
				const auto index = asm_::r(indices);
				const auto weight = asm_::r(weights);
				emit_tuple_index(a, index);
				emit_table_load(a, tuple_slot, value, texel, index.select("x").scalar());
				a.mad(tuple.select("xyzw"), tuple.select("xyzw"), asm_::l(65535.0f, 65535.0f, 65535.0f, 65535.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.5f));
				a.ftou(tuple.select("xyzw"), tuple.select("xyzw"));
				a.and_(index.select("xyzw"), tuple.select("xyzw"), dxbc::uint_literals(255, 255, 255, 255));
				a.ushr(tuple.select("xyzw"), tuple.select("xyzw"), dxbc::uint_literals(8, 8, 8, 8));
				a.utof(weight.select("xyzw"), tuple.select("xyzw"));
				a.div(weight.select("xyzw"), weight.select("xyzw"), asm_::l(255.0f, 255.0f, 255.0f, 255.0f));
			}));
		}

		void redirect_probe_tuple(shader_stage& stage, const std::uint32_t indices, const std::uint32_t weights)
		{
			redirect_input_to_temp(stage, "TEXCOORD", 8, indices);
			redirect_input_to_temp(stage, "TEXCOORD", 9, weights);
			remove_input(stage, "TEXCOORD", 9);
		}
	}

	bool reads_model_probes(shader_stage& stage)
	{
		return dxbc::declares_resource(stage.program.get_instructions(), SLOT_MODEL_PROBES);
	}

	void patch_self_visibility(shader_stage& stage)
	{
		if (!has_input(stage, "TEXCOORD", 7))
		{
			return;
		}

		auto& position = find_element(stage, "SV_POSITION", 0);
		const auto position_input = position.register_;
		const auto input = find_element(stage, "TEXCOORD", 7).register_;
		position.mask |= 0x8;
		position.rw_mask |= 0x8;
		for (auto& instruction : stage.program.get_instructions())
		{
			if (dxbc::is_input_declaration(instruction))
			{
				if (instruction.operands[0].indices[0].value.uint32 == position_input)
				{
					instruction.operands[0].components.mask |= 0x8;
				}

				continue;
			}

			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT && operand.indices[0].value.uint32 == input)
				{
					operand.indices[0].value.uint32 = position_input;
					std::ranges::fill(operand.components.names, std::uint8_t{3});
				}
			}
		}

		remove_input(stage, "TEXCOORD", 7);
	}

	void patch_reactive_motion(shader_stage& stage, const bool keep)
	{
		for (auto& instruction : stage.program.get_instructions())
		{
			for (auto& operand : instruction.operands)
			{
				if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != IW7_REACTIVE_MOTION_BUFFER)
				{
					continue;
				}

				if (keep || dxbc::is_declaration(instruction))
				{
					operand.indices[0].value.uint32 = H1_REACTIVE_MOTION_BUFFER;
				}
				else
				{
					operand = dxbc::uint_literals(0, 0, 0, 0);
				}
			}
		}
	}

	void patch_static_model_lighting(shader_stage& stage, const bool probe_tuple, const bool color_tuple)
	{
		get_world_matrix(stage);
		const auto params = get_probe_params(stage);
		const constant_row lighting{ARG_GROUP_PER_PRIM, 4};
		check_free_row(stage, lighting, params);
		replace_probe_params(stage, params, [&](operand_t& operand)
		{
			operand.indices[0].value.uint32 = lighting.buffer;
			operand.indices[1].value.uint32 = lighting.row;
		});

		add_code_constant(stage, lighting, target::CONST_SRC_CODE_MODEL_LIGHTMAP_PARAMS, 1);

		const auto temps = add_temps(stage, 5);
		load_static_probes(stage, temps);
		if (!probe_tuple || !reads_probe_tuple(stage))
		{
			return;
		}

		redirect_probe_tuple(stage, temps + 3, temps + 4);
		if (color_tuple)
		{
			remove_input(stage, "TEXCOORD", 8);
			const auto color = asm_::v(extend_input(stage, "COLOR", 0, 0x9));
			load_probe_tuple(stage, temps, [&](auto& a, const auto& index)
			{
				a.mad(index.select("xy"), color.select("xwxx"), asm_::l(255.0f, 255.0f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
				a.ftou(index.select("xy"), index.select("xyxx"));
				a.imad(index.select("x"), index.select("y"), dxbc::uint_literal(256), index.select("x"));
			});
			return;
		}

		const auto tuple_input = reuse_texcoord(stage, 8, 4, 0x3);
		load_probe_tuple(stage, temps, [&](auto& a, const auto& index)
		{
			a.f32tof16(index.select("xy"), asm_::v(tuple_input).select("xyxx"));
			a.iadd(index.select("xy"), index.select("xyxx"), dxbc::uint_literals(0u - 0x400, 0u - 0x400, 0, 0));
			a.imad(index.select("x"), index.select("y"), dxbc::uint_literal(30720), index.select("x"));
		});
	}

	void patch_world_model_lighting(shader_stage& stage, const bool probe_tuple)
	{
		get_world_matrix(stage);
		const auto params = get_probe_params(stage);
		const auto temps = add_temps(stage, 6);
		const auto probe_range = temps + 5;
		replace_probe_params(stage, params, [&](operand_t& operand)
		{
			operand = dxbc::as_temp(operand, probe_range);
		});

		load_static_probes(stage, temps);
		const auto uv = asm_::v(extend_input(stage, "TEXCOORD", 0, 0xC));
		const auto tuple = probe_tuple && reads_probe_tuple(stage);
		if (tuple)
		{
			redirect_probe_tuple(stage, temps + 3, temps + 4);
			remove_input(stage, "TEXCOORD", 8);
			load_probe_tuple(stage, temps, [&](auto& a, const auto& index)
			{
				a.ftou(index.select("x"), uv.select("z"));
			});
		}

		insert_prologue(stage, assemble([&](auto& a)
		{
			a.mov(asm_::r(probe_range).select("xy"), uv.select("wzww"));
			if (tuple)
			{
				a.mov(asm_::r(probe_range).select("y"), asm_::l(1.0f));
			}
		}));
	}

	void patch_dynamic_model_lighting(shader_stage& stage, const bool probe_tuple)
	{
		const auto matrix = get_world_matrix(stage);
		const auto params = get_probe_params(stage);
		replace_constant(stage.program.get_instructions(), params, {0, 0, 1, std::bit_cast<std::uint32_t>(1.0f)});

		const auto temps = add_temps(stage, 8);
		const auto coordinate = temps + 4;
		const auto value = coordinate + 1;
		const auto indices = coordinate + 2;
		const auto weights = coordinate + 3;
		replace_probe_loads(stage, [&](auto& a, const instruction_t& instruction)
		{
			const auto row = asm_::r(coordinate);
			const auto result = asm_::r(value);
			a.ushr(row.select("x"), instruction.operands[1], dxbc::uint_literal(4));
			a.ieq(row.select("xyz"), row.select("xxxx"), dxbc::uint_literals(0, 1, 2, 0));
			a.movc(result.select("xyzw"), row.select("zzzz"), asm_::r(temps + 2).select("xyzw"), asm_::r(temps + 3).select("xyzw"));
			a.movc(result.select("xyzw"), row.select("yyyy"), asm_::r(temps + 1).select("xyzw"), result.select("xyzw"));
			a.movc(result.select("xyzw"), row.select("xxxx"), asm_::r(temps).select("xyzw"), result.select("xyzw"));
			a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], value));
		});

		if (probe_tuple && reads_probe_tuple(stage))
		{
			redirect_probe_tuple(stage, indices, weights);
			remove_input(stage, "TEXCOORD", 8);
		}

		const auto sampler = find_free_sampler(stage);
		declare_texture(stage, SLOT_MODEL_PROBES, asm_::texture3d);
		declare_sampler(stage, sampler, asm_::mode_default);
		bind_material_texture(stage, SLOT_MODEL_PROBES, "modelLightVolume");
		bind_material_sampler(stage, sampler, "modelLightVolume");

		const auto position = asm_::v(find_element(stage, "SV_POSITION", 0).register_);
		const auto origin = constant_operand(bind_material_constant(stage, "lightVolumeOrigin"));
		const auto size = constant_operand(bind_material_constant(stage, "lightVolumeSize"));
		const auto matrix_offset = constant_operand(get_eye_constant(stage, CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET, target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET));
		const auto eye = constant_operand(get_eye_constant(stage, CONST_SRC_CODE_EYEOFFSET, target::CONST_SRC_CODE_EYEOFFSET));
		insert_prologue(stage, assemble([&](auto& a)
		{
			const auto sample = asm_::r(coordinate);
			const auto slab_value = asm_::r(value);
			const auto scratch = asm_::r(indices);
			for (const auto& [component, row] : {std::pair{"x", 0u}, std::pair{"y", 1u}, std::pair{"z", 2u}})
			{
				const auto world = asm_::cb(matrix.buffer, matrix.row + row);
				a.dp3(sample.select(component), position.select("xyzx"), world.select("xyzx"));
				a.add(sample.select(component), sample.select(component), world.select("w"));
			}

			a.add(sample.select("xyz"), sample.select("xyzx"), matrix_offset.select("xyzx").neg());
			a.add(sample.select("xyz"), sample.select("xyzx"), eye.select("xyzx"));
			a.add(sample.select("xyz"), sample.select("xyzx"), origin.select("xyzx").neg());
			a.mul(sample.select("xyz"), sample.select("xyzx"), origin.select("wwww"));
			a.max(sample.select("xyz"), sample.select("xyzx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.add(scratch.select("xyz"), size.select("xyzx"), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
			a.min(sample.select("xyz"), sample.select("xyzx"), scratch.select("xyzx"));
			a.add(sample.select("xyz"), sample.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.div(sample.select("xyz"), sample.select("xyzx"), size.select("xyzx"));
			a.mul(sample.select("z"), sample.select("z"), asm_::l(1.0f / 7));
			a.mov(asm_::r(temps + 3).select("xyzw"), dxbc::uint_literals(0, 0, 0, 0));
			for (auto slab = 0u; slab < 7; slab++)
			{
				const auto dwords = slab % 2 ? "zw" : "xy";
				if (slab)
				{
					a.add(sample.select("z"), sample.select("z"), asm_::l(1.0f / 7));
				}

				a.sample_l_indexable(slab_value.select("xyzw"), sample.select("xyzx"), asm_::t(SLOT_MODEL_PROBES).select("xyzw"), asm_::s(sampler), asm_::l(0.0f));
				a.f32tof16(slab_value.select("xyzw"), slab_value.select("xyzw"));
				a.ishl(slab_value.select("yw"), slab_value.select("xyzw"), dxbc::uint_literals(0, 16, 0, 16));
				a.or_(asm_::r(temps + slab / 2).select(dwords), slab_value.select("xzxz"), slab_value.select("ywyw"));
			}

			a.mov(asm_::r(indices).select("xyzw"), dxbc::uint_literals(0, 0, 0, 0));
			a.mov(asm_::r(weights).select("xyzw"), asm_::l(1.0f, 0.0f, 0.0f, 0.0f));
		}));
	}
}
