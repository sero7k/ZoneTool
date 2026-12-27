#include <std_include.hpp>

#include "../../include.hpp"
#include "dynamic_light.hpp"

#include "args.hpp"
#include "light_term.hpp"
#include "lit_pixel.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		void replace_indexable_temps(shader_stage& stage)
		{
			auto& instructions = stage.program.get_instructions();
			std::erase_if(instructions, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DCL_INDEXABLE_TEMP;
			});

			std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> temps;
			for (auto& instruction : instructions)
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type != D3D10_SB_OPERAND_TYPE_INDEXABLE_TEMP)
					{
						continue;
					}

					if (operand.indices[1].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32)
					{
						throw std::runtime_error("indexable temp has a dynamic index");
					}

					const std::pair element{operand.indices[0].value.uint32, operand.indices[1].value.uint32};
					if (!temps.contains(element))
					{
						temps[element] = add_temps(stage, 1);
					}

					operand = dxbc::as_temp(operand, temps[element]);
				}
			}
		}

		instruction_list get_loop_body(const instruction_list& instructions, const std::size_t begin, const std::size_t end)
		{
			instruction_list result;
			auto depth = 0;
			for (auto i = begin + 1; i < end; i++)
			{
				switch (instructions[i].opcode.type)
				{
				case D3D10_SB_OPCODE_LOOP:
				{
					const auto inner_end = find_block_end(instructions, i);
					result.insert(result.end(), instructions.begin() + i, instructions.begin() + inner_end + 1);
					i = inner_end;
					continue;
				}
				case D3D10_SB_OPCODE_IF:
					depth++;
					break;
				case D3D10_SB_OPCODE_ENDIF:
					depth--;
					break;
				case D3D10_SB_OPCODE_BREAKC:
					if (!depth)
					{
						continue;
					}
					[[fallthrough]];
				case D3D10_SB_OPCODE_BREAK:
				case D3D10_SB_OPCODE_CONTINUE:
				case D3D10_SB_OPCODE_CONTINUEC:
					throw std::runtime_error("light loop has a nested jump");
				default:
					break;
				}

				result.emplace_back(instructions[i]);
			}

			return result;
		}

		void run_light_loops_once(instruction_list& instructions)
		{
			const auto reads_light = [](const instruction_t& instruction)
			{
				return is_structured_load(instruction, SLOT_LIGHTS);
			};

			auto i = std::size_t{};
			while (i < instructions.size() && !reads_light(instructions[i]))
			{
				if (instructions[i].opcode.type == D3D10_SB_OPCODE_LOOP)
				{
					const auto end = find_block_end(instructions, i);
					if (std::any_of(instructions.begin() + i, instructions.begin() + end, reads_light))
					{
						replace_range(instructions, i, end + 1, get_loop_body(instructions, i, end));
						continue;
					}
				}

				i++;
			}
		}

		void remove_baked_shadow(instruction_list& instructions)
		{
			const auto reads_shadow = [](const instruction_t& instruction)
			{
				return reads_resource(instruction, SLOT_SPOT_SHADOWS);
			};

			const auto first = std::ranges::find_if(instructions, reads_shadow);
			if (first == instructions.end())
			{
				return;
			}

			for (auto i = static_cast<std::size_t>(first - instructions.begin()); i-- > 0;)
			{
				if (instructions[i].opcode.type != D3D10_SB_OPCODE_IF)
				{
					continue;
				}

				const auto end = find_block_end(instructions, i);
				if (std::any_of(instructions.begin() + i, instructions.begin() + end, reads_shadow)
					&& std::none_of(instructions.begin() + end, instructions.end(), reads_shadow))
				{
					replace_range(instructions, i, end + 1, get_else_code(instructions, i, end));
					return;
				}
			}

			throw std::runtime_error("light shadow has no branch");
		}

		void remove_light_profile(shader_stage& stage)
		{
			const auto slot = find_code_texture(stage, TEXTURE_SRC_CODE_IES_LOOKUP);
			for (auto& instruction : stage.program.get_instructions())
			{
				if (slot && reads_resource(instruction, *slot))
				{
					instruction = assemble([&](auto& a)
					{
						a.mov(instruction.operands[0], asm_::l(1.0f, 1.0f, 1.0f, 1.0f));
					}).front();
				}
			}
		}

		light_operands bind_light(shader_stage& stage)
		{
			const auto bind = [&](const std::int32_t source)
			{
				return constant_operand(bind_code_constant(stage, ARG_GROUP_PER_OBJECT, source));
			};

			return
			{
				.position = bind(target::CONST_SRC_CODE_LIGHT_POSITION),
				.diffuse = bind(target::CONST_SRC_CODE_LIGHT_DIFFUSE),
				.half_axis = bind(target::CONST_SRC_CODE_LIGHT_PHYSICALSIZE),
				.fade = bind(target::CONST_SRC_CODE_LIGHT_FADEOFFSET),
				.direction = bind(target::CONST_SRC_CODE_LIGHT_SPOTDIR),
				.cone = bind(target::CONST_SRC_CODE_LIGHT_SPOTFACTORS),
				.surface_position = position_input(stage),
			};
		}

		shadow_operands bind_shadow(shader_stage& stage)
		{
			const auto texture = find_free_texture(stage);
			declare_texture(stage, texture, asm_::texture2d);
			bind_code_texture(stage, texture, target::TEXTURE_SRC_CODE_SHADOWMAP_SPOT);

			const auto sampler = find_free_sampler(stage);
			declare_sampler(stage, sampler, asm_::mode_comparison);
			bind_code_sampler(stage, sampler, target::TEXTURE_SRC_CODE_SHADOWMAP_SUN);

			return
			{
				.matrix = bind_code_constant(stage, ARG_GROUP_PER_OBJECT, target::CONST_SRC_CODE_TRANSPOSE_SHADOW_LOOKUP_MATRIX, 4),
				.texel_size = constant_operand(bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_SPOT_SHADOWMAP_PIXEL_ADJUST)),
				.screen_position = asm_::v(read_pixel_input(stage, "SV_POSITION", 0, 0x3)),
				.texture = texture,
				.sampler = sampler,
			};
		}

		record_values make_record(const light_operands& light, const light_temps& temps)
		{
			record_values values;
			values.fill(asm_::l(0.0f));
			for (auto i = 0u; i < 3; i++)
			{
				const auto component = alys::shader::component_x + i;
				values[offsetof(map_data::light_record, color) / sizeof(float) + i] = asm_::r(temps.color).select(component).scalar();
				values[offsetof(map_data::light_record, half_axis) / sizeof(float) + i] = asm_::r(temps.half_axis).select(component).scalar();
				values[offsetof(map_data::light_record, position) / sizeof(float) + i] = light.position.select(component).scalar();
			}

			values[offsetof(map_data::light_record, flags) / sizeof(float)] = dxbc::uint_literal((GFX_LIGHT_TYPE_OMNI << 8) | 0xFF);
			values[offsetof(map_data::light_record, bulb_radius) / sizeof(float)] = asm_::r(temps.half_axis).select("w").scalar();
			values[offsetof(map_data::light_record, falloff_scale) / sizeof(float)] = asm_::l(1.0f);
			return values;
		}

		void replace_record_loads(instruction_list& instructions, const record_values& values)
		{
			instruction_list result;
			for (const auto& instruction : instructions)
			{
				if (!is_structured_load(instruction, SLOT_LIGHTS))
				{
					result.emplace_back(instruction);
					continue;
				}

				const auto& names = instruction.operands[3].components.names;
				const auto first_value = literal_offset(instruction.operands[2]) / sizeof(float);
				const auto loads = assemble([&](auto& a)
				{
					for (auto component = 0u; component < 4; component++)
					{
						auto destination = instruction.operands[0];
						if (destination.components.mask & (1u << component))
						{
							destination.components.mask = static_cast<std::uint8_t>(1u << component);
							a.mov(destination, values.at(first_value + names[component]));
						}
					}
				});

				result.insert(result.end(), loads.begin(), loads.end());
			}

			instructions = std::move(result);
		}

		void emit_closest_point(alys::shader::assembler& a, const light_operands& light, const light_temps& temps)
		{
			const auto to_light = asm_::r(temps.to_light);
			const auto half_axis = asm_::r(temps.half_axis);
			const auto scratch = asm_::r(temps.scratch);
			a.add(to_light.select("xyz"), light.surface_position, light.position.select("xyzx").neg());
			a.dp3(scratch.select("x"), to_light.select("xyzx"), light.half_axis.select("xyzx"));
			a.dp3(scratch.select("y"), light.half_axis.select("xyzx"), light.half_axis.select("xyzx"));
			a.div(scratch.select("x"), scratch.select("x"), scratch.select("y"));
			a.max(scratch.select("x"), scratch.select("x"), asm_::l(-1.0f));
			a.min(scratch.select("x"), scratch.select("x"), asm_::l(1.0f));
			a.mad(to_light.select("xyz"), scratch.select("xxxx"), light.half_axis.select("xyzx"), to_light.select("xyzx").neg());
			a.dp3(to_light.select("w"), to_light.select("xyzx"), to_light.select("xyzx"));
			a.movc(half_axis.select("xyz"), scratch.select("yyyy"), light.half_axis.select("xyzx"), asm_::l(1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 0.0f));
			a.max(half_axis.select("w"), light.half_axis.select("w"), asm_::l(1.0f));
		}

		void emit_attenuation(alys::shader::assembler& a, const light_operands& light, const light_temps& temps, const light_type type)
		{
			const auto attenuation = asm_::r(temps.color).select("w");
			const auto distance = asm_::r(temps.to_light).select("w");
			const auto x = asm_::r(temps.scratch).select("x");
			const auto y = asm_::r(temps.scratch).select("y");
			a.mul(x, light.position.select("w"), light.position.select("w"));
			a.mad(x, distance, x, x);
			a.add(x, x, asm_::l(-1.0f));
			a.add(y, x, distance.neg());
			a.div_sat(attenuation, x, y);

			if (type == light_type::omni)
			{
				a.mad_sat(x, distance, light.fade.select("x"), light.fade.select("y").neg());
			}
			else
			{
				a.dp4(x, light.direction.select("xyzw"), light.position.select("xyzw"));
				a.dp3(y, light.direction.select("xyzx"), light.surface_position);
				a.add(x, x, y.neg());
				a.mad_sat(x, x, light.fade.select("x"), light.fade.select("y"));
			}

			a.mul(x, x, x);
			a.mul(attenuation, attenuation, x);
		}

		void emit_cone(alys::shader::assembler& a, const light_operands& light, const light_temps& temps)
		{
			const auto attenuation = asm_::r(temps.color).select("w");
			const auto to_light = asm_::r(temps.to_light);
			const auto x = asm_::r(temps.scratch).select("x");
			const auto y = asm_::r(temps.scratch).select("y");
			a.dp3(x, to_light.select("xyzx"), light.direction.select("xyzx"));
			a.rsq(y, to_light.select("w"));
			a.mul(x, x, y);
			a.mad_sat(x, x, light.cone.select("x"), light.cone.select("y"));
			a.log(y, x);
			a.mul(y, y, light.cone.select("z"));
			a.exp(y, y);
			a.movc(x, x, y, asm_::l(0.0f));
			a.mul(attenuation, attenuation, x);
		}

		void emit_shadow(alys::shader::assembler& a, const light_operands& light, const shadow_operands& shadow, const light_temps& temps)
		{
			const auto offsets = std::to_array<std::pair<float, float>>(
			{
				{0.70710678f, -0.70710678f}, {-0.875f, 0.0f}, {0.0f, -0.625f}, {0.53033009f, 0.53033009f},
				{-0.1767767f, -0.1767767f}, {-0.35355339f, 0.35355339f}, {0.375f, 0.0f}, {0.0f, 0.125f},
			});

			const auto attenuation = asm_::r(temps.color).select("w");
			const auto shadow_position = asm_::r(temps.shadow_position);
			const auto rotation = asm_::r(temps.rotation);
			const auto scratch = asm_::r(temps.scratch);
			const auto angle = rotation.select("x");
			const auto sum = rotation.select("z");
			a.dp2(angle, shadow.screen_position.select("xyxx"), asm_::l(0.06711056f, 0.00583715f, 0.0f, 0.0f));
			a.frc(angle, angle);
			a.mul(angle, angle, asm_::l(52.9829189f));
			a.frc(angle, angle);
			a.mul(angle, angle, asm_::l(6.28318531f));
			a.sincos(angle, scratch.select("x"), angle);
			a.mov(rotation.select("y"), scratch.select("x"));

			a.mov(scratch.select("xyz"), light.surface_position);
			a.mov(scratch.select("w"), asm_::l(1.0f));
			for (auto i = 0u; i < 4; i++)
			{
				a.dp4(shadow_position.select(alys::shader::component_x + i), scratch.select("xyzw"), asm_::cb(shadow.matrix.buffer, shadow.matrix.row + i).select("xyzw"));
			}

			a.div(shadow_position.select("xyz"), shadow_position.select("xyzx"), shadow_position.select("wwww"));
			a.mov(sum, asm_::l(0.0f));
			for (const auto& [x, y] : offsets)
			{
				a.dp2(scratch.select("x"), rotation.select("xyxx"), asm_::l(-x, y, 0.0f, 0.0f));
				a.dp2(scratch.select("y"), rotation.select("xyxx"), asm_::l(y, x, 0.0f, 0.0f));
				a.mad(scratch.select("xy"), scratch.select("xyxx"), shadow.texel_size.select("xyxx"), shadow_position.select("xyxx"));
				a.sample_c_lz_indexable(scratch.select("x"), scratch.select("xyxx"), asm_::t(shadow.texture).select("xxxx"), asm_::s(shadow.sampler), shadow_position.select("z"));
				a.add(sum, sum, scratch.select("x"));
			}

			a.mad(sum, sum, asm_::l(0.125f), asm_::l(-1.0f));
			a.mad(sum, light.cone.select("w"), sum, asm_::l(1.0f));
			a.mul(attenuation, attenuation, sum);
		}

		void emit_color(alys::shader::assembler& a, const light_operands& light, const light_temps& temps)
		{
			const auto color = asm_::r(temps.color);
			const auto bulb_radius = asm_::r(temps.half_axis).select("w");
			const auto scale = asm_::r(temps.scratch).select("x");
			a.mul(scale, bulb_radius, bulb_radius);
			a.div(scale, asm_::r(temps.to_light).select("w"), scale);
			a.max(scale, scale, asm_::l(1.0f));
			a.mul(color.select("w"), color.select("w"), scale);
			a.mul(color.select("xyz"), color.select("wwww"), light.diffuse.select("xyzx"));
		}

		std::map<std::uint32_t, std::uint8_t> collect_inputs(const instruction_list& instructions)
		{
			std::map<std::uint32_t, std::uint8_t> result;
			for (const auto& instruction : instructions)
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (const auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT)
					{
						result[operand.indices[0].value.uint32] |= dxbc::read_components(operand, 0xF, instruction.opcode.type);
					}
				}
			}

			return result;
		}

		operand_t select_mask(const alys::shader::operand_proxy& operand, const std::uint8_t mask)
		{
			operand_t result = operand.select("xyzw").mask();
			result.components.mask = mask;
			return result;
		}

		operand_t select_components(const alys::shader::operand_proxy& operand, const std::uint8_t mask)
		{
			operand_t result = operand.select("xyzw").swz();
			for (auto component = 0; component < 4; component++)
			{
				if (!(mask & (1u << component)))
				{
					result.components.names[component] = static_cast<std::uint8_t>(std::countr_zero(static_cast<std::uint32_t>(mask)));
				}
			}

			return result;
		}

		instruction_list make_output_code(shader_stage& stage, const std::uint32_t first_temp, std::map<std::uint32_t, std::uint8_t> read)
		{
			return assemble([&](auto& a)
			{
				for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
				{
					const auto output = asm_::o(element.register_);
					const auto used = static_cast<std::uint8_t>(element.name.starts_with("SV_") ? element.mask : element.mask & read[element.register_]);
					const auto unused = static_cast<std::uint8_t>(element.mask & ~used);
					if (used)
					{
						a.mov(select_mask(output, used), select_components(asm_::r(first_temp + element.register_), used));
					}

					if (unused)
					{
						a.mov(select_mask(output, unused), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
					}
				}
			});
		}

		void remove_unread_inputs(shader_stage& stage)
		{
			auto& instructions = stage.program.get_instructions();
			const auto read = collect_inputs(instructions);
			std::erase_if(instructions, [&](const instruction_t& instruction)
			{
				return dxbc::is_input_declaration(instruction) && !read.contains(instruction.operands[0].indices[0].value.uint32);
			});

			std::erase_if(stage.program.get_signatures()[alys::shader::chunk_isgn], [&](const dxbc::signature_element& element)
			{
				return !read.contains(element.register_);
			});
		}
	}

	const char* light_suffix(const light_type type)
	{
		switch (type)
		{
		case light_type::omni:
			return "_omni";
		case light_type::spot:
			return "_spot";
		default:
			return "_spotsm";
		}
	}

	void patch_light_pixel(shader_stage& stage, const light_type type)
	{
		auto& instructions = stage.program.get_instructions();
		dxbc::check_single_return(instructions, "lit");
		remove_extra_targets(stage);
		dxbc::check_writes_only_o0(stage.program, "lit");

		replace_indexable_temps(stage);
		run_light_loops_once(instructions);
		remove_baked_shadow(instructions);
		remove_light_profile(stage);

		const auto first_temp = add_temps(stage, 6);
		const light_temps temps
		{
			.color = first_temp,
			.half_axis = first_temp + 1,
			.to_light = first_temp + 2,
			.rotation = first_temp + 3,
			.shadow_position = first_temp + 4,
			.scratch = first_temp + 5,
		};

		const auto light = bind_light(stage);
		replace_record_loads(instructions, make_record(light, temps));
		instructions = light_term(instructions, first_temp + 6, temps.color).extract();

		const auto shadow = type == light_type::spot_shadow ? std::optional(bind_shadow(stage)) : std::nullopt;
		insert_prologue(stage, assemble([&](auto& a)
		{
			emit_closest_point(a, light, temps);
			emit_attenuation(a, light, temps, type);
			if (type != light_type::omni)
			{
				emit_cone(a, light, temps);
			}

			if (shadow)
			{
				emit_shadow(a, light, *shadow, temps);
			}

			emit_color(a, light, temps);
		}));

		remove_dead_code(instructions);
		remove_unread_args(stage);
		remove_unused_declarations(instructions);
		stage.name += light_suffix(type);
	}

	void patch_light_vertex(shader_stage& stage, const instruction_list& pixel)
	{
		auto& instructions = stage.program.get_instructions();
		dxbc::check_single_return(instructions, "lit");

		auto output_count = 0u;
		for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
		{
			output_count = std::max(output_count, element.register_ + 1);
		}

		const auto first_temp = add_temps(stage, output_count);
		for (auto& instruction : instructions)
		{
			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_OUTPUT && !dxbc::is_declaration(instruction))
				{
					operand = dxbc::as_temp(operand, first_temp + operand.indices[0].value.uint32);
				}
			}
		}

		const auto outputs = make_output_code(stage, first_temp, collect_inputs(pixel));
		instructions.insert(instructions.end() - 1, outputs.begin(), outputs.end());
		remove_dead_code(instructions);
		remove_unread_args(stage);
		remove_unread_inputs(stage);
		stage.name += "_light";
	}
}
