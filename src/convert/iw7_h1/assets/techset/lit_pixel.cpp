#include <std_include.hpp>

#include "../../include.hpp"
#include "../map_data/spot_shadows.hpp"
#include "lit_pixel.hpp"
#include "sun_shadow.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		bool is_literal(const operand_t& operand, const std::uint32_t value)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && operand.immediate_values[0].uint32 == value;
		}

		bool is_load(const instruction_t& instruction, const std::uint32_t slot)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_LD && dxbc::is_resource(instruction.operands[2], slot);
		}

		bool has_load(const instruction_list& instructions, const std::uint32_t slot)
		{
			return std::ranges::any_of(instructions, [&](const instruction_t& instruction)
			{
				return is_load(instruction, slot);
			});
		}

		bool redirect_to_temp(operand_t& operand, const constant_row& constant, const std::uint32_t temp)
		{
			if (operand.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || operand.indices[0].value.uint32 != constant.buffer
				|| operand.indices[1].value.uint32 != constant.row)
			{
				return false;
			}

			const auto extensions = operand.extensions;
			const auto components = operand.components;
			operand = dxbc::as_temp(operand, temp);
			operand.extensions = extensions;
			operand.components = components;
			return true;
		}

		void redirect_to_temp(operand_t& operand, const constant_row& constant, const std::uint32_t temp, const std::uint8_t component)
		{
			if (redirect_to_temp(operand, constant, temp))
			{
				std::ranges::fill(operand.components.names, component);
			}
		}

		std::uint8_t read_component(const operand_t& operand, const std::uint8_t component)
		{
			const auto components = dxbc::read_components(operand, static_cast<std::uint8_t>(1u << component), D3D10_SB_OPCODE_MOV);
			return static_cast<std::uint8_t>(std::countr_zero(components));
		}

		bool is_plain_sample(const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE || instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE_B;
		}

		void emit_record_load(const lit_patch& patch, alys::shader::assembler& a, const std::uint32_t slot, const operand_t& record, const std::uint32_t row)
		{
			a.mov(asm_::r(patch.texel).select("yzw"), dxbc::uint_literals(0, row, 0, 0));
			a.mov(asm_::r(patch.texel).select("x"), record);
			a.ld_indexable(asm_::r(patch.value).select("xyzw"), asm_::r(patch.texel).select("xyzw"), asm_::t(slot).select("xyzw"));
		}

		instruction_list make_light_grid_prologue(const lit_patch& patch, const std::uint32_t grid_slot)
		{
			const auto origin = constant_operand(bind_material_constant(patch.stage, "lightGridOrigin"));
			const auto size = constant_operand(bind_material_constant(patch.stage, "lightGridSize"));
			const auto position = position_input(patch.stage);
			const auto cell = asm_::r(patch.cell);
			const auto texel = asm_::r(patch.texel);
			const auto value = asm_::r(patch.value);
			const auto range = asm_::r(patch.range);

			return assemble([&](auto& a)
			{
				a.add(cell.select("xyz"), position, constant_operand(patch.eye_offset).select("xyzx"));
				a.add(cell.select("xyz"), cell.select("xyzx"), origin.select("xyzx").neg());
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
				a.ld_indexable(value.select("xyzw"), texel.select("xyzw"), asm_::t(grid_slot).select("xyzw"));
				a.mad(value.select("xy"), value.select("xyxx"), asm_::l(255.0f, 255.0f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
				a.ftou(range.select("xy"), value.select("xyxx"));
				a.imad(range.select("z"), range.select("x"), dxbc::uint_literal(1u << 21), dxbc::uint_literal(31));
				a.imad(range.select("z"), range.select("y"), dxbc::uint_literal(32), range.select("z"));
				a.iadd(range.select("w"), range.select("y"), dxbc::uint_literal(1));
			});
		}

		void patch_mask_word_index(const lit_patch& patch, const std::size_t load, const constant_row& light_params)
		{
			auto& instructions = patch.instructions();
			const auto& address = instructions[load].operands[1];
			const auto temp = address.indices[0].value.uint32;
			const auto mask = static_cast<std::uint8_t>(1u << address.components.names[0]);

			for (auto i = load; i-- > 0;)
			{
				auto& instruction = instructions[i];
				if (!writes_temp(instruction, temp, mask))
				{
					continue;
				}

				if (instruction.opcode.type != D3D10_SB_OPCODE_IMAD || !reads_constant(instruction, light_params))
				{
					break;
				}

				const auto replacement = assemble([&](auto& a)
				{
					a.mov(instruction.operands[0], instruction.operands[3]);
				});

				instruction = replacement.front();
				return;
			}

			throw std::runtime_error("light mask word index is not found");
		}

		void patch_light_grid(const lit_patch& patch)
		{
			const auto tiled = has_load(patch.instructions(), SLOT_LIGHT_TILE_MASK);
			if (!tiled && !has_load(patch.instructions(), SLOT_LIGHT_CLUSTER_MASK))
			{
				return;
			}

			const auto grid_slot = tiled ? SLOT_LIGHT_TILE_MASK : SLOT_LIGHT_CLUSTER_MASK;
			const auto light_params = find_code_constant(patch.stage, CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS);
			if (!light_params)
			{
				throw std::runtime_error("light loop has no light parameters");
			}

			for (auto i = 0u; i < patch.instructions().size(); i++)
			{
				if (is_load(patch.instructions()[i], grid_slot))
				{
					patch_mask_word_index(patch, i, *light_params);
				}
			}

			const auto cell = asm_::r(patch.cell);
			const auto texel = asm_::r(patch.texel);
			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (is_load(instruction, SLOT_LIGHT_Z_BINS))
				{
					a.mov(instruction.operands[0], asm_::r(patch.range).select("zzzz"));
					return true;
				}

				if (!is_load(instruction, grid_slot))
				{
					return false;
				}

				a.iadd(texel.select("x"), cell.select("x"), instruction.operands[1]);
				a.iadd(texel.select("x"), texel.select("x"), dxbc::uint_literal(1));
				a.mov(texel.select("yz"), cell.select("xyzx"));
				a.mov(texel.select("w"), dxbc::uint_literal(0));
				a.ld_indexable(asm_::r(patch.value).select("xyzw"), texel.select("xyzw"), asm_::t(grid_slot).select("xyzw"));
				emit_bytes_to_dword(a, patch.value);
				a.mov(instruction.operands[0], asm_::r(patch.value).select("xxxx"));
				return true;
			});

			if (tiled)
			{
				replace_constant(patch.instructions(), *light_params, {0x100, 0, 0, 0});
			}
			else
			{
				for (auto& instruction : patch.instructions())
				{
					for (auto& operand : instruction.operands)
					{
						redirect_to_temp(operand, *light_params, patch.range, 3);
					}
				}
			}

			declare_texture(patch.stage, grid_slot, asm_::texture3d);
			bind_material_texture(patch.stage, grid_slot, "lightGrid");
			insert_prologue(patch.stage, make_light_grid_prologue(patch, grid_slot));
		}

		void patch_light_records(const lit_patch& patch)
		{
			if (!patch.declares(SLOT_LIGHTS))
			{
				return;
			}

			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, SLOT_LIGHTS))
				{
					return false;
				}

				const auto value = asm_::r(patch.value);
				const auto offset = literal_offset(instruction.operands[2]);
				emit_record_load(patch, a, SLOT_LIGHTS, instruction.operands[1], offset / 4);
				if (offset == offsetof(map_data::light_record, position))
				{
					a.add(value.select("xyz"), value.select("xyzx"), constant_operand(patch.eye_offset).select("xyzx").neg());
				}
				else if (offset < offsetof(map_data::light_record, position) + 12 && offset + 16 > offsetof(map_data::light_record, position))
				{
					const auto read = dxbc::read_components(instruction.operands[3], instruction.operands[0].components.mask, instruction.opcode.type);
					if (offset > offsetof(map_data::light_record, position) || std::bit_width(read) * 4u + offset > offsetof(map_data::light_record, position))
					{
						throw std::runtime_error(utils::string::va("light load at offset %u reads the position", offset));
					}
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], patch.value));
				return true;
			});

			declare_texture(patch.stage, SLOT_LIGHTS, asm_::texture2d);
			bind_material_texture(patch.stage, SLOT_LIGHTS, "lightRecords");
		}

		void patch_shadow_records(const lit_patch& patch)
		{
			if (!patch.declares(SLOT_SPOT_SHADOWS))
			{
				return;
			}

			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, SLOT_SPOT_SHADOWS))
				{
					return false;
				}

				const auto value = asm_::r(patch.value);
				const auto scratch = asm_::r(patch.scratch);
				const auto offset = literal_offset(instruction.operands[2]);
				if (offset % 16)
				{
					throw std::runtime_error(utils::string::va("shadow load at offset %u", offset));
				}

				emit_record_load(patch, a, SLOT_SPOT_SHADOWS, instruction.operands[1], offset / 4);
				if (offset >= offsetof(map_data::shadow_record, rows))
				{
					a.dp3(scratch.select("x"), value.select("xyzx"), constant_operand(patch.eye_offset).select("xyzx"));
					a.add(value.select("w"), value.select("w"), scratch.select("x"));
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], patch.value));
				return true;
			});

			declare_texture(patch.stage, SLOT_SPOT_SHADOWS, asm_::texture2d);
			bind_material_texture(patch.stage, SLOT_SPOT_SHADOWS, "shadowRecords");
		}

		void patch_probe_grid(const lit_patch& patch)
		{
			if (!patch.declares(SLOT_REFLECTION_PROBE_MASK))
			{
				return;
			}

			const auto texel = asm_::r(patch.texel);
			const auto value = asm_::r(patch.value);
			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_RAW || !dxbc::is_resource(instruction.operands[2], SLOT_REFLECTION_PROBE_MASK))
				{
					return false;
				}

				a.ushr(texel.select("x"), instruction.operands[1], dxbc::uint_literal(2));
				a.ushr(texel.select("y"), texel.select("x"), dxbc::uint_literal(8));
				a.and_(texel.select("x"), texel.select("x"), dxbc::uint_literal(255));
				a.mov(texel.select("zw"), dxbc::uint_literals(0, 0, 0, 0));
				a.ld_indexable(value.select("xyzw"), texel.select("xyzw"), asm_::t(SLOT_REFLECTION_PROBE_MASK).select("xyzw"));
				emit_bytes_to_dword(a, patch.value);
				a.ishr(asm_::r(patch.probe_base).select("x"), value.select("x"), dxbc::uint_literal(16));
				a.and_(value.select("x"), value.select("x"), dxbc::uint_literal(0xFFFF));
				a.mov(instruction.operands[0], value.select("xxxx"));
				return true;
			});

			insert_prologue(patch.stage, assemble([&](auto& a)
			{
				a.mov(asm_::r(patch.probe_base).select("x"), dxbc::uint_literal(0));
			}));

			declare_texture(patch.stage, SLOT_REFLECTION_PROBE_MASK, asm_::texture2d);
			bind_material_texture(patch.stage, SLOT_REFLECTION_PROBE_MASK, "probeGrid");
		}

		void patch_probe_records(const lit_patch& patch)
		{
			if (!patch.declares(SLOT_REFLECTION_PROBES))
			{
				return;
			}

			const auto value = asm_::r(patch.value);
			const auto scratch = asm_::r(patch.scratch);
			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, SLOT_REFLECTION_PROBES))
				{
					return false;
				}

				const auto offset = literal_offset(instruction.operands[2]);
				if (offset % 16)
				{
					throw std::runtime_error(utils::string::va("reflection probe load at offset %u", offset));
				}

				if (is_literal(instruction.operands[1], 64))
				{
					emit_record_load(patch, a, SLOT_REFLECTION_PROBES, instruction.operands[1], offset / 16);
					if (offset == 64)
					{
						a.and_(value.select("x"), value.select("x"), dxbc::uint_literal(0x007FFFFF));
					}
				}
				else
				{
					a.iadd(scratch.select("x"), instruction.operands[1], asm_::r(patch.probe_base).select("x"));
					emit_record_load(patch, a, SLOT_REFLECTION_PROBES, scratch.select("x").scalar(), offset / 16);
					if (offset == 0)
					{
						a.eq(scratch.select("x"), value.select("x"), asm_::l(3.0e38f));
						a.movc(value.select("x"), scratch.select("x"), dxbc::uint_literal(0xFFFFFFFF), value.select("x"));
						a.and_(value.select("w"), value.select("w"), dxbc::uint_literal(0x007FFFFF));
					}
				}

				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], patch.value));
				return true;
			});

			declare_texture(patch.stage, SLOT_REFLECTION_PROBES, asm_::texture2d);
			bind_material_texture(patch.stage, SLOT_REFLECTION_PROBES, "probeRecords");
		}

		void patch_probe_luma(const lit_patch& patch)
		{
			if (!patch.declares(SLOT_REFLECTION_PROBE_LUMA))
			{
				return;
			}

			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (!is_structured_load(instruction, SLOT_REFLECTION_PROBE_LUMA))
				{
					return false;
				}

				if (literal_offset(instruction.operands[2]) != 0)
				{
					throw std::runtime_error("reflection probe luma load has an offset");
				}

				emit_record_load(patch, a, SLOT_REFLECTION_PROBE_LUMA, instruction.operands[1], 0);
				emit_halves_to_dwords(a, patch.value);
				a.mov(instruction.operands[0], dxbc::as_temp(instruction.operands[3], patch.value));
				return true;
			});

			declare_texture(patch.stage, SLOT_REFLECTION_PROBE_LUMA, asm_::texture2d);
			bind_material_texture(patch.stage, SLOT_REFLECTION_PROBE_LUMA, "probeLuma");
		}

		void emit_octahedral_coordinate(alys::shader::assembler& a, const std::uint32_t direction, const std::uint32_t scratch)
		{
			const auto coordinate = asm_::r(direction);
			const auto temp = asm_::r(scratch);
			a.dp3(temp.select("x"), coordinate.select("xyzx").abs(), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			a.div(coordinate.select("xyz"), coordinate.select("xyzx"), temp.select("xxxx"));
			a.add(temp.select("xy"), coordinate.select("yxyy").abs().neg(), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
			a.ge(temp.select("zw"), coordinate.select("xxxy"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.movc(temp.select("zw"), temp.select("zzzw"), asm_::l(0.0f, 0.0f, 1.0f, 1.0f), asm_::l(0.0f, 0.0f, -1.0f, -1.0f));
			a.mul(temp.select("xy"), temp.select("xyxx"), temp.select("zwzz"));
			a.ge(temp.select("z"), coordinate.select("z"), asm_::l(0.0f));
			a.movc(coordinate.select("xy"), temp.select("zzzz"), coordinate.select("xyxx"), temp.select("xyxx"));
			a.mad(coordinate.select("xy"), coordinate.select("xyxx"), asm_::l(0.4375f, 0.4375f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
			a.mov(coordinate.select("z"), coordinate.select("w"));
		}

		void patch_probe_images(const lit_patch& patch)
		{
			const auto slot = find_code_texture(patch.stage, TEXTURE_SRC_CODE_REFLECTION_PROBE);
			if (!slot)
			{
				return;
			}

			const auto coordinate = asm_::r(patch.value);
			patch.rewrite([&](auto& a, const instruction_t& instruction)
			{
				if (!reads_resource(instruction, *slot))
				{
					return false;
				}

				if (instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE_L)
				{
					throw std::runtime_error(utils::string::va("reflection probe image read by opcode %u", instruction.opcode.type));
				}

				a.mov(coordinate.select("xyzw"), instruction.operands[1]);
				emit_octahedral_coordinate(a, patch.value, patch.scratch);
				a.sample_l_indexable(instruction.operands[0], coordinate.select("xyzx"), instruction.operands[2], instruction.operands[3], instruction.operands[4]);
				return true;
			});

			remove_source_arg(patch.stage, MTL_ARG_CODE_TEXTURE, *slot);
			declare_texture(patch.stage, *slot, asm_::texture2darray);
			bind_material_texture(patch.stage, *slot, "probeMaps");

			if (const auto sampler = find_code_sampler(patch.stage, TEXTURE_SRC_CODE_REFLECTION_PROBE))
			{
				remove_source_arg(patch.stage, MTL_ARG_CODE_SAMPLER, *sampler);
				bind_material_sampler(patch.stage, *sampler, "probeMaps");
			}
		}

		void patch_lookup_images(const lit_patch& patch)
		{
			struct lookup_image
			{
				std::int32_t source;
				const char* name;
				std::uint32_t dimension;
			};

			const auto lookups = std::to_array<lookup_image>(
			{
				{TEXTURE_SRC_CODE_SPOT_SHADOWMAP_ARRAY, "shadowMaps", asm_::texture2darray},
				{TEXTURE_SRC_CODE_IES_LOOKUP, "iesLookup", asm_::texture2d},
				{TEXTURE_SRC_CODE_GTSO_LUT, "gtsoLut", asm_::texture3d},
				{TEXTURE_SRC_CODE_GGX_ENV_BRDF, "ggxEnvBrdf", asm_::texture2d},
				{TEXTURE_SRC_CODE_DEFAULT_THIN_FILM_LUT, "thinFilmLut", asm_::texture2d},
			});

			for (const auto& lookup : lookups)
			{
				const auto slot = find_code_texture(patch.stage, lookup.source);
				if (!slot)
				{
					continue;
				}

				remove_source_arg(patch.stage, MTL_ARG_CODE_TEXTURE, *slot);
				if (lookup.source == TEXTURE_SRC_CODE_IES_LOOKUP)
				{
					patch.rewrite([&](auto& a, const instruction_t& instruction)
					{
						if (!reads_resource(instruction, *slot))
						{
							return false;
						}

						const auto coordinate = asm_::r(patch.scratch);
						a.mov(coordinate.select("xy"), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
						a.mov(coordinate.select("x"), instruction.operands[1]);
						a.sample_l_indexable(instruction.operands[0], coordinate.select("xyxx"), instruction.operands[2], instruction.operands[3], asm_::l(0.0f));
						return true;
					});
				}

				declare_texture(patch.stage, *slot, lookup.dimension);
				bind_material_texture(patch.stage, *slot, lookup.name);
			}
		}

		void patch_dust_images(const lit_patch& patch)
		{
			const auto images = std::to_array<std::pair<std::int32_t, const char*>>(
			{
				{TEXTURE_SRC_CODE_DUST_COLOR, "dustColorMap"},
				{TEXTURE_SRC_CODE_DUST_NORMAL, "dustNormalMap"},
			});

			for (const auto& [source, name] : images)
			{
				const auto slot = find_code_texture(patch.stage, source);
				if (!slot)
				{
					continue;
				}

				const auto sampler = find_free_sampler(patch.stage);
				declare_sampler(patch.stage, sampler, asm_::mode_default);
				bind_material_sampler(patch.stage, sampler, name);
				remove_source_arg(patch.stage, MTL_ARG_CODE_TEXTURE, *slot);
				bind_material_texture(patch.stage, *slot, name);
				for (auto& instruction : patch.instructions())
				{
					if (dxbc::is_sample(instruction, *slot))
					{
						instruction.operands[3] = asm_::s(sampler);
					}
				}
			}
		}

		void patch_screen_images(const lit_patch& patch)
		{
			const auto images = std::to_array<std::pair<std::int32_t, float>>(
			{
				{TEXTURE_SRC_CODE_SSAO, 1.0f},
				{TEXTURE_SRC_CODE_SUN_TRANSMITTANCE, 1.0f},
				{TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION, 1.0f},
				{TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER, 0.0f},
			});

			for (const auto& [source, value] : images)
			{
				const auto slot = find_code_texture(patch.stage, source);
				if (!slot)
				{
					continue;
				}

				remove_source_arg(patch.stage, MTL_ARG_CODE_TEXTURE, *slot);
				patch.rewrite([&](auto& a, const instruction_t& instruction)
				{
					if (!reads_resource(instruction, *slot))
					{
						return false;
					}

					a.mov(instruction.operands[0], asm_::l(value, value, value, value));
					return true;
				});
			}
		}

		void patch_lightmap_normal(const lit_patch& patch)
		{
			for (auto& instruction : patch.instructions())
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (!dxbc::is_resource(operand, SLOT_LIGHTMAP_NORMAL))
					{
						continue;
					}

					operand.indices[0].value.uint32 = SLOT_LIGHTMAP_PRIMARY;
					for (auto& name : operand.components.names)
					{
						name = name < 2 ? name + 1 : name;
					}
				}
			}
		}

		std::optional<std::size_t> find_sun_block(const instruction_list& instructions, const constant_row& sun_direction)
		{
			for (auto i = 1u; i < instructions.size(); i++)
			{
				if (instructions[i].opcode.type == D3D10_SB_OPCODE_IF && instructions[i - 1].opcode.type == D3D10_SB_OPCODE_NE
					&& reads_constant(instructions[i - 1], sun_direction))
				{
					return i;
				}
			}

			return {};
		}

		std::optional<std::size_t> find_child_block(const instruction_list& instructions, const std::size_t begin, const std::uint32_t texture)
		{
			const auto end = find_block_end(instructions, begin);
			for (auto i = begin + 1; i < end; i++)
			{
				if (instructions[i].opcode.type != D3D10_SB_OPCODE_IF && instructions[i].opcode.type != D3D10_SB_OPCODE_LOOP)
				{
					continue;
				}

				const auto child_end = find_block_end(instructions, i);
				const auto reads = std::any_of(instructions.begin() + i, instructions.begin() + child_end, [&](const instruction_t& instruction)
				{
					return reads_resource(instruction, texture);
				});

				if (reads)
				{
					return i;
				}

				i = child_end;
			}

			return {};
		}

		instruction_list make_sun_blend(const operand_t& visibility, const std::uint32_t shadow, const std::uint32_t scratch)
		{
			auto source = visibility;
			source.components.selection_mode = D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE;
			source.components.names[0] = static_cast<std::uint8_t>(std::countr_zero(visibility.components.mask));
			source.components.mask = 0;

			return assemble([&](auto& a)
			{
				a.add(asm_::r(scratch).select("x"), asm_::r(shadow).select("x"), dxbc::negate(source));
				a.mad(visibility, asm_::r(shadow).select("y"), asm_::r(scratch).select("x"), source);
			});
		}

		void check_scalar_destination(const instruction_t& instruction)
		{
			if (instruction.operands.empty() || !dxbc::is_destination(instruction.operands[0]) || std::popcount(instruction.operands[0].components.mask) != 1)
			{
				throw std::runtime_error("sun visibility is not one component");
			}
		}

		void patch_screen_space_sun(const lit_patch& patch, const std::uint32_t slot)
		{
			auto& instructions = patch.instructions();
			const auto sample = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
			{
				return reads_resource(instruction, slot);
			});

			if (sample == instructions.end())
			{
				return;
			}

			check_scalar_destination(*sample);
			const auto mask_value = sample->operands[0];
			const auto select = std::find_if(sample, instructions.end(), [&](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_MOVC
					&& reads_temp(instruction, mask_value.indices[0].value.uint32, mask_value.components.mask);
			});

			if (select == instructions.end())
			{
				throw std::runtime_error("sun visibility has no select");
			}

			check_scalar_destination(*select);
			const auto shadow = add_temps(patch.stage, 1);
			const auto blend = make_sun_blend(select->operands[0], shadow, patch.scratch);
			instructions.insert(select + 1, blend.begin(), blend.end());

			auto code = add_sun_shadow(patch.stage, shadow);
			const auto lit = assemble([&](auto& a)
			{
				a.mov(mask_value, asm_::l(1.0f, 1.0f, 1.0f, 1.0f));
			});
			code.insert(code.end(), lit.begin(), lit.end());

			const auto position = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
			{
				return reads_resource(instruction, slot);
			}) - instructions.begin();
			replace_range(instructions, position, position + 1, code);
		}

		void patch_cascaded_sun(const lit_patch& patch, const std::uint32_t slot, const constant_row& sun_direction)
		{
			auto& instructions = patch.instructions();
			const auto sun_block = find_sun_block(instructions, sun_direction);
			const auto shadow_block = sun_block ? find_child_block(instructions, *sun_block, slot) : std::nullopt;
			if (!shadow_block)
			{
				throw std::runtime_error("sun shadow block is not found");
			}

			const auto end = find_block_end(instructions, *shadow_block);
			auto last = find_block_else(instructions, *shadow_block, end).value_or(end) - 1;
			while (instructions[last].opcode.type == D3D10_SB_OPCODE_ENDIF)
			{
				last--;
			}

			check_scalar_destination(instructions[last]);
			const auto visibility = instructions[last].operands[0];
			auto code = get_else_code(instructions, *shadow_block, end);
			replace_range(instructions, *shadow_block, end + 1, {});

			const auto shadow = add_temps(patch.stage, 1);
			const auto cascades = add_sun_shadow(patch.stage, shadow);
			const auto blend = make_sun_blend(visibility, shadow, patch.scratch);
			code.insert(code.end(), cascades.begin(), cascades.end());
			code.insert(code.end(), blend.begin(), blend.end());

			const auto position = find_sun_block(instructions, sun_direction);
			const auto offset = *shadow_block - *sun_block;
			instructions.insert(instructions.begin() + *position + offset, code.begin(), code.end());

			if (const auto extinction = find_code_texture(patch.stage, TEXTURE_SRC_CODE_SUN_EXTINCTION))
			{
				if (const auto block = find_child_block(instructions, *position, *extinction))
				{
					const auto block_end = find_block_end(instructions, *block);
					replace_range(instructions, *block, block_end + 1, get_else_code(instructions, *block, block_end));
				}
			}
		}

		void patch_sun(const lit_patch& patch)
		{
			const auto direction = find_code_constant(patch.stage, CONST_SRC_CODE_SUN_LIGHT_DIR);
			if (const auto slot = find_code_texture(patch.stage, TEXTURE_SRC_CODE_SUN_VISIBILITY))
			{
				patch_screen_space_sun(patch, *slot);
			}
			else if (const auto cascades = find_code_texture(patch.stage, TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY); cascades && direction)
			{
				patch_cascaded_sun(patch, *cascades, *direction);
			}

			if (direction)
			{
				replace_constant(patch.instructions(), *direction, bind_material_constant(patch.stage, "sunLightDir"));
			}

			if (const auto color = find_code_constant(patch.stage, CONST_SRC_CODE_SUN_LIGHT_COLOR_AND_UV))
			{
				replace_constant(patch.instructions(), *color, bind_material_constant(patch.stage, "sunLightColor"));
			}
		}
	}

	void patch_lit_pixel(shader_stage& stage, const bool lightmapped)
	{
		dxbc::check_single_return(stage.program.get_instructions(), "lit pixel shader");
		const auto first_temp = add_temps(stage, 6);
		const auto eye_offset = find_code_constant(stage, CONST_SRC_CODE_EYEOFFSET);
		const lit_patch patch
		{
			.stage = stage,
			.eye_offset = eye_offset ? *eye_offset : bind_code_constant(stage, ARG_GROUP_STABLE, target::CONST_SRC_CODE_EYEOFFSET),
			.cell = first_temp,
			.range = first_temp + 1,
			.probe_base = first_temp + 2,
			.texel = first_temp + 3,
			.value = first_temp + 4,
			.scratch = first_temp + 5,
		};

		if (lightmapped)
		{
			patch_lightmap_normal(patch);
		}

		patch_sun(patch);
		patch_screen_images(patch);
		patch_light_grid(patch);
		patch_light_records(patch);
		patch_shadow_records(patch);
		patch_probe_grid(patch);
		patch_probe_records(patch);
		patch_probe_luma(patch);
		patch_probe_images(patch);
		patch_lookup_images(patch);
		patch_dust_images(patch);
	}

	void patch_exposure(shader_stage& stage)
	{
		const auto parms = find_code_constant(stage, CONST_SRC_CODE_TONEMAP_PARMS);
		if (!parms)
		{
			return;
		}

		const auto temp = add_temps(stage, 1);
		for (auto& instruction : stage.program.get_instructions())
		{
			for (auto& operand : instruction.operands)
			{
				redirect_to_temp(operand, *parms, temp);
			}
		}

		const auto compensation = constant_operand(bind_material_constant(stage, "exposureCompensation"));
		insert_prologue(stage, assemble([&](auto& a)
		{
			const auto value = asm_::r(temp);
			const auto exposure = asm_::cb(4, 3);
			a.div(value.select("x"), asm_::l(1.0f), exposure.select("x"));
			a.mad(value.select("y"), exposure.select("w"), asm_::l(1000.0f), asm_::l(0.000061f));
			a.log(value.select("y"), value.select("y"));
			a.add(value.select("y"), value.select("y"), asm_::l(2.84f));
			a.max(value.select("y"), value.select("y"), asm_::l(1.0f));
			a.mov(value.select("zw"), compensation.select("xxxy"));
		}));
	}

	void remove_extra_targets(shader_stage& stage)
	{
		std::set<std::uint32_t> removed;
		std::erase_if(stage.program.get_signatures()[alys::shader::chunk_osgn], [&](const dxbc::signature_element& element)
		{
			const auto extra = element.name == "SV_TARGET" && element.semantic_index > 0;
			if (extra)
			{
				removed.insert(element.register_);
			}

			return extra;
		});

		std::erase_if(stage.program.get_instructions(), [&](const instruction_t& instruction)
		{
			return !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT
				&& removed.contains(instruction.operands[0].indices[0].value.uint32);
		});
	}

	std::optional<alpha_test> find_alpha_test(shader_stage& stage)
	{
		const auto& instructions = stage.program.get_instructions();
		const auto discard = std::ranges::find_if(instructions, [](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DISCARD;
		});

		if (discard == instructions.end())
		{
			return {};
		}

		const auto find_writer = [&](auto from, const operand_t& operand, const std::uint8_t component)
		{
			while (from != instructions.begin())
			{
				if (writes_temp(*--from, operand.indices[0].value.uint32, static_cast<std::uint8_t>(1u << component)))
				{
					return from;
				}
			}

			throw std::runtime_error("alpha test value has no writer");
		};

		const auto condition = read_component(discard->operands[0], 0);
		const auto compare = find_writer(discard, discard->operands[0], condition);
		if (compare->opcode.type != D3D10_SB_OPCODE_LT || compare->operands[2].type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
		{
			throw std::runtime_error("alpha test has no threshold");
		}

		auto component = read_component(compare->operands[1], condition);
		auto sample = find_writer(compare, compare->operands[1], component);
		const auto vertex_alpha = sample->opcode.type == D3D10_SB_OPCODE_MUL;
		if (vertex_alpha)
		{
			const auto& factor = sample->operands[2];
			if (factor.type != D3D10_SB_OPERAND_TYPE_INPUT || factor.indices[0].value.uint32 != find_input(stage, "COLOR", 0) || read_component(factor, component) != 3)
			{
				throw std::runtime_error("alpha test has an unknown factor");
			}

			const auto& value = sample->operands[1];
			component = read_component(value, component);
			sample = find_writer(sample, value, component);
		}

		if (!is_plain_sample(*sample))
		{
			throw std::runtime_error("alpha test does not read an image");
		}

		const auto slot = sample->operands[2].indices[0].value.uint32;
		const auto texture = std::ranges::find_if(stage.source_args, [&](const source_arg& source)
		{
			return source.arg.type == MTL_ARG_MATERIAL_TEXTURE && source.arg.dest == slot;
		});

		if (texture == stage.source_args.end())
		{
			throw std::runtime_error("alpha test image is no material image");
		}

		return alpha_test
		{
			.texture = texture->arg.u.nameHash,
			.component = read_component(sample->operands[2], component),
			.threshold = compare->operands[2].immediate_values[0].uint32,
			.vertex_alpha = vertex_alpha,
		};
	}

	void add_alpha_test(shader_stage& stage, const alpha_test& test)
	{
		const auto color_slot = find_material_texture(stage, 0xA0AB1041);
		if (!color_slot)
		{
			throw std::runtime_error("alpha tested shader has no color image");
		}

		auto texture_slot = find_material_texture(stage, test.texture);
		if (!texture_slot)
		{
			texture_slot = find_free_texture(stage);
			declare_texture(stage, *texture_slot, asm_::texture2d);
			MaterialShaderArgument arg{};
			arg.type = MTL_ARG_MATERIAL_TEXTURE;
			arg.dest = static_cast<std::uint16_t>(*texture_slot);
			arg.u.nameHash = test.texture;
			stage.source_args.emplace_back(ARG_GROUP_STABLE, arg);
		}

		const auto temp = add_temps(stage, 1);
		const auto vertex_color = test.vertex_alpha ? read_pixel_input(stage, "COLOR", 0, 0x8) : 0u;
		auto& instructions = stage.program.get_instructions();
		const auto color = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
		{
			return is_plain_sample(instruction) && dxbc::is_resource(instruction.operands[2], *color_slot);
		});

		if (color == instructions.end())
		{
			throw std::runtime_error("alpha tested shader does not sample the color image");
		}

		const auto code = assemble([&](auto& a)
		{
			const auto value = asm_::r(temp);
			a.sample_indexable(value.select("xyzw"), color->operands[1], asm_::t(*texture_slot).select("xyzw"), color->operands[3]);
			a.mov(value.select("x"), value.select(std::string(1, "xyzw"[test.component])));
			if (test.vertex_alpha)
			{
				a.mul(value.select("x"), value.select("x"), asm_::v(vertex_color).select("w"));
			}

			a.lt(value.select("x"), value.select("x"), dxbc::uint_literal(test.threshold));
			a.discard_nz(value.select("x"));
		});

		instructions.insert(color, code.begin(), code.end());
	}
}
