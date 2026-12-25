#include <std_include.hpp>

#include "../../include.hpp"
#include "constants.hpp"
#include "pixel.hpp"
#include "vertex_depull.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
		std::uint32_t code_sampler(const std::uint32_t source)
		{
			return CODE_SAMPLER_BASE + source;
		}

		template <typename Dimension, typename... Args>
		void sample_level(alys::shader::assembler& a, const Dimension dimension, Args&&... args)
		{
			a.set_resource_dimension(dimension);
			a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
			a.sample_l_indexable(std::forward<Args>(args)...);
		}

		template <typename Map>
		void emit_dwords(alys::shader::assembler& a, const instruction_t& instruction, const std::uint32_t temp, Map&& map) // no slot: 0
		{
			const auto& resource = instruction.operands[3];
			const auto offset = literal_offset(instruction.operands[2]);
			const auto read = dxbc::read_components(resource, instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV);
			a.mov(asm_::r(temp + 1).select("w"), instruction.operands[1]);
			std::map<std::pair<std::uint32_t, std::uint32_t>, std::pair<std::string, std::string>> rows; // stock shaders read whole rows
			for (auto i = 0u; i < 4; i++)
			{
				if (!(read & (1u << i)))
				{
					continue;
				}

				if (const std::optional<buffer_dword> dword = map(offset + i * 4))
				{
					auto& [mask, source] = rows.try_emplace({dword->slot, dword->offset & ~0xFu}, "", "xxxx").first->second;
					mask += "xyzw"[i];
					source[i] = "xyzw"[dword->offset / 4 % 4];
				}
				else
				{
					a.mov(asm_::r(temp).select(alys::shader::component_x + i), dxbc::uint_literal(0));
				}
			}

			for (const auto& [row, components] : rows)
			{
				a.ld_structured(asm_::r(temp).select(components.first.data()), asm_::r(temp + 1).select("w"), dxbc::uint_literal(row.second),
					asm_::t(row.first).select(components.second.data()));
			}
		}

		void remove_decal_volumes(instruction_list& instructions) // TODO: map to GfxDecalVolume
		{
			const auto is_decal_load = [](const instruction_t& instruction)
			{
				return reads_resource(instruction, IW8_TEXTURE_DECAL_VOLUME_MASKS) || reads_resource(instruction, IW8_TEXTURE_DECAL_VOLUMES)
					|| std::ranges::any_of(std::views::iota(0u, 4u), [&](const std::uint32_t i) { return reads_resource(instruction, IW8_TEXTURE_MODEL_DECAL_VOLUMES + i); });
			};

			for (;;)
			{
				const auto load = std::ranges::find_if(instructions, is_decal_load);
				if (load == instructions.end())
				{
					return;
				}

				std::vector<std::size_t> loops;
				const auto index = static_cast<std::size_t>(load - instructions.begin());
				for (auto i = std::size_t{}; i < index; i++)
				{
					if (instructions[i].opcode.type == D3D10_SB_OPCODE_LOOP)
					{
						loops.emplace_back(i);
					}
					else if (instructions[i].opcode.type == D3D10_SB_OPCODE_ENDLOOP)
					{
						loops.pop_back();
					}
				}

				if (loops.empty())
				{
					const auto code = assemble([&](auto& a)
					{
						a.mov(load->operands[0], asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
					});

					replace_range(instructions, index, index + 1, code);
					continue;
				}

				replace_range(instructions, loops.front(), find_block_end(instructions, loops.front()) + 1, {});
			}
		}

		void convert_lights(shader_stage& stage, const pixel_temps& temps)
		{
			const auto value = asm_::r(temps.value);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				for (const auto& [slot, target_slot] : std::initializer_list<std::pair<std::uint32_t, std::uint32_t>>{{IW8_TEXTURE_LIGHT_MASKS, IW7_SLOT_LIGHT_TILES},
					{IW8_TEXTURE_LIGHT_CLUSTERS, IW7_SLOT_LIGHT_CLUSTERS}, {IW8_TEXTURE_LIGHT_Z_BINS, IW7_SLOT_LIGHT_Z_BINS}})
				{
					if (is_structured_load(instruction, slot))
					{
						auto index = instruction.operands[1];
						if (index.type != D3D10_SB_OPERAND_TYPE_TEMP)
						{
							a.mov(value.select("x"), index);
							index = value.select("x");
						}

						index.components.selection_mode = D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE;
						std::ranges::fill(index.components.names, index.components.names[0]);
						a.set_resource_dimension(asm_::buffer);
						a.set_resource_return_type(asm_::t_uint, asm_::t_uint, asm_::t_uint, asm_::t_uint);
						a.ld_indexable(value.select("x"), index, asm_::t(target_slot).select("xyzw"));
						a.mov(instruction.operands[0], value.select("xxxx"));
						return true;
					}
				}

				if (!is_structured_load(instruction, IW8_TEXTURE_LIGHTS))
				{
					return false;
				}

				emit_dwords(a, instruction, temps.value, [](const std::uint32_t dword)
				{
					return dword < 80 ? std::optional<buffer_dword>({IW7_SLOT_LIGHTS, dword}) : std::nullopt;
				});

				const auto offset = literal_offset(instruction.operands[2]);
				const auto read = dxbc::read_components(instruction.operands[3], instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV);
				for (auto i = 0u; i < 4; i++)
				{
					if (offset + i * 4 != 92 || !(read & (1u << i)))
					{
						continue;
					}

					const auto packed = asm_::r(temps.coord); // IES bias, scale
					a.ld_structured(packed.select("xy"), asm_::r(temps.scratch).select("w"), dxbc::uint_literal(80), asm_::t(IW7_SLOT_LIGHTS).select("xyxx"));
					a.f32tof16(packed.select("xy"), packed.select("xyxx"));
					a.ishl(packed.select("y"), packed.select("y"), dxbc::uint_literal(16));
					a.or_(value.select(alys::shader::component_x + i), packed.select("x"), packed.select("y"));
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], temps.value));
				return true;
			});
		}

		void convert_spot_shadows(shader_stage& stage, const pixel_temps& temps) // one atlas slice for each shadow, tile scale 0.5
		{
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				const auto value = asm_::r(temps.value);
				if (is_structured_load(instruction, IW8_TEXTURE_SPOT_SHADOWS))
				{
					emit_dwords(a, instruction, temps.value, [](const std::uint32_t dword)
					{
						return dword < 16 ? std::nullopt : std::optional<buffer_dword>({IW7_SLOT_SPOT_SHADOWS, dword});
					});

					const auto offset = literal_offset(instruction.operands[2]);
					for (auto i = 0u; i < 4; i++)
					{
						const auto component = value.select(alys::shader::component_x + i);
						if (offset + i * 4 == 8)
						{
							a.mov(component, asm_::l(static_cast<float>(SPOT_SHADOW_ATLAS_SIZE)));
						}
						else if (offset + i * 4 == 12)
						{
							a.utof(component, asm_::r(temps.scratch).select("w"));
							a.add(component, component, asm_::l(0.5f));
						}
					}

					a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], temps.value));
					return true;
				}

				if (!dxbc::is_sample(instruction, IW8_TEXTURE_SPOT_SHADOW_ATLAS))
				{
					return false;
				}

				const auto coord = asm_::r(temps.coord);
				a.mov(coord.select("xyzw"), instruction.operands[1]);
				a.add(coord.select("xy"), coord.select("xyxx"), coord.select("xyxx"));
				auto sample = instruction;
				sample.operands[1] = coord.select("xyzw").swz();
				sample.operands[2].indices[0].value.uint32 = code_slot(target::TEXTURE_SRC_CODE_SPOT_SHADOWMAP_ARRAY);
				a(sample);
				return true;
			});
		}

		void convert_sun_cascades(shader_stage& stage, const pixel_temps& temps)
		{
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (dxbc::is_sample(instruction, IW8_TEXTURE_SUN_EXTINCTION_RANGE))
				{
					auto source = dxbc::as_temp(instruction.operands[2], temps.value);
					a.mov(asm_::r(temps.value).select("xyzw"), asm_::l(0.0f, 1.0f, 1.0f, 1.0f));
					a.mov(instruction.operands[0], source);
					return true;
				}

				for (auto slot = static_cast<std::uint32_t>(IW8_TEXTURE_SUN_CASCADE_VIEWMODEL); slot <= IW8_TEXTURE_SUN_CASCADE_DISTANT; slot++)
				{
					if (!dxbc::is_sample(instruction, slot))
					{
						continue;
					}

					const auto coord = asm_::r(temps.coord);
					const auto slice = slot == IW8_TEXTURE_SUN_CASCADE_VIEWMODEL ? 0 : slot - IW8_TEXTURE_SUN_CASCADE_NEAR;
					a.mov(coord.select("xyzw"), instruction.operands[1]);
					a.mov(coord.select("z"), asm_::l(static_cast<float>(slice)));
					auto sample = instruction;
					sample.operands[1] = coord.select("xyzx").swz();
					sample.operands[2].indices[0].value.uint32 = code_slot(target::TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY);
					dxbc::set_resource_dimension(sample, asm_::texture2darray);
					a(sample);
					return true;
				}

				return false;
			});
		}

		void convert_scene_textures(shader_stage& stage, const pixel_temps& temps)
		{
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (!is_declaration(instruction) && (reads_resource(instruction, IW8_TEXTURE_REFLECTION_HITS) || reads_resource(instruction, IW8_TEXTURE_VOLUMETRIC_DEPTH_LIMIT)))
				{
					a.mov(instruction.operands[0], asm_::l(1.0f, 1.0f, 1.0f, 1.0f)); // no hit, no limit
					return true;
				}

				if (is_declaration(instruction) || !reads_resource(instruction, code_slot(target::TEXTURE_SRC_CODE_FLOATZ)) || instruction.opcode.type == D3D10_SB_OPCODE_RESINFO)
				{
					return false;
				}

				auto load = instruction;
				const auto source = dxbc::as_temp(instruction.operands[2], temps.value);
				load.operands[0] = asm_::r(temps.value).select("xyzw").mask();
				std::ranges::copy(std::to_array<std::uint8_t>({0, 1, 2, 3}), load.operands[2].components.names);
				a(load);
				a.mul(instruction.operands[0], source, asm_::l(1.0f / 6.0f, 1.0f / 6.0f, 1.0f / 6.0f, 1.0f / 6.0f)); // IW8 depth scale
				return true;
			});
		}

		void add_probe_cell(shader_stage& stage, const pixel_temps& temps, const std::uint32_t position_input)
		{
			stage.add_prologue([&](auto& a)
			{
				const auto world = asm_::r(temps.value);
				const auto grid = asm_::r(temps.scratch);
				const auto row = asm_::r(temps.coord);
				const auto cell = asm_::r(temps.cell);
				a.add(world.select("xyz"), asm_::v(position_input).select("xyzx"), code_constant(target::CONST_SRC_CODE_EYEOFFSET).select("xyzx"));
				a.ld_structured(grid.select("xyzw"), dxbc::uint_literal(PROBE_GRID_ELEMENT), dxbc::uint_literal(48), asm_::t(IW7_SLOT_REFLECTION_PROBES).select("xyzw"));
				for (auto i = 0u; i < 3; i++)
				{
					a.ld_structured(row.select("xyzw"), dxbc::uint_literal(PROBE_GRID_ELEMENT), dxbc::uint_literal(i * 16), asm_::t(IW7_SLOT_REFLECTION_PROBES).select("xyzw"));
					a.mad(grid.select("xyzw"), world.select(std::array{"xxxx", "yyyy", "zzzz"}[i]), row.select("xyzw"), grid.select("xyzw"));
				}

				a.div(cell.select("xy"), grid.select("xyxx"), grid.select("wwww"));
				a.sqrt(cell.select("z"), grid.select("z"));
				a.mul(cell.select("xyz"), cell.select("xyzx"), asm_::l(32.0f, 24.0f, 48.0f, 0.0f));
				a.round_ni(cell.select("xyz"), cell.select("xyzx"));
				a.ftoi(cell.select("xyz"), cell.select("xyzx"));
				a.imax(cell.select("xyz"), cell.select("xyzx"), dxbc::uint_literals(0, 0, 0, 0));
				a.imin(cell.select("xyz"), cell.select("xyzx"), dxbc::uint_literals(31, 23, 47, 0));
				a.imad(cell.select("x"), cell.select("y"), dxbc::uint_literal(32), cell.select("x"));
				a.imad(cell.select("x"), cell.select("z"), dxbc::uint_literal(768), cell.select("x"));
				a.ishl(cell.select("x"), cell.select("x"), dxbc::uint_literal(3));
				a.ld_structured(cell.select("y"), dxbc::uint_literal(PROBE_GRID_ELEMENT), dxbc::uint_literal(64), asm_::t(IW7_SLOT_REFLECTION_PROBES).select("xxxx")); // last word
			});
		}

		void emit_probe_sample(alys::shader::assembler& a, const instruction_t& instruction, const pixel_temps& temps) // octahedron to cube
		{
			const auto coord = asm_::r(temps.coord);
			const auto direction = asm_::r(temps.scratch);
			const auto value = asm_::r(temps.value);
			const auto sh = asm_::r(temps.next);

			a.mov(value.select("w"), instruction.operands[4]);
			a.mov(coord.select("xyzw"), instruction.operands[1]);
			a.round_ni(coord.select("w"), value.select("w"));
			a.exp(coord.select("w"), coord.select("w"));
			a.mul(coord.select("w"), coord.select("w"), asm_::l(4.0f / 256.0f)); // border
			a.add(coord.select("xy"), coord.select("xyxx"), coord.select("wwww").neg());
			a.mad(coord.select("w"), coord.select("w"), asm_::l(-2.0f), asm_::l(1.0f));
			a.div(coord.select("xy"), coord.select("xyxx"), coord.select("wwww"));
			a.mad(coord.select("xy"), coord.select("xyxx"), asm_::l(2.0f, 2.0f, 0.0f, 0.0f), asm_::l(-1.0f, -1.0f, 0.0f, 0.0f));

			a.add(direction.select("z"), coord.select("x").abs().neg(), asm_::l(1.0f));
			a.add(direction.select("z"), direction.select("z"), coord.select("y").abs().neg());
			a.ge(value.select("xy"), coord.select("xyxx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.movc(value.select("xy"), value.select("xyxx"), asm_::l(1.0f, 1.0f, 0.0f, 0.0f), asm_::l(-1.0f, -1.0f, 0.0f, 0.0f));
			a.add(sh.select("xy"), coord.select("yxyy").abs().neg(), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
			a.mul(value.select("xy"), value.select("xyxx"), sh.select("xyxx"));
			a.lt(direction.select("w"), direction.select("z"), asm_::l(0.0f));
			a.movc(direction.select("xy"), direction.select("wwww"), value.select("xyxx"), coord.select("xyxx"));
			a.dp3(direction.select("w"), direction.select("xyzx"), direction.select("xyzx"));
			a.rsq(direction.select("w"), direction.select("w"));
			a.mul(direction.select("xyz"), direction.select("xyzx"), direction.select("wwww"));
			a.mov(direction.select("w"), coord.select("z"));

			a.ftou(coord.select("x"), coord.select("z"));
			a.ld_structured(sh.select("xy"), coord.select("x"), dxbc::uint_literal(0), asm_::t(IW7_SLOT_REFLECTION_PROBE_LUMA).select("xyxx"));
			a.and_(sh.select("zw"), sh.select("xxxy"), dxbc::uint_literals(0, 0, 0xFFFF, 0xFFFF));
			a.ushr(sh.select("xy"), sh.select("yxyy"), dxbc::uint_literals(16, 16, 0, 0));
			a.f16tof32(sh.select("xyzw"), sh.select("xyzw"));
			a.mul(sh.select("w"), sh.select("w"), direction.select("z"));
			a.mad(sh.select("w"), sh.select("x").neg(), direction.select("x"), sh.select("w"));
			a.mad(sh.select("w"), sh.select("y").neg(), direction.select("y"), sh.select("w"));
			a.mul(sh.select("w"), sh.select("w"), asm_::l(0.325735f));
			a.mad(sh.select("w"), sh.select("z"), asm_::l(0.282095f), sh.select("w"));
			a.max(sh.select("w"), sh.select("w"), asm_::l(0.0001f));

			a.set_resource_dimension(asm_::texturecubearray);
			a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
			a.sample_l_indexable(value.select("xyz"), direction.select("xyzw"), asm_::t(code_slot(target::TEXTURE_SRC_CODE_REFLECTION_PROBE)).select("xyzw"),
				asm_::s(code_sampler(target::TEXTURE_SRC_CODE_REFLECTION_PROBE)), value.select("w"));
			a.div(value.select("xyz"), value.select("xyzx"), sh.select("wwww"));
			a.mov(value.select("w"), asm_::l(1.0f));
			a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.value));
		}

		void convert_reflection_probes(shader_stage& stage, const pixel_temps& temps, const pixel_options& options)
		{
			auto& instructions = stage.instructions();
			if (!collect_usage(instructions).textures.contains(IW8_TEXTURE_REFLECTION_PROBE_MASKS))
			{
				return;
			}

			if (!options.position_input)
			{
				throw std::runtime_error("reflection probes need the position");
			}

			add_probe_cell(stage, temps, *options.position_input);
			rewrite(instructions, [&](auto& a, const instruction_t& instruction)
			{
				const auto value = asm_::r(temps.value);
				const auto cell = asm_::r(temps.cell);
				if (is_structured_load(instruction, IW8_TEXTURE_REFLECTION_PROBE_Z_BINS))
				{
					a.mov(instruction.operands[0], dxbc::uint_literals(63, 63, 63, 63)); // all probes
					return true;
				}

				if (is_structured_load(instruction, IW8_TEXTURE_REFLECTION_PROBE_MASKS))
				{
					a.mov(value.select("x"), instruction.operands[1]);
					a.uge(value.select("y"), cell.select("y"), value.select("x"));
					a.ishl(value.select("x"), value.select("x"), dxbc::uint_literal(2));
					a.iadd(value.select("x"), value.select("x"), cell.select("x"));
					a.ld_raw(value.select("x"), value.select("x"), asm_::t(IW7_SLOT_REFLECTION_PROBE_MASKS).select("x"));
					a.and_(value.select("x"), value.select("x"), value.select("y"));
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				const auto volumes = is_structured_load(instruction, IW8_TEXTURE_REFLECTION_PROBE_VOLUMES);
				if (volumes || is_structured_load(instruction, IW8_TEXTURE_REFLECTION_PROBES))
				{
					emit_dwords(a, instruction, temps.value, [&](const std::uint32_t dword)
					{
						return std::optional<buffer_dword>({IW7_SLOT_REFLECTION_PROBES, volumes ? dword + 16 : dword < 16 ? dword : dword + 60});
					});

					a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], temps.value));
					return true;
				}

				if (dxbc::is_sample(instruction, IW8_TEXTURE_REFLECTION_PROBE_ARRAY))
				{
					emit_probe_sample(a, instruction, temps);
					return true;
				}

				return false;
			});
		}

		void add_lightmap(shader_stage& stage, const pixel_temps& temps, const std::uint32_t input)
		{
			stage.add_prologue([&](auto& a)
			{
				const auto coord = asm_::r(temps.coord);
				const auto direction = asm_::r(temps.direction);
				const auto sampler = asm_::s(code_sampler(target::TEXTURE_SRC_CODE_LINEAR_CLAMP));
				a.mul(coord.select("xy"), asm_::v(input).select("xyxx"), asm_::l(1.0f, 0.5f, 0.0f, 0.0f));
				a.add(coord.select("zw"), coord.select("xxxy"), asm_::l(0.0f, 0.0f, 0.0f, 0.5f));
				sample_level(a, asm_::texture2d, asm_::r(temps.ambient).select("xyz"), coord.select("xyxx"), asm_::t(IW7_SLOT_LIGHTMAP_SECONDARY).select("xyzw"), sampler, asm_::l(0.0f));
				sample_level(a, asm_::texture2d, asm_::r(temps.directional).select("xyz"), coord.select("zwzz"), asm_::t(IW7_SLOT_LIGHTMAP_SECONDARY).select("xyzw"), sampler, asm_::l(0.0f));
				sample_level(a, asm_::texture2d, direction.select("xy"), asm_::v(input).select("xyxx"), asm_::t(IW7_SLOT_LIGHTMAP_NORMAL).select("xyzw"), sampler, asm_::l(0.0f));

				const auto value = asm_::r(temps.value);
				a.mad(value.select("xy"), direction.select("xyxx"), asm_::l(2.0f, 2.0f, 0.0f, 0.0f), asm_::l(-1.0f, -1.0f, 0.0f, 0.0f));
				a.add(value.select("z"), value.select("y"), value.select("x"));
				a.add(value.select("w"), value.select("y").neg(), value.select("x"));
				a.mul(value.select("xy"), value.select("zwzz"), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
				a.add(value.select("z"), value.select("x").abs().neg(), asm_::l(1.0f));
				a.add(value.select("z"), value.select("z"), value.select("y").abs().neg());
				a.dp3(value.select("w"), value.select("xyzx"), value.select("xyzx"));
				a.rsq(value.select("w"), value.select("w"));
				a.mul(value.select("z"), value.select("z"), value.select("w"));
				a.max(value.select("z"), value.select("z"), asm_::l(0.001f));
				a.mul(asm_::r(temps.directional).select("xyz"), asm_::r(temps.directional).select("xyzx"), value.select("zzzz")); // the shader divides it
			});
		}

		bool is_scalar_scale(const instruction_t& instruction, const std::uint32_t light) // mul light, scale, light
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_MUL || !reads_temp(instruction, light, 0x7))
			{
				return false;
			}

			return std::ranges::any_of(instruction.operands | std::views::drop(1), [&](const operand_t& operand)
			{
				if (operand.type != D3D10_SB_OPERAND_TYPE_TEMP || operand.components.type != D3D10_SB_OPERAND_4_COMPONENT)
				{
					return false;
				}

				return std::popcount(dxbc::read_components(operand, instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV)) == 1;
			});
		}

		void require_input(shader_stage& stage, const std::string& name, const std::uint32_t index, const std::uint32_t input, const char* mask)
		{
			auto& instructions = stage.instructions();
			std::erase_if(instructions, [&](const instruction_t& instruction)
			{
				return dxbc::is_input_ps_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == input;
			});

			if (name == "SV_POSITION")
			{
				dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
				{
					return entry.name == "SV_POSITION";
				}, "SV_POSITION").rw_mask = 0xF;

				stage.declare([&](auto& a)
				{
					a.dcl_input_ps_siv(asm_::v(input).select(mask), asm_::position, asm_::linear_noperspective);
				});

				return;
			}

			stage.program.add_input(name, index, mask, input, alys::shader::NONE, alys::shader::format_float, mask);
			stage.declare([&](auto& a)
			{
				a.dcl_input_ps(asm_::v(input).select(mask), asm_::linear);
			});
		}

		void convert_light_volume(shader_stage& stage, const pixel_options& options)
		{
			auto tile = 0u;
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				const auto color = dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_VOLUME_COLOR) || dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_GRID_COLOR);
				if (!color && !dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_VOLUME_SH) && !dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_GRID_SH))
				{
					return false;
				}

				auto source = dxbc::as_temp(instruction.operands[2], options.probe_input + (color ? 0 : ++tile));
				source.type = D3D10_SB_OPERAND_TYPE_INPUT;
				a.mov(instruction.operands[0], source);
				return true;
			});

			if (tile != 0 && tile != options.probe_tiles)
			{
				throw std::runtime_error("light volume samples are not known");
			}

			for (auto i = 0u; tile && i <= tile; i++)
			{
				require_input(stage, "TEXCOORD", TEXCOORD_PROBE + i, options.probe_input + i, "xyzw");
			}
		}

		void convert_lightmap(shader_stage& stage, const pixel_temps& temps)
		{
			auto& instructions = stage.instructions();
			const auto color = std::ranges::find_if(instructions, [](const instruction_t& instruction) { return dxbc::is_sample(instruction, IW8_TEXTURE_LIGHTMAP_COLOR); });
			const auto ratio = std::ranges::find_if(instructions, [](const instruction_t& instruction) { return dxbc::is_sample(instruction, IW8_TEXTURE_LIGHTMAP_RATIO); });
			if (color == instructions.end())
			{
				return;
			}

			auto input = find_input(stage, "LMAPCOORDS", 0);
			input = input ? input : find_input(stage, "LMAP_COORDS", 0);
			if (!input || ratio == instructions.end())
			{
				throw std::runtime_error("lightmap has no coordinates");
			}

			const auto light = color->operands[0].indices[0].value.uint32;
			const auto channels = std::to_array(color->operands[2].components.names);
			auto found = 0u;
			for (auto i = std::max(color, ratio) - instructions.begin() + 1; i < static_cast<std::ptrdiff_t>(instructions.size()) && found < 2; i++)
			{
				if (is_scalar_scale(instructions[i], light))
				{
					const auto& first = instructions[i].operands[1];
					auto source = first.type == D3D10_SB_OPERAND_TYPE_TEMP && first.indices[0].value.uint32 == light
						&& std::popcount(dxbc::read_components(first, instructions[i].operands[0].components.mask, D3D10_SB_OPCODE_MOV)) == 3 ? first : instructions[i].operands[2];
					for (auto& name : source.components.names)
					{
						name = channels[name];
					}

					instructions[i] = assemble([&](auto& a)
					{
						a.mov(instructions[i].operands[0], dxbc::as_temp(source, found == 0 ? temps.ambient : temps.directional));
					}).front();

					found++;
				}
			}

			if (found != 2)
			{
				throw std::runtime_error("lightmap code is not known");
			}

			rewrite(instructions, [&](auto& a, const instruction_t& instruction)
			{
				if (dxbc::is_sample(instruction, IW8_TEXTURE_LIGHTMAP_DIRECTION))
				{
					a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.direction));
					return true;
				}

				if (is_structured_load(instruction, IW8_TEXTURE_LIGHTMAP_SURFACES))
				{
					a.mov(instruction.operands[0], asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
					return true;
				}

				return false;
			});

			add_lightmap(stage, temps, *input);
		}

		void convert_sun_visibility(shader_stage& stage, const pixel_temps& temps, const pixel_options& options)
		{
			auto lightmap_input = find_input(stage, "LMAPCOORDS", 0);
			lightmap_input = lightmap_input ? lightmap_input : find_input(stage, "LMAP_COORDS", 0);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (!dxbc::is_sample(instruction, IW8_TEXTURE_SUN_SHADOW_MASK))
				{
					return false;
				}

				const auto coord = asm_::r(temps.coord);
				const auto value = asm_::r(temps.value);
				const auto point = asm_::s(code_sampler(target::TEXTURE_SRC_CODE_POINT_CLAMP));
				a.mov(coord.select("xyzw"), instruction.operands[1]);
				sample_level(a, asm_::texture2d, value.select("x"), coord.select("xyxx"), asm_::t(code_slot(target::TEXTURE_SRC_CODE_SUN_VISIBILITY)).select("xyzw"), point, asm_::l(0.0f));
				sample_level(a, asm_::texture2d, value.select("y"), coord.select("xyxx"), asm_::t(code_slot(target::TEXTURE_SRC_CODE_SUN_TRANSMITTANCE)).select("yxzw"), point, asm_::l(0.0f));
				if (lightmap_input)
				{
					const auto penumbra = code_constant(target::CONST_SRC_CODE_STATIC_SUN_SHADOW_PENUMBRA).select("x");
					sample_level(a, asm_::texture2d, value.select("z"), asm_::v(*lightmap_input).select("xyxx"), asm_::t(IW7_SLOT_LIGHTMAP_PRIMARY).select("yzxw"),
						asm_::s(code_sampler(target::TEXTURE_SRC_CODE_LINEAR_CLAMP)), asm_::l(0.0f));
					a.mad(value.select("z"), value.select("z"), asm_::l(2.0f), asm_::l(-1.0f));
					a.add(value.select("z"), value.select("z"), penumbra);
					a.add(value.select("w"), penumbra, penumbra);
					a.div_sat(value.select("z"), value.select("z"), value.select("w"));
					a.mad(value.select("w"), value.select("z"), asm_::l(-2.0f), asm_::l(3.0f));
					a.mul(value.select("z"), value.select("z"), value.select("z"));
					a.mul(value.select("z"), value.select("z"), value.select("w"));
					a.lt(value.select("w"), value.select("x"), asm_::l(0.0f));
					a.min(value.select("z"), value.select("z"), value.select("x").abs());
					a.movc(value.select("x"), value.select("w"), value.select("x").abs(), value.select("z"));
				}
				else if (options.probe_tiles)
				{
					a.lt(value.select("w"), value.select("x"), asm_::l(0.0f));
					a.min(value.select("z"), asm_::v(options.probe_input).select("w"), value.select("x").abs());
					a.movc(value.select("x"), value.select("w"), value.select("x").abs(), value.select("z"));
				}
				else
				{
					a.lt(value.select("w"), value.select("x"), asm_::l(0.0f));
					a.movc(value.select("x"), value.select("w"), value.select("x").abs(), value.select("x")); // no baked visibility
				}

				a.mul(value.select("x"), value.select("x").abs(), value.select("y"));
				a.mov(value.select("yzw"), value.select("xxxx"));
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[2], temps.value));
				return true;
			});
		}

		constexpr std::array<engine_texture, 8> engine_textures
		{{
			{IW8_TEXTURE_AMBIENT_OCCLUSION, target::TEXTURE_SRC_CODE_SSAO},
			{IW8_TEXTURE_IES_LOOKUP, target::TEXTURE_SRC_CODE_IES_LOOKUP},
			{IW8_TEXTURE_GTSO_LUT, target::TEXTURE_SRC_CODE_GTSO_LUT},
			{IW8_TEXTURE_GGX_ENV_BRDF, target::TEXTURE_SRC_CODE_GGX_ENV_BRDF},
			{IW8_TEXTURE_VOLUMETRIC_SCATTER, target::TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER},
			{IW8_TEXTURE_VOLUMETRIC_EXTINCTION, target::TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION},
			{IW8_TEXTURE_CLOUD_SHADOW, target::TEXTURE_SRC_CODE_SUN_CLOUD},
			{IW8_TEXTURE_SUN_EXTINCTION, target::TEXTURE_SRC_CODE_SUN_EXTINCTION},
		}};

		std::uint32_t get_code_sampler(const std::uint32_t sampler)
		{
			switch (sampler)
			{
			case IW8_SAMPLER_POINT_CLAMP:
			case IW8_SAMPLER_POINT_MIP_LINEAR_CLAMP:
				return target::TEXTURE_SRC_CODE_POINT_CLAMP;
			case IW8_SAMPLER_BILINEAR_CLAMP:
				return target::TEXTURE_SRC_CODE_LINEAR_CLAMP;
			case IW8_SAMPLER_TRILINEAR_CLAMP:
			case IW8_SAMPLER_LINEAR_CLAMP:
				return target::TEXTURE_SRC_CODE_LINEAR_MIP_LINEAR_CLAMP;
			case IW8_SAMPLER_ANISO_CLAMP_WRAP:
			case IW8_SAMPLER_ANISO_WRAP:
			case IW8_SAMPLER_LINEAR_WRAP_CLAMP:
			case IW8_SAMPLER_LINEAR_WRAP:
				return target::TEXTURE_SRC_CODE_LINEAR_MIP_LINEAR_WRAP;
			case IW8_SAMPLER_COMPARISON:
				return target::TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY;
			default:
				throw std::runtime_error(utils::string::va("engine sampler s%u has no IW7 sampler", sampler));
			}
		}

		void declare_resources(shader_stage& stage)
		{
			auto& instructions = stage.instructions();
			instruction_list code = stage.prologue;
			code.insert(code.end(), instructions.begin(), instructions.end());
			const auto textures = collect_usage(code).textures;
			const auto declare = [&](const std::uint32_t slot, auto&& emit)
			{
				if (textures.contains(slot))
				{
					std::erase_if(instructions, [&](const instruction_t& instruction)
					{
						return is_declaration(instruction) && !instruction.operands.empty() && dxbc::is_resource(instruction.operands[0], slot);
					});

					stage.declare(emit);
				}
			};

			const auto declare_texture = [&](const std::uint32_t slot, const auto dimension)
			{
				declare(slot, [&](auto& a) { a.dcl_resource(asm_::t(slot), dimension, dxbc::float4_type); });
			};

			const auto declare_buffer = [&](const std::uint32_t slot, const std::uint32_t stride)
			{
				declare(slot, [&](auto& a) { a.dcl_resource_structured(asm_::t(slot), stride); });
			};

			declare_texture(IW7_SLOT_LIGHTMAP_PRIMARY, asm_::texture2d);
			declare_texture(IW7_SLOT_LIGHTMAP_SECONDARY, asm_::texture2d);
			declare_texture(IW7_SLOT_LIGHTMAP_NORMAL, asm_::texture2d);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_REFLECTION_PROBE), asm_::texturecubearray);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_SPOT_SHADOWMAP_ARRAY), asm_::texture2darray);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY), asm_::texture2darray);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_SUN_VISIBILITY), asm_::texture2d);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_SUN_TRANSMITTANCE), asm_::texture2d);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER), asm_::texture3d);
			declare_texture(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION), asm_::texture3d);
			declare_buffer(IW7_SLOT_LIGHTS, 88);
			declare_buffer(IW7_SLOT_SPOT_SHADOWS, 96);
			declare_buffer(IW7_SLOT_REFLECTION_PROBES, 128);
			declare_buffer(IW7_SLOT_REFLECTION_PROBE_LUMA, 32);
			declare(IW7_SLOT_REFLECTION_PROBE_MASKS, [&](auto& a) { a.dcl_resource_raw(asm_::t(IW7_SLOT_REFLECTION_PROBE_MASKS)); });
			for (const auto slot : {IW7_SLOT_LIGHT_TILES, IW7_SLOT_LIGHT_CLUSTERS, IW7_SLOT_LIGHT_Z_BINS})
			{
				declare(slot, [&](auto& a) { a.dcl_resource(asm_::t(slot), asm_::buffer, dxbc::uint4_type); });
			}
		}

		void emit_fog(alys::shader::assembler& a, const pixel_temps& temps, const std::uint32_t position_input, const std::uint32_t screen_input, const bool sky)
		{
			const auto color = asm_::r(temps.output);
			const auto view = asm_::r(temps.coord);
			const auto fog = asm_::r(temps.value);
			const auto amount = asm_::r(temps.scratch);
			const auto constant = [](const std::uint32_t source) { return code_constant(source); };

			a.dp3(view.select("w"), asm_::v(position_input).select("xyzx"), asm_::v(position_input).select("xyzx"));
			a.sqrt(view.select("w"), view.select("w"));
			a.div(view.select("xyz"), asm_::v(position_input).select("xyzx"), view.select("wwww"));
			a.dp3(fog.select("w"), constant(target::CONST_SRC_CODE_FOG_SUN_DIR).select("xyzx"), view.select("xyzx"));
			a.add(fog.select("w"), fog.select("w"), constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("y").neg());
			a.mul_sat(fog.select("w"), fog.select("w"), constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("z"));
			a.add(fog.select("xyz"), constant(target::CONST_SRC_CODE_FOG_COLOR).select("xyzx").neg(), constant(target::CONST_SRC_CODE_FOG_SUN_COLOR).select("xyzx"));
			a.mad(fog.select("xyz"), fog.select("wwww"), fog.select("xyzx"), constant(target::CONST_SRC_CODE_FOG_COLOR).select("xyzx"));
			if (sky)
			{
				const auto height = constant(target::CONST_SRC_CODE_FOG_HEIGHT);
				a.add(amount.select("y"), view.select("z").neg(), asm_::l(1.0f));
				a.mad(amount.select("y"), amount.select("y"), asm_::l(1.570796f), height.select("x").neg());
				a.mul_sat(amount.select("y"), amount.select("y"), height.select("y"));
				a.mul(amount.select("y"), amount.select("y"), height.select("z"));
				a.add(amount.select("x"), amount.select("y").neg(), asm_::l(1.0f));
			}
			else
			{
				a.mad(amount.select("xy"), view.select("wwww"), constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("wxww"), constant(target::CONST_SRC_CODE_FOG).select("wwww"));
				a.mul(amount.select("xy"), amount.select("xyxx"), asm_::l(1.442695f, 1.442695f, 0.0f, 0.0f));
				a.exp(amount.select("xy"), amount.select("xyxx"));
				a.max(amount.select("xy"), amount.select("xyxx"), constant(target::CONST_SRC_CODE_FOG).select("yyyy"));
				a.add(amount.select("y"), amount.select("x").neg(), amount.select("y"));
				a.mad_sat(amount.select("x"), fog.select("w"), amount.select("y"), amount.select("x"));
				a.add(amount.select("y"), amount.select("x").neg(), asm_::l(1.0f));
			}

			a.mul(fog.select("xyz"), fog.select("xyzx"), amount.select("yyyy"));
			a.mad(color.select("xyz"), color.select("xyzx"), amount.select("xxxx"), fog.select("xyzx"));

			const auto depth = asm_::r(temps.coord);
			const auto volume = constant(target::CONST_SRC_CODE_VOLUMETRIC_DEPTH);
			const auto sampler = asm_::s(code_sampler(target::TEXTURE_SRC_CODE_LINEAR_CLAMP));
			if (sky)
			{
				a.mad(depth.select("x"), constant(target::CONST_SRC_CODE_ZPLANES).select("z"), asm_::l(100000000.0f), asm_::l(-4.0f));
			}
			else
			{
				a.add(depth.select("x"), asm_::v(screen_input).select("w"), asm_::l(-4.0f));
			}

			a.add(depth.select("y"), depth.select("x"), volume.select("x").neg());
			a.add(depth.select("z"), depth.select("y"), volume.select("y").neg());
			a.add(depth.select("w"), depth.select("z"), volume.select("z").neg());
			a.mul_sat(depth.select("xyzw"), depth.select("xyzw"), constant(target::CONST_SRC_CODE_VOLUMETRIC_DEPTH_RCP).select("xyzw"));
			a.dp4(depth.select("z"), depth.select("xyzw"), asm_::l(0.25f, 0.25f, 0.25f, 0.25f));
			a.mul(depth.select("xy"), asm_::v(screen_input).select("xyxx"), constant(target::CONST_SRC_CODE_RENDER_TARGET_SIZE).select("zwzz"));
			sample_level(a, asm_::texture3d, amount.select("w"), depth.select("xyzx"), asm_::t(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION)).select("yzwx"), sampler, asm_::l(0.0f));
			sample_level(a, asm_::texture3d, fog.select("xyz"), depth.select("xyzx"), asm_::t(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER)).select("xyzw"), sampler, asm_::l(0.0f));
			a.mad(color.select("xyz"), color.select("xyzx"), amount.select("wwww"), fog.select("xyzx"));
		}

		bool reads_scene_fog(const instruction_list& instructions)
		{
			const auto usage = collect_usage(instructions);
			const auto rows = usage.rows.find(IW8_BUFFER_SCENE);
			return rows != usage.rows.end() && rows->second.contains(SCENE_ROW_FOG_DENSITY);
		}

		void append_fog(shader_stage& stage, const pixel_temps& temps, const std::uint32_t position_input, const bool sky)
		{
			const auto screen_input = find_input(stage, "SV_POSITION", 0);
			auto& instructions = stage.instructions();
			for (auto& instruction : instructions)
			{
				if (is_declaration(instruction) || instruction.operands.empty())
				{
					continue;
				}

				auto& dest = instruction.operands[0];
				if (dest.type == D3D10_SB_OPERAND_TYPE_OUTPUT && dest.indices[0].value.uint32 == 0)
				{
					dest = dxbc::as_temp(dest, temps.output);
				}
			}

			insert_before_return(stage, assemble([&](auto& a)
			{
				emit_fog(a, temps, position_input, *screen_input, sky);
				a.min(asm_::o(0).select("xyz"), asm_::r(temps.output).select("xyzx"), asm_::l(32255.0f, 32255.0f, 32255.0f, 0.0f));
				a.mov(asm_::o(0).select("w"), asm_::r(temps.output).select("w"));
			}));
		}

	}

	void bind_engine_textures(shader_stage& stage)
	{
		std::map<std::uint32_t, std::uint32_t> slots;
		for (const auto& texture : engine_textures)
		{
			slots.emplace(texture.slot, code_slot(texture.source));
		}

		auto& instructions = stage.instructions();
		relocate_slots(instructions, D3D10_SB_OPERAND_TYPE_RESOURCE, slots);
		for (auto& instruction : instructions)
		{
			for (auto i = std::size_t{2}; !is_declaration(instruction) && i + 1 < instruction.operands.size(); i++)
			{
				auto& resource = instruction.operands[i];
				auto& sampler = instruction.operands[i + 1];
				if (resource.type == D3D10_SB_OPERAND_TYPE_RESOURCE && sampler.type == D3D10_SB_OPERAND_TYPE_SAMPLER
					&& resource.indices[0].value.uint32 >= CODE_SLOT_BASE && sampler.indices[0].value.uint32 < MATERIAL_SAMPLER_BASE)
				{
					sampler.indices[0].value.uint32 = code_sampler(get_code_sampler(sampler.indices[0].value.uint32));
				}
			}
		}
	}

	std::uint32_t count_volume_tiles(shader_stage& stage)
	{
		return static_cast<std::uint32_t>(std::ranges::count_if(stage.instructions(), [](const instruction_t& instruction)
		{
			return dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_VOLUME_SH) || dxbc::is_sample(instruction, IW8_TEXTURE_LIGHT_GRID_SH);
		}));
	}

	void convert_pixel(shader_stage& stage, const pixel_options& options)
	{
		auto& instructions = stage.instructions();
		const auto first = add_temps(instructions, 9);
		const pixel_temps temps{first, first + 1, first + 2, first + 3, first + 4, first + 5, first + 6, first + 7, first + 8};

		if (options.output_transform)
		{
			const auto one = std::bit_cast<std::uint32_t>(1.0f);
			replace_constant(instructions, {IW8_BUFFER_PER_OBJECT, 0}, literal_row{*options.output_transform, one, one, 0});
		}

		replace_known_constants(stage);
		replace_constant(instructions, {IW8_BUFFER_WORLD_DRAW, 0}, literal_row{});
		remove_decal_volumes(instructions);
		fold_constants(instructions);
		remove_dead_code(instructions);

		bind_material_resources(stage);
		convert_scene_textures(stage, temps);
		convert_light_volume(stage, options);
		convert_lightmap(stage, temps);
		convert_lights(stage, temps);
		convert_spot_shadows(stage, temps);
		convert_reflection_probes(stage, temps, options);
		convert_sun_visibility(stage, temps, options);
		convert_sun_cascades(stage, temps);
		const auto fogged = reads_scene_fog(instructions);
		convert_scene_constants(stage, options.position_input);
		if (options.fogged && !fogged && options.position_input)
		{
			append_fog(stage, temps, *options.position_input, options.sky);
		}

		bind_engine_textures(stage);
		declare_resources(stage);
		if (options.position_input)
		{
			require_input(stage, "TEXCOORD", options.position_semantic, *options.position_input, "xyz");
			require_input(stage, "SV_POSITION", 0, *find_input(stage, "SV_POSITION", 0), "xyzw");
		}
	}

	void apply_decal_mask(shader_stage& stage)
	{
		const auto find_texture = [&](const std::uint32_t index)
		{
			const auto arg = std::ranges::find_if(stage.source_args, [&](const MaterialShaderArgument& entry) { return entry.type == MTL_ARG_MATERIAL_TEXTURE && entry.index == index; });
			if (arg == stage.source_args.end())
			{
				throw std::runtime_error(std::format("decal shader has no texture {}", index));
			}

			return static_cast<std::uint32_t>(arg->dest);
		};

		auto& instructions = stage.instructions();
		const auto opacity = find_texture(27);
		const auto mask = find_texture(59);
		const auto color = find_input(stage, "COLOR", 0);
		if (!color)
		{
			throw std::runtime_error("decal shader has no vertex color");
		}

		const auto temp = add_temps(instructions, 1);
		auto samples = 0u;
		rewrite(instructions, [&](auto& a, const instruction_t& instruction)
		{
			auto changed = instruction;
			for (auto i = 1u; i < changed.operands.size(); i++) // the vertex color rgb holds the mask coordinates
			{
				auto& operand = changed.operands[i];
				if (operand.type != D3D10_SB_OPERAND_TYPE_INPUT || operand.indices[0].value.uint32 != *color)
				{
					continue;
				}

				const auto read = read_components(operand, changed.operands[0].components.mask, changed.opcode.type);
				if (read & 8 && read & 7)
				{
					throw std::runtime_error("decal shader reads the vertex color and alpha together");
				}

				if (read & 7)
				{
					operand = asm_::l(1.0f, 1.0f, 1.0f, 1.0f);
				}
			}

			a(changed);
			if (dxbc::is_sample(instruction, opacity))
			{
				samples++;
				const auto& dest = instruction.operands[0];
				const auto& names = instruction.operands[2].components.names;
				auto sample = instruction;
				sample.operands[0] = asm_::r(temp).select("x").mask();
				sample.operands[1] = asm_::v(*color).select("xyxx").swz();
				sample.operands[2] = asm_::t(mask).select("xxxx").swz();
				a(sample);
				a.mul(asm_::r(temp).select("x"), asm_::r(temp).select("x"), asm_::r(temp).select("x")); // the engine applies the mask two times
				for (auto i = 0u; i < 4; i++)
				{
					if (dest.components.mask & 1u << i && names[i] == 0)
					{
						const auto value = asm_::r(dest.indices[0].value.uint32).select(alys::shader::component_x + i);
						a.mul(value, value, asm_::r(temp).select("x"));
					}
				}
			}

			return true;
		});

		if (samples != 1)
		{
			throw std::runtime_error(std::format("decal shader samples its opacity {} times", samples));
		}
	}

	void convert_alpha_test(shader_stage& stage)
	{
		replace_known_constants(stage);
		fold_constants(stage.instructions());
		remove_dead_code(stage.instructions());
		bind_material_resources(stage);
		convert_scene_constants(stage, {});
		bind_engine_textures(stage);
		declare_resources(stage);
	}
}
