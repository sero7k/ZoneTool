#include <std_include.hpp>

#include "../../include.hpp"
#include "constants.hpp"
#include "effect.hpp"
#include "pixel.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
		std::optional<std::uint32_t> find_code_buffer(const shader_stage& stage, const std::uint32_t source)
		{
			const auto arg = std::ranges::find_if(stage.source_args, [&](const MaterialShaderArgument& entry)
			{
				return entry.type == MTL_ARG_CODE_BUFFER && entry.index == source;
			});

			return arg != stage.source_args.end() ? std::optional<std::uint32_t>(arg->dest) : std::nullopt;
		}

		void erase_buffer_declaration(shader_stage& stage, const std::uint32_t slot)
		{
			std::erase_if(stage.instructions(), [&](const instruction_t& instruction)
			{
				return is_declaration(instruction) && !instruction.operands.empty() && dxbc::is_resource(instruction.operands[0], slot);
			});
		}

		void bake_emitter_data(shader_stage& stage, const Particle_MaterialData& data)
		{
			const auto slot = find_code_buffer(stage, CODE_BUFFER_EFFECT_EMITTERS);
			if (!slot)
			{
				return;
			}

			std::array<std::uint32_t, sizeof(Particle_MaterialData) / sizeof(std::uint32_t)> words;
			std::memcpy(words.data(), &data, sizeof(data));
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, *slot))
				{
					return false;
				}

				const auto first = literal_offset(instruction.operands[2]) / 4;
				const auto& names = instruction.operands[3].components.names;
				std::array<std::uint32_t, 4> values;
				for (auto i = 0u; i < values.size(); i++)
				{
					const auto word = first + names[i];
					values[i] = word < words.size() ? words[word] : 0;
				}

				a.mov(instruction.operands[0], dxbc::uint_literals(values[0], values[1], values[2], values[3]));
				return true;
			});

			erase_buffer_declaration(stage, *slot);
		}

		std::optional<std::uint32_t> find_effect_value(const shader_stage& stage, const instruction_t& instruction)
		{
			if (reads_resource(instruction, IW8_TEXTURE_HEIGHTFIELD))
			{
				return 0;
			}

			if (reads_resource(instruction, IW8_TEXTURE_SMOKE_DEPTH)) // no volumetric smoke
			{
				return 0;
			}

			if (reads_resource(instruction, IW8_TEXTURE_HALF_DEPTH))
			{
				return std::bit_cast<std::uint32_t>(std::numeric_limits<float>::max());
			}

			for (const auto& arg : stage.source_args)
			{
				if (!reads_resource(instruction, arg.dest))
				{
					continue;
				}

				if (arg.type == MTL_ARG_CODE_TEXTURE && arg.index == CODE_TEXTURE_SCENE_STENCIL)
				{
					return 0;
				}

				if (arg.type == MTL_ARG_CODE_TEXTURE && arg.index == CODE_TEXTURE_EFFECT_LIGHTMAP_SCALE
					|| arg.type == MTL_ARG_CODE_BUFFER && arg.index == CODE_BUFFER_EFFECT_OCCLUSION) // IW7 fades the color
				{
					return std::bit_cast<std::uint32_t>(1.0f);
				}
			}

			return {};
		}

		void replace_effect_resources(shader_stage& stage) // no IW7 resource
		{
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				const auto value = find_effect_value(stage, instruction);
				if (value)
				{
					a.mov(instruction.operands[0], dxbc::uint_literals(*value, *value, *value, *value));
				}

				return value.has_value();
			});
		}

		void write_position(shader_stage& stage, vertex_layout& layout)
		{
			auto output = 0u;
			for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
			{
				output = std::max(output, element.register_ + 1);
			}

			auto written = false;
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (written || instruction.opcode.type != D3D10_SB_OPCODE_DP4 || !reads_constant(instruction, code_row(target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX)))
				{
					return false;
				}

				written = true;
				const auto constant_first = instruction.operands[1].type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER;
				a.mov(asm_::o(output).select("xyz"), instruction.operands[constant_first ? 2 : 1]);
				a(instruction);
				return true;
			});

			if (!written)
			{
				throw std::runtime_error("effect has no camera relative position");
			}

			layout.position_output = output;
			stage.program.add_output("TEXCOORD", TEXCOORD_EFFECT_POSITION, "xyz", output, alys::shader::NONE, alys::shader::format_float, "");
			stage.declare([&](auto& a)
			{
				a.dcl_output(asm_::o(output).select("xyz"));
			});
		}

		void finish_effect_vertex(shader_stage& stage, vertex_layout& layout)
		{
			bind_material_resources(stage);
			replace_known_constants(stage);
			write_position(stage, layout);
			convert_scene_constants(stage, {});
			bind_engine_textures(stage);
		}

		void replace_quad_loads(shader_stage& stage, const std::uint32_t slot, const std::uint32_t rows)
		{
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, slot))
				{
					return false;
				}

				const auto offset = literal_offset(instruction.operands[2]);
				const auto shift = offset / 4 % 4;
				auto source = dxbc::as_temp(instruction.operands[3], rows + offset / 16);
				for (auto& component : source.components.names)
				{
					component = static_cast<std::uint8_t>(std::min<std::uint32_t>(component + shift, 3));
				}

				a.mov(instruction.operands[0], source);
				return true;
			});

			erase_buffer_declaration(stage, slot);
		}

		void emit_quad(alys::shader::assembler& a, const std::uint32_t rows, const effect_temps& temps, const bool unlit)
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto coords = asm_::r(temps.coords);
			const auto quads = asm_::t(IW7_SLOT_EFFECT_QUADS);
			const auto load = [&](const std::uint32_t offset, const auto& dest, const char* source)
			{
				a.imad(scratch.select("y"), scratch.select("x"), dxbc::uint_literal(120), dxbc::uint_literal(offset));
				a.ld_raw(dest, scratch.select("y"), quads.select(source));
			};

			a.ushr(scratch.select("x"), asm_::v(0).select("x"), dxbc::uint_literal(2));
			load(0, asm_::r(rows + QUAD_POSITION).select("xyzw"), "xyzw");
			load(16, asm_::r(rows + QUAD_NORMAL).select("xyz"), "xyzx");
			load(28, asm_::r(rows + QUAD_EMISSIVE).select("w"), "xxxx");
			load(32, asm_::r(rows + QUAD_RIGHT).select("xyz"), "xyzx");
			load(44, asm_::r(rows + QUAD_LIGHTMAP).select("w"), "xxxx");
			load(48, asm_::r(rows + QUAD_UP).select("xyz"), "xyzx");
			load(60, asm_::r(rows + QUAD_LIGHTMAP).select("z"), "xxxx");
			load(64, coords.select("xyzw"), "xyzw");
			load(96, asm_::r(rows + QUAD_COLOR).select("xyzw"), "xyzw");
			load(88, asm_::r(rows + QUAD_LIGHTMAP).select("xy"), "xyxx");
			load(112, asm_::r(rows + QUAD_EXTENTS).select("xy"), "xyxx");

			const auto color = asm_::r(rows + QUAD_COLOR);
			a.mul(color.select("xyz"), color.select("xyzx"), color.select("xyzx"));
			if (unlit)
			{
				a.mov(asm_::r(rows + QUAD_EMISSIVE).select("xyz"), color.select("xyzx"));
			}
			else
			{
				a.mov(asm_::r(rows + QUAD_EMISSIVE).select("xyz"), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			}

			a.mov(asm_::r(rows + QUAD_UP).select("w"), asm_::l(1.0f));
			a.mov(asm_::r(rows + QUAD_EXTENTS).select("zw"), dxbc::uint_literals(0, 0, 0xFF000000, 0));

			a.lt(scratch.select("xy"), coords.select("zwzz"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.and_(scratch.select("xy"), scratch.select("xyxx"), dxbc::uint_literals(1, 2, 0, 0));
			a.or_(asm_::r(rows + QUAD_NORMAL).select("w"), scratch.select("x"), scratch.select("y"));
			a.min(scratch.select("xy"), coords.select("zwzz"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.add(coords.select("xy"), coords.select("xyxx"), scratch.select("xyxx"));
			a.max(coords.select("zw"), coords.select("zzzw").abs(), asm_::l(0.0f, 0.0f, 0.001f, 0.001f));
			a.div(coords.select("xy"), coords.select("xyxx"), coords.select("zwzz"));
			a.div(coords.select("z"), asm_::l(1.0f), coords.select("z"));
			a.round_ne(coords.select("xyz"), coords.select("xyzx"));
			a.mad(coords.select("x"), coords.select("y"), coords.select("z"), coords.select("x"));
			a.max(coords.select("x"), coords.select("x"), asm_::l(0.0f));
			a.ftou(asm_::r(rows + QUAD_RIGHT).select("w"), coords.select("x"));
		}

		void emit_mesh(alys::shader::assembler& a, const effect_temps& temps, const std::optional<std::uint32_t> atlas_row, const bool lightmapped, const bool unlit)
		{
			const auto scratch = asm_::r(temps.scratch);
			const auto coords = asm_::r(temps.coords);
			const auto color = asm_::r(temps.color);
			const auto input = asm_::v(EFFECT_INPUT_COLOR);
			a.mov(asm_::r(temps.position).select("xyzw"), asm_::v(EFFECT_INPUT_POSITION).select("xyzw"));
			a.mov(asm_::r(temps.emitter).select("x"), dxbc::uint_literal(0xFF000000));
			a.mov(asm_::r(temps.uv).select("xy"), asm_::v(EFFECT_INPUT_COORDS).select("xyxx"));
			a.mov(asm_::r(temps.normal).select("xyzw"), asm_::v(EFFECT_INPUT_NORMAL).select("xyzw"));
			a.mov(asm_::r(temps.tangent).select("xyzw"), asm_::v(EFFECT_INPUT_TANGENT).select("xyzw"));
			if (lightmapped)
			{
				a.mov(asm_::r(temps.lightmap).select("xy"), asm_::v(EFFECT_INPUT_LIGHTMAP).select("xyxx"));
			}

			a.mul(scratch.select("xyz"), input.select("xyzx"), input.select("xyzx"));
			a.mov(scratch.select("w"), input.select("w"));
			a.f32tof16(scratch.select("xyzw"), scratch.select("xyzw"));
			a.ishl(coords.select("xy"), scratch.select("ywyy"), dxbc::uint_literal(16));
			a.or_(color.select("xy"), scratch.select("xzxx"), coords.select("xyxx"));
			if (unlit)
			{
				a.ushr(coords.select("xyz"), scratch.select("xyzx"), dxbc::uint_literals(4, 4, 5, 0));
				a.ishl(coords.select("yz"), coords.select("yyzy"), dxbc::uint_literals(0, 11, 22, 0));
				a.or_(coords.select("x"), coords.select("x"), coords.select("y"));
				a.or_(color.select("z"), coords.select("x"), coords.select("z"));
			}
			else
			{
				a.mov(color.select("z"), dxbc::uint_literal(0x3C0 | 0x3C0 << 11 | 0x1E0u << 22)); // 1.0
			}

			a.ushr(scratch.select("x"), asm_::v(EFFECT_INPUT_POSITION).select("w"), dxbc::uint_literal(16));
			a.or_(color.select("w"), scratch.select("x"), dxbc::uint_literal(0x3C000000));
			if (!atlas_row)
			{
				return;
			}

			const auto indexing = constant_operand({IW8_BUFFER_MATERIAL, *atlas_row});
			const auto tangent = asm_::r(temps.tangent);
			a.mad(scratch.select("x"), asm_::v(EFFECT_INPUT_NORMAL).select("x"), asm_::l(2.0f), asm_::l(-1.0f)); // offset of the next frame
			a.mad(scratch.select("y"), asm_::v(EFFECT_INPUT_TANGENT).select("x"), asm_::l(2.0f), asm_::l(-1.0f));
			a.lt(scratch.select("xy"), asm_::l(0.01f, 0.01f, 0.0f, 0.0f), scratch.select("xyxx"));
			a.iadd(scratch.select("z"), indexing.select("x"), dxbc::uint_literal(0xFFFFFFFF));
			a.movc(scratch.select("w"), scratch.select("y"), indexing.select("y"), scratch.select("z"));
			a.movc(scratch.select("w"), scratch.select("x"), dxbc::uint_literal(0), scratch.select("w"));
			a.utof(scratch.select("zw"), scratch.select("zzzw"));
			a.add(scratch.select("w"), scratch.select("w"), asm_::l(0.25f));
			a.max(scratch.select("z"), scratch.select("z"), asm_::l(1.0f));
			a.div(tangent.select("x"), scratch.select("w"), scratch.select("z"));
			a.and_(tangent.select("y"), asm_::v(EFFECT_INPUT_POSITION).select("w"), dxbc::uint_literal(0xFFFF));
			a.f16tof32(tangent.select("y"), tangent.select("y"));
			a.mov(tangent.select("z"), asm_::l(0.0f));
			a.mad(tangent.select("xyz"), tangent.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.mov(asm_::r(temps.normal).select("xyzw"), asm_::l(0.5f, 0.5f, 1.0f, 1.0f));
		}

		std::optional<std::uint32_t> convert_atlas_tangent(shader_stage& stage, const std::uint32_t tangent) // the frame needs no unit vector
		{
			auto& instructions = stage.instructions();
			std::optional<std::uint32_t> row;
			auto first = instructions.size();
			for (auto i = std::size_t{0}; i < instructions.size(); i++)
			{
				const auto& instruction = instructions[i];
				if (is_declaration(instruction))
				{
					continue;
				}

				first = first == instructions.size() && reads_temp(instruction, tangent, 0xF) ? i : first;
				if (instruction.opcode.type != D3D10_SB_OPCODE_IADD || row || first == instructions.size())
				{
					continue;
				}

				for (auto j = 1u; j < instruction.operands.size(); j++)
				{
					const auto& operand = instruction.operands[j];
					if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == IW8_BUFFER_MATERIAL)
					{
						row = operand.indices[1].value.uint32;
					}
				}
			}

			if (!row)
			{
				return {};
			}

			const auto length = std::find_if(instructions.begin() + first, instructions.end(), [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_RSQ;
			});

			if (length == instructions.end())
			{
				throw std::runtime_error("effect frame vector is not known");
			}

			const auto dest = length->operands[0];
			*length = assemble([&](auto& a) { a.mov(dest, asm_::l(1.0f, 1.0f, 1.0f, 1.0f)); }).front();
			return row;
		}
	}

	void prepare_effect_stage(shader_stage& stage, const Particle_MaterialData& data)
	{
		bake_emitter_data(stage, data);
		replace_effect_resources(stage);
	}

	bool is_unlit_effect(shader_stage& pixel)
	{
		const auto& signature = pixel.program.get_signatures()[alys::shader::chunk_isgn];
		return std::ranges::none_of(signature, [](const auto& element)
		{
			return element.name == "COLOR" && !element.semantic_index && element.rw_mask & 0x7;
		});
	}

	bool is_distortion(const shader_stage& pixel)
	{
		return std::ranges::any_of(pixel.source_args, [](const MaterialShaderArgument& arg)
		{
			return arg.type == MTL_ARG_CODE_TEXTURE && arg.index == CODE_TEXTURE_RESOLVED_SCENE;
		});
	}

	bool reads_code_texture(const shader_stage& stage, const std::uint32_t index)
	{
		return std::ranges::any_of(stage.source_args, [&](const MaterialShaderArgument& arg)
		{
			return arg.type == MTL_ARG_CODE_TEXTURE && arg.index == index;
		});
	}

	void rename_lightmap_uv(shader_stage& vertex, shader_stage& pixel)
	{
		if (!reads_code_texture(pixel, CODE_TEXTURE_EFFECT_LIGHTMAP_COLOR))
		{
			return;
		}

		for (auto* signature : {&vertex.program.get_signatures()[alys::shader::chunk_osgn], &pixel.program.get_signatures()[alys::shader::chunk_isgn]})
		{
			for (auto& element : *signature)
			{
				if (element.name == "TEXCOORD" && element.semantic_index == 5)
				{
					element.semantic_index = TEXCOORD_EFFECT_LIGHTMAP;
				}
			}
		}
	}

	bool blends_frames(shader_stage& pixel)
	{
		const auto& signature = pixel.program.get_signatures()[alys::shader::chunk_isgn];
		return std::ranges::any_of(signature, [](const auto& element)
		{
			return element.name == "TEXCOORD" && element.semantic_index == 2 && element.rw_mask & 0x4;
		});
	}

	vertex_layout convert_effect_quad_vertex(shader_stage& stage, const bool unlit)
	{
		const auto slot = find_code_buffer(stage, CODE_BUFFER_EFFECT_QUADS);
		if (!slot)
		{
			throw std::runtime_error("effect has no quad data");
		}

		vertex_layout layout;
		auto& instructions = stage.instructions();
		const auto rows = add_temps(instructions, QUAD_ROW_COUNT);
		const auto scratch = add_temps(instructions, 2);
		replace_quad_loads(stage, *slot, rows);
		stage.declare([](auto& a)
		{
			a.dcl_resource_raw(asm_::t(IW7_SLOT_EFFECT_QUADS));
		});

		stage.add_prologue([&](auto& a)
		{
			emit_quad(a, rows, {scratch, scratch + 1}, unlit);
		});

		finish_effect_vertex(stage, layout);
		return layout;
	}

	vertex_layout convert_effect_mesh_vertex(shader_stage& stage, const bool unlit)
	{
		vertex_layout layout;
		auto& instructions = stage.instructions();
		const auto first = add_temps(instructions, 9);
		const effect_temps temps{first, first + 1, first + 2, first + 3, first + 4, first + 5, first + 6, first + 7, first + 8};
		const std::map<std::string, std::uint32_t> sources =
		{
			{"POSITION", temps.position},
			{"EMITTER_INDEX", temps.emitter},
			{"COLOR", temps.color},
			{"TEXCOORD", temps.uv},
			{"NORMAL", temps.normal},
			{"TANGENT", temps.tangent},
			{"LIGHTING_TEXCOORD", temps.lightmap},
		};

		auto& signature = stage.program.get_signatures()[alys::shader::chunk_isgn];
		auto lightmapped = false;
		for (const auto& element : signature)
		{
			const auto source = sources.find(element.name);
			if (source == sources.end() || element.semantic_index)
			{
				throw std::runtime_error(utils::string::va("effect vertex input %s%u", element.name.data(), element.semantic_index));
			}

			lightmapped |= source->second == temps.lightmap;
			replace_input(instructions, element.register_, source->second);
		}

		std::erase_if(instructions, [](const instruction_t& instruction) { return dxbc::is_input_declaration(instruction); });
		signature.clear();
		const auto add_input = [&](const char* name, const std::uint32_t semantic, const std::string& mask, const std::uint32_t index, const vertex_stream& stream)
		{
			stage.program.add_input(name, semantic, mask, index, alys::shader::NONE, alys::shader::format_float, mask);
			stage.declare([&](auto& a) { a.dcl_input(asm_::v(index).select(mask)); });
			layout.streams.emplace_back(stream);
		};

		add_input("SV_POSITION", 0, "xyzw", EFFECT_INPUT_POSITION, {target::STREAM_SRC_POSITION, target::STREAM_DST_POSITION, 0xF});
		add_input("COLOR", 0, "xyzw", EFFECT_INPUT_COLOR, {target::STREAM_SRC_COLOR, target::STREAM_DST_COLOR_0, 0xF});
		add_input("TEXCOORD", 0, "xy", EFFECT_INPUT_COORDS, {target::STREAM_SRC_TEXCOORD_0, target::STREAM_DST_TEXCOORD_0, 0x3});
		add_input("NORMAL", 0, "xyzw", EFFECT_INPUT_NORMAL, {target::STREAM_SRC_NORMAL, target::STREAM_DST_NORMAL, 0xF});
		add_input("TEXCOORD", 1, "xyzw", EFFECT_INPUT_TANGENT, {target::STREAM_SRC_TANGENT, target::STREAM_DST_TEXCOORD_1, 0xF});
		if (lightmapped)
		{
			add_input("TEXCOORD", 2, "xy", EFFECT_INPUT_LIGHTMAP, {target::STREAM_SRC_LIGHTMAP_COORDS, target::STREAM_DST_TEXCOORD_2, 0x3});
			layout.effect_lightmap = true;
		}

		const auto atlas_row = convert_atlas_tangent(stage, temps.tangent);
		stage.add_prologue([&](auto& a)
		{
			emit_mesh(a, temps, atlas_row, lightmapped, unlit);
		});

		finish_effect_vertex(stage, layout);
		return layout;
	}
}
