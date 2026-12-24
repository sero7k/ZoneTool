#include <std_include.hpp>

#include "../../include.hpp"
#include "../map_data/lights.hpp"
#include "effect_light.hpp"
#include "effect_vertex.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		using map_data::light_record;

		std::optional<effect_lightmap> find_effect_lightmap(const shader_stage& stage)
		{
			if (const auto slot = find_code_texture(stage, TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_COLOR))
			{
				return effect_lightmap{*slot, false};
			}

			if (const auto slot = find_code_texture(stage, TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH))
			{
				return effect_lightmap{*slot, true};
			}

			return {};
		}

		std::uint32_t add_map_texture(shader_stage& stage, const char* name, const std::uint32_t dimension)
		{
			const auto slot = find_free_texture(stage);
			declare_texture(stage, slot, dimension);
			bind_material_texture(stage, slot, name);
			return slot;
		}

		std::uint32_t add_map_sampler(shader_stage& stage, const char* name)
		{
			const auto slot = find_free_sampler(stage);
			declare_sampler(stage, slot, asm_::mode_default);
			bind_material_sampler(stage, slot, name);
			return slot;
		}

		effect_light make_effect_light(shader_stage& stage, const bool harmonic)
		{
			const auto temps = add_temps(stage, 12);
			return
			{
				.stage = stage,
				.harmonic = harmonic,
				.total = temps,
				.world = temps + 3,
				.radiance = temps + 4,
				.direction = temps + 5,
				.axis = temps + 6,
				.cell = temps + 7,
				.range = temps + 8,
				.scratch = temps + 9,
				.texel = temps + 10,
				.value = temps + 11,
				.volume_slot = add_map_texture(stage, "modelLightVolume", asm_::texture3d),
				.volume_sampler = add_map_sampler(stage, "modelLightVolume"),
				.grid_slot = add_map_texture(stage, "lightGrid", asm_::texture3d),
				.record_slot = add_map_texture(stage, "lightRecords", asm_::texture2d),
				.profile_slot = add_map_texture(stage, "iesLookup", asm_::texture2d),
				.profile_sampler = add_map_sampler(stage, "iesLookup"),
			};
		}

		constant_row get_eye_constant(shader_stage& stage, const std::int32_t source, const std::int32_t h1_source)
		{
			const auto constant = find_code_constant(stage, source);
			return constant ? *constant : bind_code_constant(stage, ARG_GROUP_STABLE, h1_source);
		}

		constant_row get_world_matrix(shader_stage& stage)
		{
			const auto matrix = find_code_constant(stage, CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0);
			if (!matrix)
			{
				throw std::runtime_error("lit effect shader has no world matrix");
			}

			return *matrix;
		}

		void emit_world_position(const effect_light& light, alys::shader::assembler& a)
		{
			const auto matrix = get_world_matrix(light.stage);
			const auto matrix_offset = constant_operand(get_eye_constant(light.stage, CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET, target::CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET));
			const auto eye = constant_operand(get_eye_constant(light.stage, CONST_SRC_CODE_EYEOFFSET, target::CONST_SRC_CODE_EYEOFFSET));
			const auto world = asm_::r(light.world);
			for (const auto& [component, row] : {std::pair{"x", 0u}, std::pair{"y", 1u}, std::pair{"z", 2u}})
			{
				const auto axis = asm_::cb(matrix.buffer, matrix.row + row);
				a.dp3(world.select(component), asm_::v(EFFECT_INPUT_POSITION).select("xyzx"), axis.select("xyzx"));
				a.add(world.select(component), world.select(component), axis.select("w"));
			}

			a.add(world.select("xyz"), world.select("xyzx"), matrix_offset.select("xyzx").neg());
			a.add(world.select("xyz"), world.select("xyzx"), eye.select("xyzx"));
		}

		void emit_volume_coordinate(const effect_light& light, alys::shader::assembler& a)
		{
			const auto origin = constant_operand(bind_material_constant(light.stage, "lightVolumeOrigin"));
			const auto size = constant_operand(bind_material_constant(light.stage, "lightVolumeSize"));
			const auto coordinate = asm_::r(light.texel);
			const auto limit = asm_::r(light.scratch);
			a.add(coordinate.select("xyz"), asm_::r(light.world).select("xyzx"), origin.select("xyzx").neg());
			a.mul(coordinate.select("xyz"), coordinate.select("xyzx"), origin.select("wwww"));
			a.max(coordinate.select("xyz"), coordinate.select("xyzx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.add(limit.select("xyz"), size.select("xyzx"), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
			a.min(coordinate.select("xyz"), coordinate.select("xyzx"), limit.select("xyzx"));
			a.add(coordinate.select("xyz"), coordinate.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.div(coordinate.select("xyz"), coordinate.select("xyzx"), size.select("xyzx"));
			a.mul(coordinate.select("w"), coordinate.select("z"), asm_::l(1.0f / 7));
		}

		void emit_volume_slab(const effect_light& light, alys::shader::assembler& a, const std::uint32_t slab)
		{
			const auto coordinate = asm_::r(light.texel);
			a.add(coordinate.select("z"), coordinate.select("w"), asm_::l(static_cast<float>(slab) / 7));
			a.sample_l_indexable(asm_::r(light.value).select("xyzw"), coordinate.select("xyzx"), asm_::t(light.volume_slot).select("xyzw"),
				asm_::s(light.volume_sampler), asm_::l(0.0f));
		}

		void emit_light_volume(const effect_light& light, alys::shader::assembler& a)
		{
			const auto value = asm_::r(light.value);
			const auto red = asm_::r(light.total);
			const auto green = asm_::r(light.total + 1);
			const auto blue = asm_::r(light.total + 2);
			emit_volume_coordinate(light, a);
			emit_volume_slab(light, a, 6);
			a.mov(asm_::r(light.world).select("w"), value.select("w"));
			emit_volume_slab(light, a, 0);
			if (!light.harmonic)
			{
				a.mov(red.select("x"), value.select("x"));
				emit_volume_slab(light, a, 2);
				a.mov(red.select("y"), value.select("y"));
				emit_volume_slab(light, a, 4);
				a.mov(red.select("z"), value.select("z"));
				return;
			}

			a.mov(red.select("xyzw"), value.select("xyzw"));
			emit_volume_slab(light, a, 2);
			a.mov(green.select("xyz"), value.select("yzwy"));
			emit_volume_slab(light, a, 3);
			a.mov(green.select("w"), value.select("x"));
			emit_volume_slab(light, a, 4);
			a.mov(blue.select("xy"), value.select("zwzz"));
			emit_volume_slab(light, a, 5);
			a.mov(blue.select("zw"), value.select("xxxy"));
			for (const auto& channel : {red, green, blue})
			{
				a.mul(channel.select("xyzw"), channel.select("xyzw"), asm_::l(0.282095f, -0.325735f, 0.325735f, -0.325735f));
			}
		}

		void emit_radiance(const effect_light& light, alys::shader::assembler& a)
		{
			const auto radiance = asm_::r(light.radiance);
			const auto total = asm_::r(light.total);
			if (!light.harmonic)
			{
				a.add(total.select("xyz"), total.select("xyzx"), radiance.select("xyzx"));
				return;
			}

			const auto basis = asm_::r(light.scratch);
			a.mov(basis.select("x"), asm_::l(0.25f));
			a.mul(basis.select("yzw"), asm_::r(light.direction).select("xyzx"), asm_::l(0.0f, 0.25f, 0.25f, 0.25f));
			for (const auto& [channel, component] : {std::pair{0u, "xxxx"}, std::pair{1u, "yyyy"}, std::pair{2u, "zzzz"}})
			{
				const auto row = asm_::r(light.total + channel);
				a.mad(row.select("xyzw"), basis.select("xyzw"), radiance.select(component), row.select("xyzw"));
			}
		}

		void emit_sun(const effect_light& light, alys::shader::assembler& a)
		{
			const auto sun = constant_operand(bind_material_constant(light.stage, "sunLightDir"));
			const auto color = constant_operand(bind_material_constant(light.stage, "sunLightColor"));
			const auto direction = asm_::r(light.direction);
			const auto radiance = asm_::r(light.radiance);
			a.mov(direction.select("xyz"), sun.select("xyzx"));
			a.mul(radiance.select("w"), asm_::r(light.world).select("w"), sun.select("w"));
			if (!light.harmonic)
			{
				a.mov_sat(direction.select("w"), sun.select("z"));
				a.mul(radiance.select("w"), radiance.select("w"), direction.select("w"));
			}

			a.mul(radiance.select("xyz"), color.select("xyzx"), radiance.select("wwww"));
			emit_radiance(light, a);
		}

		void emit_record_load(const effect_light& light, alys::shader::assembler& a, const std::uint32_t destination, const std::size_t offset)
		{
			const auto texel = asm_::r(light.texel);
			a.mov(texel.select("yzw"), dxbc::uint_literals(0, static_cast<std::uint32_t>(offset / sizeof(float)), 0, 0));
			a.mov(texel.select("x"), asm_::r(light.range).select("w"));
			a.ld_indexable(asm_::r(destination).select("xyzw"), texel.select("xyzw"), asm_::t(light.record_slot).select("xyzw"));
		}

		void emit_light_direction(const effect_light& light, alys::shader::assembler& a)
		{
			const auto world = asm_::r(light.world);
			const auto axis = asm_::r(light.axis);
			const auto direction = asm_::r(light.direction);
			const auto scratch = asm_::r(light.scratch);
			emit_record_load(light, a, light.axis, offsetof(light_record, half_axis));
			emit_record_load(light, a, light.direction, offsetof(light_record, position));
			a.add(scratch.select("xyz"), world.select("xyzx"), direction.select("xyzx").neg());
			a.dp3(scratch.select("x"), scratch.select("xyzx"), axis.select("xyzx"));
			a.dp3(scratch.select("y"), axis.select("xyzx"), axis.select("xyzx"));
			a.div(scratch.select("x"), scratch.select("x"), scratch.select("y"));
			a.max(scratch.select("x"), scratch.select("x"), asm_::l(-1.0f));
			a.min(scratch.select("x"), scratch.select("x"), asm_::l(1.0f));
			a.mad(direction.select("xyz"), axis.select("xyzx"), scratch.select("xxxx"), direction.select("xyzx"));
			a.add(direction.select("xyz"), direction.select("xyzx"), world.select("xyzx").neg());
			a.dp3(scratch.select("x"), direction.select("xyzx"), direction.select("xyzx"));
			a.sqrt(scratch.select("x"), scratch.select("x"));
			a.max(scratch.select("x"), scratch.select("x"), asm_::l(0.001f));
			a.div(direction.select("xyz"), direction.select("xyzx"), scratch.select("xxxx"));
		}

		void emit_attenuation(const effect_light& light, alys::shader::assembler& a)
		{
			const auto direction = asm_::r(light.direction);
			const auto scratch = asm_::r(light.scratch); // distance, cosine
			const auto value = asm_::r(light.value);
			emit_record_load(light, a, light.value, offsetof(light_record, direction));
			a.dp3(scratch.select("y"), value.select("xyzx"), direction.select("xyzx"));
			a.and_(scratch.select("z"), value.select("w"), dxbc::uint_literal(0x300));
			a.ieq(scratch.select("z"), scratch.select("z"), dxbc::uint_literal(0x200)); // spot light
			emit_record_load(light, a, light.value, offsetof(light_record, cone_scale));
			a.mad_sat(scratch.select("w"), scratch.select("y"), value.select("x"), value.select("y"));
			a.movc(scratch.select("w"), scratch.select("z"), scratch.select("w"), asm_::l(1.0f));
			a.mad(scratch.select("z"), scratch.select("x").neg(), direction.select("w"), asm_::l(1.0f));
			a.mul_sat(scratch.select("z"), scratch.select("z"), value.select("w"));
			a.mul(scratch.select("w"), scratch.select("w"), scratch.select("z"));

			emit_record_load(light, a, light.value, offsetof(light_record, ies_offset));
			a.mul(scratch.select("z"), scratch.select("y"), scratch.select("y"));
			a.mad(scratch.select("z"), scratch.select("z"), asm_::l(-0.5f), asm_::l(0.5f));
			a.add(value.select("z"), scratch.select("z").neg(), asm_::l(1.0f));
			a.lt(value.select("w"), asm_::l(0.0f), scratch.select("y"));
			a.movc(scratch.select("z"), value.select("w"), scratch.select("z"), value.select("z"));
			a.mad(value.select("x"), scratch.select("z"), value.select("y"), value.select("x"));
			a.mov(value.select("y"), asm_::l(0.5f));
			a.sample_l_indexable(value.select("xyzw"), value.select("xyxx"), asm_::t(light.profile_slot).select("xyzw"), asm_::s(light.profile_sampler), asm_::l(0.0f));
			a.mul(scratch.select("w"), scratch.select("w"), value.select("x"));

			a.mad(scratch.select("z"), scratch.select("w"), asm_::l(-2.0f), asm_::l(3.0f));
			a.mul(scratch.select("w"), scratch.select("w"), scratch.select("w"));
			a.mul(scratch.select("w"), scratch.select("w"), scratch.select("z"));
			a.div(scratch.select("z"), asm_::r(light.axis).select("w"), scratch.select("x"));
			a.mul_sat(scratch.select("z"), scratch.select("z"), scratch.select("z"));
			a.mul(scratch.select("w"), scratch.select("w"), scratch.select("z"));
			a.min(scratch.select("w"), scratch.select("w"), asm_::l(0.001f));
		}

		void emit_local_light(const effect_light& light, alys::shader::assembler& a)
		{
			const auto value = asm_::r(light.value);
			emit_light_direction(light, a);
			emit_attenuation(light, a);
			emit_record_load(light, a, light.value, offsetof(light_record, color));
			a.mul(asm_::r(light.radiance).select("xyz"), value.select("xyzx"), asm_::r(light.scratch).select("wwww"));
			emit_radiance(light, a);
		}

		void emit_light_cell(const effect_light& light, alys::shader::assembler& a)
		{
			const auto origin = constant_operand(bind_material_constant(light.stage, "lightGridOrigin"));
			const auto size = constant_operand(bind_material_constant(light.stage, "lightGridSize"));
			const auto cell = asm_::r(light.cell);
			const auto texel = asm_::r(light.texel);
			const auto value = asm_::r(light.value);
			a.add(cell.select("xyz"), asm_::r(light.world).select("xyzx"), origin.select("xyzx").neg());
			a.mul(cell.select("xyz"), cell.select("xyzx"), origin.select("wwww"));
			a.max(cell.select("xyz"), cell.select("xyzx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.add(texel.select("xyz"), size.select("xyzx"), asm_::l(-1.0f, -1.0f, -1.0f, 0.0f));
			a.min(cell.select("xyz"), cell.select("xyzx"), texel.select("xyzx"));
			a.ftoi(cell.select("xyz"), cell.select("xyzx"));
			a.ftoi(cell.select("w"), size.select("w"));
			a.iadd(cell.select("w"), cell.select("w"), dxbc::uint_literal(1));
			a.imad(cell.select("x"), cell.select("x"), cell.select("w"), dxbc::uint_literal(0));
			a.mov(texel.select("xyz"), cell.select("xyzx"));
			a.mov(texel.select("w"), dxbc::uint_literal(0));
			a.ld_indexable(value.select("xyzw"), texel.select("xyzw"), asm_::t(light.grid_slot).select("xyzw"));
			a.mad(value.select("xy"), value.select("xyxx"), asm_::l(255.0f, 255.0f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
			a.ftou(asm_::r(light.range).select("xy"), value.select("xyxx"));
		}

		void emit_mask_word(const effect_light& light, alys::shader::assembler& a)
		{
			const auto cell = asm_::r(light.cell);
			const auto texel = asm_::r(light.texel);
			const auto range = asm_::r(light.range);
			a.iadd(texel.select("x"), cell.select("x"), range.select("x"));
			a.iadd(texel.select("x"), texel.select("x"), dxbc::uint_literal(1));
			a.mov(texel.select("yz"), cell.select("xyzx"));
			a.mov(texel.select("w"), dxbc::uint_literal(0));
			a.ld_indexable(asm_::r(light.value).select("xyzw"), texel.select("xyzw"), asm_::t(light.grid_slot).select("xyzw"));
			emit_bytes_to_dword(a, light.value);
			a.mov(range.select("z"), asm_::r(light.value).select("x"));
		}

		void emit_local_lights(const effect_light& light, alys::shader::assembler& a)
		{
			const auto range = asm_::r(light.range); // word, last word, mask, light
			const auto value = asm_::r(light.value);
			emit_light_cell(light, a);
			a.loop();
			a.ult(value.select("x"), range.select("y"), range.select("x"));
			a.breakc_nz(value.select("x"));
			emit_mask_word(light, a);
			a.loop();
			a.breakc_z(range.select("z"));
			a.firstbit_lo(range.select("w"), range.select("z"));
			a.iadd(value.select("x"), range.select("z"), dxbc::uint_literal(0xFFFFFFFF));
			a.and_(range.select("z"), range.select("z"), value.select("x"));
			a.imad(range.select("w"), range.select("x"), dxbc::uint_literal(32), range.select("w"));
			emit_local_light(light, a);
			a.endloop();
			a.iadd(range.select("x"), range.select("x"), dxbc::uint_literal(1));
			a.endloop();
		}

		instruction_list make_light_code(const effect_light& light)
		{
			return assemble([&](auto& a)
			{
				emit_world_position(light, a);
				emit_light_volume(light, a);
				emit_sun(light, a);
				emit_local_lights(light, a);
			});
		}

		template <typename Callback>
		void replace_lightmap_reads(shader_stage& stage, const effect_lightmap& lightmap, Callback&& get_row)
		{
			auto count = 0u;
			instruction_list result;
			for (const auto& instruction : stage.program.get_instructions())
			{
				if (!reads_resource(instruction, lightmap.slot))
				{
					result.emplace_back(instruction);
					continue;
				}

				const auto read = dxbc::read_components(instruction.operands[2], instruction.operands[0].components.mask, instruction.opcode.type);
				if (!lightmap.harmonic && (read & 0x8))
				{
					throw std::runtime_error("effect lightmap alpha has no h1 value");
				}

				operand_t source = get_row(lightmap.harmonic ? count : 0u).select("xyzw").swz();
				source.components = instruction.operands[2].components;
				const auto code = assemble([&](auto& a)
				{
					a.mov(instruction.operands[0], source);
				});

				result.insert(result.end(), code.begin(), code.end());
				count++;
			}

			if (lightmap.harmonic && count != 3)
			{
				throw std::runtime_error(utils::string::va("effect lightmap has %u harmonic reads", count));
			}

			stage.program.get_instructions() = std::move(result);
		}

		std::uint32_t find_free_register(shader_stage& stage, const std::uint32_t chunk)
		{
			auto result = 0u;
			for (const auto& element : stage.program.get_signatures()[chunk])
			{
				result = element.register_ == 0xFFFFFFFF ? result : std::max(result, element.register_ + 1);
			}

			return result;
		}

		std::uint32_t replace_lightmap_output(shader_stage& stage, const std::uint8_t mask)
		{
			auto& element = dxbc::find_signature_element(stage.program, alys::shader::chunk_osgn, [](const dxbc::signature_element& entry)
			{
				return entry.name == "TEXCOORD" && entry.semantic_index == 11;
			}, "TEXCOORD11");

			element.mask = mask;
			element.rw_mask = 0;
			const auto unused = add_temps(stage, 1);
			for (auto& instruction : stage.program.get_instructions())
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type != D3D10_SB_OPERAND_TYPE_OUTPUT || operand.indices[0].value.uint32 != element.register_)
					{
						continue;
					}

					if (dxbc::is_declaration(instruction))
					{
						operand.components.mask = mask;
					}
					else
					{
						operand = dxbc::as_temp(operand, unused);
					}
				}
			}

			return element.register_;
		}

		void add_light_output(shader_stage& vertex, shader_stage& pixel, const std::uint32_t index, const std::uint32_t row)
		{
			vertex.program.add_output("TEXCOORD", index, "xyzw", row, alys::shader::NONE, alys::shader::format_float, "");
			insert_prologue(vertex, assemble([&](auto& a)
			{
				a.dcl_output(asm_::o(row).select("xyzw"));
			}));

			pixel.program.add_input("TEXCOORD", index, "xyzw", row, alys::shader::NONE, alys::shader::format_float, "xyzw");
			read_pixel_input(pixel, "TEXCOORD", index, 0xF);
		}

		void connect_pixel_light(const effect_light& light, shader_stage& pixel, const effect_lightmap& lightmap)
		{
			auto& vertex = light.stage;
			const auto mask = static_cast<std::uint8_t>(light.harmonic ? 0xF : 0x7);
			std::vector<std::uint32_t> outputs{replace_lightmap_output(vertex, mask)};
			read_pixel_input(pixel, "TEXCOORD", 11, mask);
			for (auto index = 12u; light.harmonic && index < 14; index++)
			{
				const auto row = std::max(find_free_register(vertex, alys::shader::chunk_osgn), find_free_register(pixel, alys::shader::chunk_isgn));
				add_light_output(vertex, pixel, index, row);
				outputs.emplace_back(row);
			}

			replace_lightmap_reads(pixel, lightmap, [&](const std::uint32_t row)
			{
				return asm_::v(outputs[row]);
			});

			insert_prologue(vertex, assemble([&](auto& a)
			{
				for (auto i = 0u; i < outputs.size(); i++)
				{
					const auto total = asm_::r(light.total + i);
					a.mov(asm_::o(outputs[i]).select(light.harmonic ? "xyzw" : "xyz"), total.select(light.harmonic ? "xyzw" : "xyzx"));
				}
			}));
		}
	}

	void patch_effect_light(shader_stage& vertex, shader_stage* pixel)
	{
		const auto pixel_lightmap = pixel ? find_effect_lightmap(*pixel) : std::nullopt;
		const auto lightmap = pixel_lightmap ? pixel_lightmap : find_effect_lightmap(vertex);
		if (!lightmap)
		{
			return;
		}

		const auto light = make_effect_light(vertex, lightmap->harmonic);
		if (pixel_lightmap)
		{
			connect_pixel_light(light, *pixel, *lightmap);
		}
		else
		{
			replace_lightmap_reads(vertex, *lightmap, [&](const std::uint32_t row)
			{
				return asm_::r(light.total + row);
			});
		}

		insert_prologue(vertex, make_light_code(light));
	}
}
