#include <std_include.hpp>

#include "../../include.hpp"
#include "pixel.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	namespace
	{
		namespace target = zonetool::iw8;

		bool is_load(const instruction_t& instruction, const std::uint32_t slot)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_LD && dxbc::is_resource(instruction.operands[2], slot);
		}

		operand_t as_result(const operand_t& resource, const std::uint32_t temp) // keeps the resource swizzle
		{
			return dxbc::as_temp(resource, temp);
		}

		std::uint32_t get_iw8_sampler(const std::uint32_t source)
		{
			switch (source)
			{
			case TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY:
				return IW8_SAMPLER_COMPARISON;
			case TEXTURE_SRC_CODE_POINT_CLAMP:
				return IW8_SAMPLER_POINT_CLAMP;
			case TEXTURE_SRC_CODE_LINEAR_CLAMP:
				return IW8_SAMPLER_BILINEAR_CLAMP;
			case TEXTURE_SRC_CODE_LINEAR_MIP_LINEAR_WRAP:
				return IW8_SAMPLER_LINEAR_WRAP;
			case TEXTURE_SRC_CODE_LINEAR_MIP_LINEAR_CLAMP:
			case TEXTURE_SRC_CODE_REFLECTION_PROBE:
			case TEXTURE_SRC_CODE_RESOLVED_SCENE:
			case TEXTURE_SRC_CODE_FLOATZ:
			case TEXTURE_SRC_CODE_FLOATZ_HALF:
			case TEXTURE_SRC_CODE_FLOATZ_QUARTER:
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_COLOR:
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH:
			case TEXTURE_SRC_CODE_DEFAULT_THIN_FILM_LUT:
				return IW8_SAMPLER_LINEAR_CLAMP;
			default:
				throw std::runtime_error(utils::string::va("code sampler %u has no IW8 sampler", source));
			}
		}

		std::optional<std::uint32_t> get_engine_texture(const std::uint32_t source)
		{
			switch (source)
			{
			case TEXTURE_SRC_CODE_SUN_VISIBILITY:
				return IW8_TEXTURE_SUN_SHADOW_MASK;
			case TEXTURE_SRC_CODE_SUN_CLOUD:
				return IW8_TEXTURE_CLOUD_SHADOW;
			case TEXTURE_SRC_CODE_SPOT_SHADOWMAP_ARRAY:
				return IW8_TEXTURE_SPOT_SHADOW_ATLAS;
			case TEXTURE_SRC_CODE_SSAO:
				return IW8_TEXTURE_AMBIENT_OCCLUSION;
			case TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER:
				return IW8_TEXTURE_VOLUMETRIC_SCATTER;
			case TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION:
				return IW8_TEXTURE_VOLUMETRIC_EXTINCTION;
			case TEXTURE_SRC_CODE_GTSO_LUT:
				return IW8_TEXTURE_GTSO_LUT;
			case TEXTURE_SRC_CODE_IES_LOOKUP:
				return IW8_TEXTURE_IES_LOOKUP;
			case TEXTURE_SRC_CODE_GGX_ENV_BRDF:
				return IW8_TEXTURE_GGX_ENV_BRDF;
			case TEXTURE_SRC_CODE_REFLECTION_PROBE:
				return IW8_TEXTURE_REFLECTION_PROBE_ARRAY;
			case TEXTURE_SRC_CODE_RESOLVED_SCENE:
				return LOCAL_SLOT_SCENE_COLOR;
			case TEXTURE_SRC_CODE_FLOATZ:
			case TEXTURE_SRC_CODE_FLOATZ_HALF:
			case TEXTURE_SRC_CODE_FLOATZ_QUARTER:
				return LOCAL_SLOT_SCENE_DEPTH;
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_COLOR:
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH:
				return LOCAL_SLOT_EFFECT_LIGHTMAP;
			case TEXTURE_SRC_CODE_DEFAULT_THIN_FILM_LUT:
				return LOCAL_SLOT_THIN_FILM;
			default:
				return {};
			}
		}

		std::optional<resource_binding> get_local_binding(const std::uint32_t source)
		{
			switch (source)
			{
			case TEXTURE_SRC_CODE_RESOLVED_SCENE:
				return resource_binding{target::MTL_ARG_CODE_TEXTURE, CODE_TEXTURE_RESOLVED_SCENE};
			case TEXTURE_SRC_CODE_FLOATZ:
			case TEXTURE_SRC_CODE_FLOATZ_HALF:
			case TEXTURE_SRC_CODE_FLOATZ_QUARTER:
				return resource_binding{target::MTL_ARG_CODE_TEXTURE, CODE_TEXTURE_SCENE_DEPTH};
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_COLOR:
				return resource_binding{target::MTL_ARG_CODE_TEXTURE, CODE_TEXTURE_EFFECT_LIGHTMAP_COLOR};
			case TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH:
				return resource_binding{target::MTL_ARG_CODE_TEXTURE, CODE_TEXTURE_EFFECT_LIGHTMAP_SH};
			case TEXTURE_SRC_CODE_DEFAULT_THIN_FILM_LUT:
				return resource_binding{target::MTL_ARG_MATERIAL_TEXTURE, hash_name(thin_film_name)};
			default:
				return {};
			}
		}

		void replace_texture_with_constant(shader_stage& stage, const std::int32_t source, const float value)
		{
			const auto slot = find_code_texture(stage, source);
			if (!slot)
			{
				return;
			}

			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (!dxbc::is_sample(instruction, *slot) && !is_load(instruction, *slot))
				{
					return false;
				}

				a.mov(instruction.operands[0], asm_::l(value, value, value, value));
				return true;
			});

			std::erase_if(stage.instructions(), [&](const instruction_t& instruction)
			{
				return dxbc::is_declaration(instruction) && !instruction.operands.empty() && dxbc::is_resource(instruction.operands[0], *slot);
			});

			std::erase_if(stage.source_args, [&](const source_arg& entry)
			{
				return entry.arg.type == MTL_ARG_CODE_TEXTURE && entry.arg.u.codeSampler == static_cast<std::uint32_t>(source);
			});
		}

		void require_position(shader_stage& stage)
		{
			auto& element = dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
			{
				return entry.name == "SV_POSITION";
			}, "SV_POSITION");

			element.rw_mask |= 0xB;
			for (auto* instructions : {&stage.instructions(), &stage.declarations})
			{
				std::erase_if(*instructions, [&](const instruction_t& instruction)
				{
					return dxbc::is_input_ps_declaration(instruction) && instruction.operands[0].indices[0].value.uint32 == element.register_;
				});
			}

			stage.declare([&](auto& a)
			{
				a.dcl_input_ps_siv(asm_::v(element.register_).select("xyw"), asm_::position, asm_::linear_noperspective);
			});
		}

		template <typename Map>
		void emit_dwords(alys::shader::assembler& a, const instruction_t& instruction, const std::uint32_t temp, Map&& map)
		{
			const auto& result = instruction.operands[0];
			const auto& index = instruction.operands[1];
			const auto& resource = instruction.operands[3];
			const auto offset = literal_offset(instruction.operands[2]);
			const auto read = dxbc::read_components(resource, result.components.mask, D3D10_SB_OPCODE_MOV);

			std::map<std::uint32_t, std::vector<std::pair<std::uint32_t, std::uint32_t>>> loads; // component and offset by slot
			for (auto i = 0u; i < 4; i++)
			{
				if (read & (1u << i))
				{
					const buffer_dword dword = map(offset + i * 4);
					loads[dword.slot].emplace_back(i, dword.offset);
				}
			}

			for (const auto& [slot, dwords] : loads)
			{
				for (const auto& [component, dword_offset] : dwords)
				{
					a.ld_structured(asm_::r(temp).select(alys::shader::component_x + component), index, dxbc::uint_literal(dword_offset),
						asm_::t(slot).select("x"));
				}
			}
		}

		void convert_lights(shader_stage& stage, const pixel_temps& temps)
		{
			const auto value = asm_::r(temps.value);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (is_load(instruction, IW7_SLOT_LIGHT_TILES) || is_load(instruction, IW7_SLOT_LIGHT_CLUSTERS) || is_load(instruction, IW7_SLOT_LIGHT_Z_BINS))
				{
					const auto slot = is_load(instruction, IW7_SLOT_LIGHT_TILES) ? IW8_TEXTURE_LIGHT_MASKS
						: is_load(instruction, IW7_SLOT_LIGHT_CLUSTERS) ? IW8_TEXTURE_LIGHT_CLUSTERS : IW8_TEXTURE_LIGHT_Z_BINS;
					a.mov(value.select("x"), instruction.operands[1]);
					a.ld_structured(value.select("x"), value.select("x"), dxbc::uint_literal(0), asm_::t(slot).select("x"));
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				if (!is_structured_load(instruction, IW7_SLOT_LIGHTS))
				{
					return false;
				}

				const auto offset = literal_offset(instruction.operands[2]);
				const auto read = dxbc::read_components(instruction.operands[3], instruction.operands[0].components.mask, D3D10_SB_OPCODE_MOV);
				emit_dwords(a, instruction, temps.value, [](const std::uint32_t dword) -> buffer_dword
				{
					return {IW8_TEXTURE_LIGHTS, dword < 80 ? dword : 92}; // the IES scale and bias are packed
				});

				for (auto i = 0u; i < 4; i++)
				{
					if (!(read & (1u << i)) || offset + i * 4 < 80)
					{
						continue;
					}

					const auto component = value.select(alys::shader::component_x + i);
					if (offset + i * 4 == 84)
					{
						a.ushr(component, component, dxbc::uint_literal(16));
					}
					else
					{
						a.and_(component, component, dxbc::uint_literal(0xFFFF));
					}

					a.f16tof32(component, component);
				}

				a.mov(instruction.operands[0], as_result(instruction.operands[3], temps.value));
				return true;
			});
		}

		void convert_spot_shadows(shader_stage& stage, const pixel_temps& temps)
		{
			const auto value = asm_::r(temps.value);
			const auto scratch = asm_::r(temps.scratch);
			const auto coord = asm_::r(temps.coord);
			const auto next = asm_::r(temps.next);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (is_structured_load(instruction, IW7_SLOT_SPOT_SHADOWS))
				{
					emit_dwords(a, instruction, temps.value, [](const std::uint32_t dword) -> buffer_dword
					{
						return {IW8_TEXTURE_SPOT_SHADOWS, dword};
					});

					a.mov(instruction.operands[0], as_result(instruction.operands[3], temps.value));
					return true;
				}

				if (!dxbc::is_sample(instruction, IW8_TEXTURE_SPOT_SHADOW_ATLAS))
				{
					return false;
				}

				a.mov(coord.select("xyz"), instruction.operands[1]);
				a.ftou(coord.select("w"), coord.select("z"));
				a.ld_structured(value.select("xyz"), coord.select("w"), dxbc::uint_literal(4), asm_::t(IW8_TEXTURE_SPOT_SHADOWS).select("xyzx"));
				a.frc(scratch.select("x"), value.select("z")); // tile scale
				a.round_ni(scratch.select("y"), value.select("z")); // slice
				a.round_ni(scratch.select("z"), value.select("y")); // atlas size
				a.div(scratch.select("z"), asm_::l(0.5f), scratch.select("z"));
				a.add(scratch.select("w"), scratch.select("x"), scratch.select("z").neg());
				a.mul(coord.select("xy"), coord.select("xyxx"), scratch.select("xxxx"));
				a.max(coord.select("xy"), coord.select("xyxx"), scratch.select("zzzz"));
				a.min(coord.select("xy"), coord.select("xyxx"), scratch.select("wwww"));
				a.mov(next.select("x"), value.select("x"));
				a.frc(next.select("y"), value.select("y"));
				a.add(coord.select("xy"), coord.select("xyxx"), next.select("xyxx"));
				a.mov(coord.select("z"), scratch.select("y"));

				auto sample = instruction;
				sample.operands[1] = coord.select("xyzx").swz();
				a(sample);
				return true;
			});
		}

		void add_cluster_prologue(shader_stage& stage, const pixel_temps& temps)
		{
			const auto cluster = asm_::r(temps.cluster);
			const auto depth = asm_::r(temps.value);
			const auto scratch = asm_::r(temps.scratch);
			const auto scene = [](const std::uint32_t row)
			{
				return constant_operand({IW8_BUFFER_SCENE, row});
			};

			require_position(stage);
			const auto position = asm_::v(dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
			{
				return entry.name == "SV_POSITION";
			}, "SV_POSITION").register_);

			stage.add_prologue([&](auto& a)
			{
				a.add(depth.select("x"), position.select("w"), asm_::l(-4.0f));
				a.add(depth.select("y"), depth.select("x"), scene(SCENE_ROW_VOLUMETRIC_DEPTH).select("x").neg());
				a.add(depth.select("z"), depth.select("y"), scene(SCENE_ROW_VOLUMETRIC_DEPTH).select("y").neg());
				a.add(depth.select("w"), depth.select("z"), scene(SCENE_ROW_VOLUMETRIC_DEPTH).select("z").neg());
				a.mul_sat(depth.select("xyzw"), depth.select("xyzw"), scene(SCENE_ROW_VOLUMETRIC_DEPTH_RCP).select("xyzw"));
				a.dp4(depth.select("x"), depth.select("xyzw"), asm_::l(8.0f, 8.0f, 8.0f, 8.0f));
				a.ftou(depth.select("x"), depth.select("x"));
				a.umin(depth.select("x"), depth.select("x"), dxbc::uint_literal(31));

				a.mul(scratch.select("xy"), position.select("xyxx"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RESOLUTION_SCALE}).select("xxxx"));
				a.mul(scratch.select("xy"), scratch.select("xyxx"), scene(SCENE_ROW_CLUSTER_TILES).select("zwzz"));
				a.add(scratch.select("zw"), scene(SCENE_ROW_CLUSTER_TILES).select("xxxy"), scene(SCENE_ROW_CLUSTER_OFFSET).select("xxxy"));
				a.add(scratch.select("zw"), scratch.select("zzzw"), asm_::l(0.0f, 0.0f, -1.0f, -1.0f));
				a.mul(scratch.select("zw"), scratch.select("zzzw"), scene(SCENE_ROW_CLUSTER_TILES).select("zzzw"));
				a.ftou(scratch.select("xyzw"), scratch.select("xyzw"));

				a.imad(cluster.select("x"), depth.select("x"), scratch.select("w"), scratch.select("y"));
				a.imad(cluster.select("x"), cluster.select("x"), scratch.select("z"), scratch.select("x"));
				a.imad(cluster.select("x"), cluster.select("x"), scene(SCENE_ROW_CLUSTER_WORDS).select("z"), dxbc::uint_literal(0));
			});
		}

		bool is_probe_grid_load(const instruction_t& instruction) // element 64 holds the probe grid matrix
		{
			return is_structured_load(instruction, IW7_SLOT_REFLECTION_PROBES) && instruction.operands[1].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32
				&& instruction.operands[1].immediate_values[0].uint32 == 64;
		}

		bool is_probe_word_limit(const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_UGE && instruction.operands[2].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32
				&& instruction.operands[2].immediate_values[0].uint32 == 2;
		}

		literal_row get_probe_grid_row(const std::uint32_t offset)
		{
			return offset == 48 ? float_row(0.0f, 0.0f, 0.0f, 1.0f) : literal_row{};
		}

		buffer_dword map_probe_dword(const std::uint32_t offset)
		{
			if (offset < 16)
			{
				return {IW8_TEXTURE_REFLECTION_PROBES, offset};
			}

			if (offset < 76)
			{
				return {IW8_TEXTURE_REFLECTION_PROBE_VOLUMES, offset - 16};
			}

			return {IW8_TEXTURE_REFLECTION_PROBES, offset - 60};
		}

		void emit_probe_sample(alys::shader::assembler& a, const instruction_t& instruction, const pixel_temps& temps)
		{
			const auto direction = asm_::r(temps.coord);
			const auto uv = asm_::r(temps.scratch);
			const auto level = asm_::r(temps.next);
			const auto value = asm_::r(temps.value);
			const auto probes = asm_::t(IW8_TEXTURE_REFLECTION_PROBE_ARRAY).select("xyzw");

			a.mov(direction.select("xyzw"), instruction.operands[1]);
			a.mov(level.select("x"), instruction.operands[4]);
			a.dp3(uv.select("w"), direction.select("xyzx").abs(), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			a.div(uv.select("xy"), direction.select("xyxx"), uv.select("wwww"));
			a.ge(value.select("xy"), uv.select("xyxx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.movc(value.select("xy"), value.select("xyxx"), asm_::l(1.0f, 1.0f, 0.0f, 0.0f), asm_::l(-1.0f, -1.0f, 0.0f, 0.0f));
			a.add(value.select("zw"), uv.select("yyyx").abs().neg(), asm_::l(0.0f, 0.0f, 1.0f, 1.0f));
			a.mul(value.select("xy"), value.select("xyxx"), value.select("zwzz"));
			a.lt(uv.select("z"), direction.select("z"), asm_::l(0.0f));
			a.movc(uv.select("xy"), uv.select("zzzz"), value.select("xyxx"), uv.select("xyxx"));
			a.mad(uv.select("xy"), uv.select("xyxx"), asm_::l(0.5f, 0.5f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));

			a.round_ni(level.select("y"), level.select("x"));
			a.frc(level.select("w"), level.select("x"));
			a.add(level.select("z"), level.select("y"), asm_::l(1.0f));
			a.min(direction.select("xy"), level.select("yzyy"), asm_::l(3.0f, 3.0f, 0.0f, 0.0f));
			a.exp(direction.select("xy"), direction.select("xyxx")); // the border is 4 << level texels
			a.mad(uv.select("zw"), direction.select("xxxy"), asm_::l(0.0f, 0.0f, -4.0f / 128.0f, -4.0f / 128.0f), asm_::l(0.0f, 0.0f, 1.0f, 1.0f));
			a.mul(direction.select("xy"), direction.select("xyxx"), asm_::l(4.0f / 256.0f, 4.0f / 256.0f, 0.0f, 0.0f));

			const auto emit_level = [&](const std::uint32_t result, const char* scale, const char* offset, const char* mip)
			{
				a.mad(asm_::r(result).select("xy"), uv.select("xyxx"), uv.select(scale), direction.select(offset));
				a.mov(asm_::r(result).select("z"), direction.select("w"));
				a.set_resource_dimension(asm_::texture2darray);
				a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
				a.sample_l_indexable(asm_::r(result).select("xyz"), asm_::r(result).select("xyzx"), probes, asm_::s(IW8_SAMPLER_LINEAR_CLAMP), level.select(mip));
			};

			emit_level(temps.value, "zzzz", "xxxx", "y");
			emit_level(temps.coord, "wwww", "yyyy", "z");
			a.add(direction.select("xyz"), direction.select("xyzx"), value.select("xyzx").neg());
			a.mad(value.select("xyz"), direction.select("xyzx"), level.select("wwww"), value.select("xyzx"));
			a.mov(value.select("w"), asm_::l(1.0f));
			a.mov(instruction.operands[0], as_result(instruction.operands[2], temps.value));
		}

		void convert_reflection_probes(shader_stage& stage, const pixel_temps& temps)
		{
			if (!dxbc::declares_resource(stage.instructions(), IW7_SLOT_REFLECTION_PROBES))
			{
				return;
			}

			const auto value = asm_::r(temps.value);
			const auto words = constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_CLUSTER_WORDS}).select("z");
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (is_probe_word_limit(instruction))
				{
					a.uge(instruction.operands[0], instruction.operands[1], dxbc::uint_literal(3));
					return true;
				}

				if (is_probe_grid_load(instruction))
				{
					const auto offset = literal_offset(instruction.operands[2]);
					if (offset == 64)
					{
						a.iadd(value.select("x"), words, dxbc::uint_literal(~0u)); // last mask word
						a.mov(value.select("xyzw"), value.select("xxxx"));
					}
					else
					{
						const auto row = get_probe_grid_row(offset);
						a.mov(value.select("xyzw"), dxbc::uint_literals(row[0], row[1], row[2], row[3]));
					}

					a.mov(instruction.operands[0], as_result(instruction.operands[3], temps.value));
					return true;
				}

				if (is_structured_load(instruction, IW7_SLOT_REFLECTION_PROBES))
				{
					const auto offset = literal_offset(instruction.operands[2]);
					emit_dwords(a, instruction, temps.value, map_probe_dword);
					if (offset == 0)
					{
						a.and_(value.select("w"), value.select("w"), dxbc::uint_literal(0xFFFF)); // image index
					}

					a.mov(instruction.operands[0], as_result(instruction.operands[3], temps.value));
					return true;
				}

				if (is_structured_load(instruction, IW7_SLOT_REFLECTION_PROBE_LUMA))
				{
					a.mov(value.select("xyzw"), dxbc::uint_literals(0x4317, 0, 0, 0)); // luminance 1, the probe image is normalized
					a.mov(instruction.operands[0], as_result(instruction.operands[3], temps.value));
					return true;
				}

				if (instruction.opcode.type == D3D11_SB_OPCODE_LD_RAW && dxbc::is_resource(instruction.operands[2], IW7_SLOT_REFLECTION_PROBE_MASKS))
				{
					a.ushr(value.select("x"), instruction.operands[1], dxbc::uint_literal(2));
					a.ult(value.select("y"), value.select("x"), words);
					a.iadd(value.select("x"), value.select("x"), asm_::r(temps.cluster).select("x"));
					a.ld_structured(value.select("x"), value.select("x"), dxbc::uint_literal(0), asm_::t(IW8_TEXTURE_REFLECTION_PROBE_MASKS).select("x"));
					a.and_(value.select("x"), value.select("x"), value.select("y"));
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				if (dxbc::is_sample(instruction, IW8_TEXTURE_REFLECTION_PROBE_ARRAY))
				{
					emit_probe_sample(a, instruction, temps);
					return true;
				}

				return false;
			});

			add_cluster_prologue(stage, temps);
		}

		void emit_volumetric_coords(alys::shader::assembler& a, instruction_t& sample, const pixel_temps& temps) // slices behind the scene depth hold no data
		{
			const auto coords = asm_::r(temps.value);
			const auto limit = asm_::r(temps.scratch);
			a.mov(coords.select("xyz"), sample.operands[1]);
			a.set_resource_dimension(asm_::texture2d);
			a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
			a.gather4_indexable(limit.select("xyzw"), coords.select("xyxx"), asm_::t(IW8_TEXTURE_VOLUMETRIC_DEPTH_LIMIT).select("xyzw"),
				asm_::s(IW8_SAMPLER_BILINEAR_CLAMP).select("x"));
			a.min(limit.select("xy"), limit.select("xyxx"), limit.select("zwzz"));
			a.min(limit.select("x"), limit.select("x"), limit.select("y"));
			a.mad(limit.select("x"), limit.select("x"), asm_::l(255.0f), asm_::l(0.5f));
			a.ftou(limit.select("x"), limit.select("x"));
			a.utof(limit.select("x"), limit.select("x"));
			a.add(limit.select("x"), limit.select("x"), asm_::l(-0.500061f));
			a.mul(limit.select("x"), limit.select("x"), asm_::l(1.0f / 128.0f));
			a.min(coords.select("z"), coords.select("z"), limit.select("x"));
			sample.operands[1] = coords.select("xyzx").swz();
		}

		void convert_screen_images(shader_stage& stage, const pixel_temps& temps)
		{
			const auto value = asm_::r(temps.value);
			const auto scratch = asm_::r(temps.scratch);
			const auto occlusion = constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_OCCLUSION});
			const auto exposure = constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_EXPOSURE});
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				if (dxbc::is_sample(instruction, IW8_TEXTURE_AMBIENT_OCCLUSION))
				{
					auto sample = instruction;
					sample.operands[0] = value.select("x").mask();
					sample.operands[2] = asm_::t(IW8_TEXTURE_AMBIENT_OCCLUSION).select("xyzw").swz();
					a(sample);
					a.mul_sat(value.select("x"), value.select("x"), occlusion.select("y"));
					a.add(value.select("x"), value.select("x"), asm_::l(-1.0f));
					a.mad(value.select("x"), value.select("x"), occlusion.select("x"), asm_::l(1.0f));
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				if (dxbc::is_sample(instruction, IW8_TEXTURE_VOLUMETRIC_SCATTER))
				{
					auto sample = instruction;
					emit_volumetric_coords(a, sample, temps);
					a(sample);
					a.mul(instruction.operands[0], dxbc::as_temp(asm_::r(0).select("xyzw").swz(), instruction.operands[0].indices[0].value.uint32), exposure.select("yyyy"));
					return true;
				}

				if (dxbc::is_sample(instruction, IW8_TEXTURE_VOLUMETRIC_EXTINCTION))
				{
					auto sample = instruction;
					sample.operands[0] = value.select("x").mask();
					sample.operands[2] = asm_::t(IW8_TEXTURE_VOLUMETRIC_EXTINCTION).select("xyzw").swz();
					emit_volumetric_coords(a, sample, temps);
					a(sample);
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				if (!dxbc::is_sample(instruction, IW8_TEXTURE_SUN_SHADOW_MASK))
				{
					return false;
				}

				const auto position = asm_::v(dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
				{
					return entry.name == "SV_POSITION";
				}, "SV_POSITION").register_);

				auto sample = instruction;
				sample.operands[0] = value.select("x").mask();
				sample.operands[2] = asm_::t(IW8_TEXTURE_SUN_SHADOW_MASK).select("xyzw").swz();
				a(sample);
				a.mul(scratch.select("xy"), position.select("xyxx"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RESOLUTION_SCALE}).select("xxxx"));
				a.ftou(scratch.select("xy"), scratch.select("xyxx"));
				a.ushr(scratch.select("xy"), scratch.select("xyxx"), dxbc::uint_literals(3, 3, 0, 0));
				a.ftou(scratch.select("z"), constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_SCREEN_SIZE}).select("x"));
				a.iadd(scratch.select("z"), scratch.select("z"), dxbc::uint_literal(7));
				a.ushr(scratch.select("z"), scratch.select("z"), dxbc::uint_literal(3));
				a.imad(scratch.select("x"), scratch.select("y"), scratch.select("z"), scratch.select("x"));
				a.ld_structured(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(4), asm_::t(LOCAL_SLOT_SCREEN_TILES).select("x"));
				a.ushr(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(28));
				a.ieq(scratch.select("x"), scratch.select("x"), dxbc::uint_literal(11)); // fully shadowed tile
				a.lt(scratch.select("y"), asm_::l(0.0f), constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_SUN_TILES}).select("w"));
				a.and_(scratch.select("x"), scratch.select("x"), scratch.select("y"));
				a.movc(value.select("x"), scratch.select("x"), asm_::l(0.0f), value.select("x").abs());
				a.mov(instruction.operands[0], value.select("xxxx"));
				return true;
			});

			if (find_code_texture(stage, TEXTURE_SRC_CODE_SUN_VISIBILITY))
			{
				require_position(stage);
				stage.resources.emplace(LOCAL_SLOT_SCREEN_TILES, resource_binding{target::MTL_ARG_CODE_BUFFER, target::BUFFER_SRC_CODE_SCREEN_TILES});
			}
		}

		void convert_scene_images(shader_stage& stage, const pixel_temps& temps, const bool previous_frame)
		{
			const auto value = asm_::r(temps.value);
			const auto coord = asm_::r(temps.coord);
			const auto scale = constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RESOLUTION_SCALE});
			const auto exposure = constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_EXPOSURE});
			const auto spherical = find_code_texture(stage, TEXTURE_SRC_CODE_EFFECT_LIGHTMAP_SH).has_value();
			auto reads_depth = false;
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				const auto load = is_load(instruction, LOCAL_SLOT_SCENE_DEPTH);
				if (load || dxbc::is_sample(instruction, LOCAL_SLOT_SCENE_DEPTH))
				{
					if (load)
					{
						reads_depth = true;
						const auto position = asm_::v(dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
						{
							return entry.name == "SV_POSITION";
						}, "SV_POSITION").register_);
						a.mul(coord.select("xy"), position.select("xyxx"), scale.select("xxxx"));
					}
					else
					{
						a.mov(coord.select("xy"), instruction.operands[1]);
						a.div(coord.select("xy"), coord.select("xyxx"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RENDER_TARGET_SIZE}).select("zwzz"));
					}

					a.ftou(coord.select("xy"), coord.select("xyxx"));
					a.ushr(coord.select("xy"), coord.select("xyxx"), scale.select("zzzz"));
					a.mov(coord.select("zw"), scale.select("zzzz"));
					a.set_resource_dimension(asm_::texture2d);
					a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
					a.ld_indexable(value.select("x"), coord.select("xyzw"), asm_::t(LOCAL_SLOT_SCENE_DEPTH).select("xyzw"));
					a.mul(value.select("x"), value.select("x"), asm_::l(6.0f));
					a.mov(instruction.operands[0], value.select("xxxx"));
					return true;
				}

				const auto scene = dxbc::is_sample(instruction, LOCAL_SLOT_SCENE_COLOR);
				if (!scene && !dxbc::is_sample(instruction, LOCAL_SLOT_EFFECT_LIGHTMAP))
				{
					return false;
				}

				auto sample = instruction;
				sample.operands[0] = value.select("xyzw").mask();
				sample.operands[2] = asm_::t(scene ? LOCAL_SLOT_SCENE_COLOR : LOCAL_SLOT_EFFECT_LIGHTMAP).select("xyzw").swz();
				a(sample);
				if (scene && previous_frame)
				{
					a.mul(value.select("xyz"), value.select("xyzx"), exposure.select("wwww"));
				}
				else if (scene)
				{
					a.div(value.select("xyz"), value.select("xyzx"), exposure.select("xxxx"));
				}
				else
				{
					a.mul(value.select("xyzw"), value.select("xyzw"), exposure.select("yyyy"));
					if (spherical)
					{
						a.mul(value.select("xyzw"), value.select("xyzw"), asm_::l(0.282095f, -0.488603f, 0.488603f, -0.488603f));
					}
				}

				a.mov(instruction.operands[0], as_result(instruction.operands[2], temps.value));
				return true;
			});

			if (reads_depth)
			{
				require_position(stage);
			}
		}

		void convert_lightmaps(shader_stage& stage, const pixel_temps& temps)
		{
			const auto coord = asm_::r(temps.coord);
			rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
			{
				for (auto i = 0u; i < lightmap_names.size(); i++)
				{
					if (!dxbc::is_sample(instruction, LOCAL_SLOT_LIGHTMAP_PRIMARY + i))
					{
						continue;
					}

					auto sample = instruction;
					a.mov(coord.select("xy"), instruction.operands[1]);
					a.utof(coord.select("z"), constant_operand({IW8_BUFFER_WORLD_DRAW, 0}).select("y"));
					sample.operands[1] = coord.select("xyzx").swz();
					dxbc::set_resource_dimension(sample, asm_::texture2darray);
					a(sample);
					return true;
				}

				return false;
			});

			for (auto i = 0u; i < lightmap_names.size(); i++)
			{
				stage.resources.emplace(LOCAL_SLOT_LIGHTMAP_PRIMARY + i, resource_binding{target::MTL_ARG_MATERIAL_TEXTURE, hash_name(lightmap_names[i])});
			}
		}

		void convert_sun_cascades(shader_stage& stage)
		{
			const auto slot = find_code_texture(stage, TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY);
			if (!slot)
			{
				return;
			}

			auto& instructions = stage.instructions();
			for (auto i = 0u; i < instructions.size(); i++)
			{
				auto& instruction = instructions[i];
				if (dxbc::is_declaration(instruction) || !dxbc::is_sample(instruction, *slot))
				{
					continue;
				}

				const auto& coord = instruction.operands[1];
				const auto temp = coord.indices[0].value.uint32;
				const auto component = coord.components.names[2];
				std::optional<std::uint32_t> slice;
				for (auto k = i; k-- > 0 && !slice;)
				{
					if (writes_temp(instructions[k], temp, static_cast<std::uint8_t>(1u << component)))
					{
						const auto& source = instructions[k].operands[1];
						if (instructions[k].opcode.type != D3D10_SB_OPCODE_MOV || source.type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
						{
							break;
						}

						const auto scalar = source.components.type != D3D10_SB_OPERAND_4_COMPONENT;
						slice = static_cast<std::uint32_t>(source.immediate_values[scalar ? 0 : component].float32);
					}
				}

				if (!slice || *slice > 2)
				{
					throw std::runtime_error("sun cascade is not a constant");
				}

				dxbc::set_resource_dimension(instruction, asm_::texture2d);
				instruction.operands[2].indices[0].value.uint32 = IW8_TEXTURE_SUN_CASCADE_NEAR + *slice;
			}
		}

		void declare_resources(shader_stage& stage)
		{
			stage.declare([&](auto& a)
			{
				for (auto i = 0u; i < 3; i++)
				{
					a.dcl_resource(asm_::t(IW8_TEXTURE_SUN_CASCADE_NEAR + i), asm_::texture2d, dxbc::float4_type);
					a.dcl_resource(asm_::t(LOCAL_SLOT_LIGHTMAP_PRIMARY + i), asm_::texture2darray, dxbc::float4_type);
				}

				a.dcl_resource(asm_::t(IW8_TEXTURE_REFLECTION_PROBE_ARRAY), asm_::texture2darray, dxbc::float4_type);
				a.dcl_resource(asm_::t(IW8_TEXTURE_VOLUMETRIC_DEPTH_LIMIT), asm_::texture2d, dxbc::float4_type);
				a.dcl_sampler(asm_::s(IW8_SAMPLER_BILINEAR_CLAMP), asm_::mode_default);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_LIGHTS), 96);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_LIGHT_MASKS), 4);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_LIGHT_CLUSTERS), 4);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_LIGHT_Z_BINS), 4);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_SPOT_SHADOWS), 96);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_REFLECTION_PROBES), 68);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_REFLECTION_PROBE_VOLUMES), 60);
				a.dcl_resource_structured(asm_::t(IW8_TEXTURE_REFLECTION_PROBE_MASKS), 4);
				a.dcl_resource_structured(asm_::t(LOCAL_SLOT_SCREEN_TILES), 8);
				a.dcl_sampler(asm_::s(IW8_SAMPLER_LINEAR_CLAMP), asm_::mode_default);
			});

			std::erase_if(stage.instructions(), [](const instruction_t& instruction) // declared as another dimension
			{
				if (!dxbc::is_resource_declaration(instruction))
				{
					return false;
				}

				const auto slot = instruction.operands[0].indices[0].value.uint32;
				return slot == IW8_TEXTURE_REFLECTION_PROBE_ARRAY || (slot >= LOCAL_SLOT_LIGHTMAP_PRIMARY && slot <= LOCAL_SLOT_LIGHTMAP_NORMAL);
			});
		}

		void emit_velocity(alys::shader::assembler& a, const std::uint32_t input, const std::uint32_t work, const prepass_options& options)
		{
			const auto velocity = asm_::r(work); // xy: linear, zw: encoded
			const auto scratch = asm_::r(work + 1);
			if (options.motion == model_motion::none)
			{
				a.mov(asm_::o(0).select("zw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else
			{
				a.div(velocity.select("xyzw"), asm_::v(input).select("xyxy"), asm_::v(input).select("wwww"));
				a.div(scratch.select("xyzw"), asm_::v(input + 1).select("xyxy"), asm_::v(input + 1).select("wwww"));
				a.add(velocity.select("xyzw"), velocity.select("xyzw"), scratch.select("xyzw").neg());
				a.mul(velocity.select("xyzw"), velocity.select("xyzw"), asm_::l(0.5f, -0.5f, 960.0f, -540.0f));
				a.mul(scratch.select("xy"), velocity.select("zwzz").abs(), asm_::l(1.0f / 3.0f, 1.0f / 3.0f, 0.0f, 0.0f));
				a.min(scratch.select("xy"), scratch.select("xyxx"), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
				a.add(scratch.select("zw"), velocity.select("zzzw").abs(), asm_::l(0.0f, 0.0f, -3.0f, -3.0f));
				a.mul_sat(scratch.select("zw"), scratch.select("zzzw"), asm_::l(0.0f, 0.0f, 1.0f / 77.0f, 1.0f / 77.0f));
				a.sqrt(scratch.select("zw"), scratch.select("zzzw"));
				a.add(scratch.select("xy"), scratch.select("zwzz").neg(), scratch.select("xyxx"));
				a.mad(scratch.select("zw"), scratch.select("xxxy"), asm_::l(0.0f, 0.0f, 0.5f, 0.5f), scratch.select("zzzw"));
				a.ge(scratch.select("xy"), velocity.select("xyxx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.movc(scratch.select("zw"), scratch.select("xxxy"), scratch.select("zzzw"), scratch.select("zzzw").neg());
				a.mad_sat(scratch.select("zw"), scratch.select("zzzw"), asm_::l(0.0f, 0.0f, 0.5f, 0.5f), asm_::l(0.0f, 0.0f, 128.0f / 255.0f, 128.0f / 255.0f));
				a.movc(asm_::o(0).select("zw"), constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_LINEAR_VELOCITY}).select("xxxx"), velocity.select("xxxy"),
					scratch.select("zzzw"));
			}

			if (options.object_id)
			{
				a.mov(asm_::o(0).select("xy"), constant_operand({IW8_BUFFER_PER_OBJECT, 0}).select("xyxx"));
			}
			else
			{
				a.mov(asm_::o(0).select("xy"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
		}

		void bind_textures(shader_stage& stage, const std::map<std::uint32_t, std::uint8_t>& sampler_states, std::map<std::uint32_t, std::uint32_t> textures)
		{
			std::map<std::uint32_t, std::uint32_t> samplers;
			for (const auto& [group, arg] : stage.source_args)
			{
				switch (arg.type)
				{
				case MTL_ARG_MATERIAL_TEXTURE:
					textures.insert_or_assign(arg.dest, LOCAL_SLOT_BASE + arg.dest);
					stage.resources.emplace(LOCAL_SLOT_BASE + arg.dest, resource_binding{target::MTL_ARG_MATERIAL_TEXTURE, arg.u.nameHash});
					break;
				case MTL_ARG_CODE_TEXTURE:
					if (const auto slot = get_engine_texture(arg.u.codeSampler))
					{
						textures.insert_or_assign(arg.dest, *slot);
						if (const auto binding = get_local_binding(arg.u.codeSampler))
						{
							stage.resources.emplace(*slot, *binding);
						}
					}
					else if (arg.u.codeSampler != TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY)
					{
						throw std::runtime_error(utils::string::va("code texture %u has no IW8 texture", arg.u.codeSampler));
					}
					break;
				case MTL_ARG_CODE_SAMPLER:
					samplers.emplace(arg.dest, get_iw8_sampler(arg.u.codeSampler));
					break;
				case MTL_ARG_MATERIAL_SAMPLER:
				{
					const auto state = sampler_states.find(arg.u.nameHash);
					if (state == sampler_states.end())
					{
						throw std::runtime_error(utils::string::va("material has no texture %u", arg.u.nameHash));
					}

					samplers.emplace(arg.dest, to_iw8_sampler(state->second));
					break;
				}
				default:
					break;
				}
			}

			relocate_slots(stage.instructions(), D3D10_SB_OPERAND_TYPE_RESOURCE, textures);
			relocate_slots(stage.instructions(), D3D10_SB_OPERAND_TYPE_SAMPLER, samplers);
		}
	}

	void bind_pixel_resources(shader_stage& stage, const std::map<std::uint32_t, std::uint8_t>& sampler_states, const pixel_options& options)
	{
		replace_texture_with_constant(stage, TEXTURE_SRC_CODE_SUN_TRANSMITTANCE, 1.0f);
		replace_texture_with_constant(stage, TEXTURE_SRC_CODE_SUN_EXTINCTION, 0.0f);
		replace_texture_with_constant(stage, TEXTURE_SRC_CODE_SUN_HEIGHTFIELD, 0.0f);
		replace_texture_with_constant(stage, TEXTURE_SRC_CODE_DUST_COLOR, 0.0f);
		replace_texture_with_constant(stage, TEXTURE_SRC_CODE_DUST_NORMAL, 0.5f);
		if (!options.fogged)
		{
			replace_texture_with_constant(stage, TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER, 0.0f);
			replace_texture_with_constant(stage, TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION, 1.0f);
		}

		std::map<std::uint32_t, std::uint32_t> textures;
		if (options.lightmapped)
		{
			for (auto i = 0u; i < lightmap_names.size(); i++)
			{
				textures.emplace(IW7_SLOT_LIGHTMAP_PRIMARY + i, LOCAL_SLOT_LIGHTMAP_PRIMARY + i);
			}
		}

		bind_textures(stage, sampler_states, std::move(textures));
	}

	void bind_vertex_resources(shader_stage& stage, const std::map<std::uint32_t, std::uint8_t>& sampler_states)
	{
		if (std::ranges::none_of(stage.source_args, [](const auto& entry) { return entry.arg.type == MTL_ARG_CODE_TEXTURE || entry.arg.type == MTL_ARG_MATERIAL_TEXTURE; }))
		{
			return;
		}

		bind_textures(stage, sampler_states, {});
		const auto first = add_temps(stage.instructions(), 5);
		convert_scene_images(stage, {first, first + 1, first + 2, first + 3, first + 4}, false);
		declare_resources(stage);
	}

	void convert_lighting(shader_stage& stage, const pixel_options& options)
	{
		const auto first = add_temps(stage.instructions(), 5);
		const pixel_temps temps{first, first + 1, first + 2, first + 3, first + 4};

		convert_sun_cascades(stage);
		convert_lights(stage, temps);
		convert_spot_shadows(stage, temps);
		convert_screen_images(stage, temps);
		convert_scene_images(stage, temps, !options.fogged);
		if (options.lightmapped)
		{
			convert_lightmaps(stage, temps);
		}

		convert_reflection_probes(stage, temps);
		declare_resources(stage);
	}

	std::optional<std::uint32_t> add_atmosphere(shader_stage& stage)
	{
		if (!find_code_constant(stage, CONST_SRC_CODE_FOG) && !find_code_constant(stage, CONST_SRC_CODE_FOG_SUN_CONSTS))
		{
			return {};
		}

		const auto first = add_temps(stage.instructions(), 4);
		const auto result = asm_::r(first); // color, transmittance
		const auto state = asm_::r(first + 1); // enabled, distance, optical depth, sun cosine
		const auto view = asm_::r(first + 2);
		const auto phase = asm_::r(first + 3);
		const auto scene = [](const std::uint32_t row)
		{
			return constant_operand({IW8_BUFFER_SCENE, row});
		};

		require_position(stage);
		const auto position = asm_::v(dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [](const dxbc::signature_element& entry)
		{
			return entry.name == "SV_POSITION";
		}, "SV_POSITION").register_);

		stage.declare([](auto& a)
		{
			a.dcl_resource(asm_::t(IW8_TEXTURE_FOG_FALLOFF), asm_::texture1d, dxbc::float4_type);
		});

		stage.add_prologue([&](auto& a)
		{
			a.ge(state.select("x"), scene(SCENE_ROW_FOG_SUN_FADE).select("z"), asm_::l(-0.5f));

			a.mul(view.select("xy"), position.select("xyxx"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RESOLUTION_SCALE}).select("xxxx"));
			a.mul(view.select("xy"), view.select("xyxx"), constant_operand({IW8_BUFFER_STABLE, STABLE_ROW_RENDER_TARGET_SIZE}).select("zwzz"));
			a.mad(view.select("xy"), view.select("xyxx"), asm_::l(-2.0f, -2.0f, 0.0f, 0.0f), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
			a.mul(phase.select("xyz"), view.select("yyyy"), scene(SCENE_ROW_FRUSTUM + 1).select("xyzx"));
			a.mad(phase.select("xyz"), view.select("xxxx"), scene(SCENE_ROW_FRUSTUM).select("xyzx"), phase.select("xyzx"));
			a.add(phase.select("xyz"), phase.select("xyzx"), scene(SCENE_ROW_FRUSTUM + 2).select("xyzx"));
			a.mul(view.select("xyz"), phase.select("xyzx"), position.select("wwww"));

			a.dp3(view.select("w"), view.select("xyzx"), view.select("xyzx"));
			a.sqrt(view.select("w"), view.select("w"));
			a.dp3(state.select("w"), view.select("xyzx"), scene(SCENE_ROW_FOG_SUN_DIRECTION).select("xyzx"));
			a.div(state.select("w"), state.select("w"), view.select("w"));

			a.add(state.select("y"), view.select("w"), scene(SCENE_ROW_FOG_SUN_DIRECTION).select("w"));
			a.mul_sat(state.select("y"), state.select("y"), scene(SCENE_ROW_FOG_SUN_FADE).select("w"));
			a.add(state.select("z"), state.select("y").neg(), asm_::l(2.0f));
			a.mul(state.select("z"), state.select("y"), state.select("z"));
			a.mad(state.select("z"), state.select("z"), asm_::l(254.0f / 256.0f), asm_::l(1.0f / 256.0f));
			a.set_resource_dimension(asm_::texture1d);
			a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
			a.sample_l_indexable(state.select("z"), state.select("zzzz"), asm_::t(IW8_TEXTURE_FOG_FALLOFF).select("yzxw"), asm_::s(IW8_SAMPLER_BILINEAR_CLAMP), asm_::l(0.0f));
			a.add(state.select("y"), state.select("y"), state.select("z").neg());
			a.max(state.select("y"), state.select("y"), asm_::l(0.0f));

			a.mul(view.select("x"), view.select("z"), scene(SCENE_ROW_FOG_DENSITY).select("w"));
			a.lt(view.select("y"), asm_::l(0.000001f), view.select("x").abs());
			a.mul(view.select("z"), view.select("x"), asm_::l(-1.442695f));
			a.exp(view.select("z"), view.select("z"));
			a.add(view.select("z"), view.select("z").neg(), asm_::l(1.0f));
			a.div(view.select("z"), view.select("z"), view.select("x"));
			a.movc(view.select("z"), view.select("y"), view.select("z"), asm_::l(1.0f));
			a.mad(view.select("z"), view.select("z"), scene(SCENE_ROW_FOG_COLOR).select("w"), scene(SCENE_ROW_FOG_HEIGHT).select("w"));
			a.mul(state.select("z"), state.select("y"), view.select("z"));

			a.mul(view.select("xyz"), state.select("zzzz"), scene(SCENE_ROW_FOG_DENSITY).select("xyzx").neg());
			a.exp(view.select("xyz"), view.select("xyzx"));

			a.mad(phase.select("x"), state.select("w"), state.select("w"), asm_::l(1.0f));
			a.mul(phase.select("x"), phase.select("x"), asm_::l(0.059683f));
			a.mad(phase.select("y"), scene(SCENE_ROW_FOG_SUN_COLOR).select("w").neg(), state.select("w"), asm_::l(1.0f));
			a.mul(phase.select("y"), phase.select("y"), phase.select("y"));
			a.mad(phase.select("z"), scene(SCENE_ROW_FOG_SUN_COLOR).select("w").neg(), scene(SCENE_ROW_FOG_SUN_COLOR).select("w"), asm_::l(1.0f));
			a.mul(phase.select("z"), phase.select("z"), asm_::l(0.079577f));
			a.div(phase.select("y"), phase.select("z"), phase.select("y"));
			a.mul(result.select("xyz"), phase.select("yyyy"), scene(SCENE_ROW_FOG_SUN_COLOR).select("xyzx"));
			a.mad(result.select("xyz"), scene(SCENE_ROW_FOG_COLOR).select("xyzx"), phase.select("xxxx"), result.select("xyzx"));

			a.dp3(result.select("w"), view.select("xyzx"), asm_::l(1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f, 0.0f)); // IW7 has one transmittance
			a.add(view.select("xyz"), view.select("xyzx").neg(), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			a.mul(result.select("xyz"), result.select("xyzx"), view.select("xyzx"));
			a.add(view.select("w"), result.select("w").neg(), asm_::l(1.0f));
			a.max(view.select("w"), view.select("w"), asm_::l(0.00001f));
			a.div(result.select("xyz"), result.select("xyzx"), view.select("wwww"));
		});

		return first;
	}

	void append_multiply_pass(shader_stage& stage, const shader_stage& multiply)
	{
		for (const auto& [group, arg] : multiply.source_args)
		{
			const auto shared = std::ranges::any_of(stage.source_args, [&](const source_arg& other)
			{
				return other.arg.type == arg.type && other.arg.dest == arg.dest && other.arg.u.nameHash == arg.u.nameHash;
			});

			if (!shared)
			{
				throw std::runtime_error("multiply pass has inputs of its own");
			}
		}

		auto source = multiply.program;
		auto& code = source.get_instructions();
		dxbc::check_single_return(code, "multiply pass");
		dxbc::check_writes_only_o0(source, "multiply pass");

		std::map<std::uint32_t, std::uint32_t> inputs;
		for (const auto& input : source.get_signatures()[alys::shader::chunk_isgn])
		{
			if (!input.rw_mask)
			{
				continue;
			}

			const auto& other = dxbc::find_signature_element(stage.program, alys::shader::chunk_isgn, [&](const dxbc::signature_element& entry)
			{
				return entry.name == input.name && entry.semantic_index == input.semantic_index;
			}, input.name.data());

			if (input.rw_mask & ~other.rw_mask)
			{
				throw std::runtime_error("multiply pass reads other input components");
			}

			inputs.emplace(input.register_, other.register_);
		}

		auto temp_count = 0u;
		for (const auto& instruction : code)
		{
			for (const auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					temp_count = std::max(temp_count, operand.indices[0].value.uint32 + 1);
				}
			}
		}

		const auto first_temp = add_temps(stage.instructions(), temp_count);
		instruction_list moved;
		for (auto instruction : code)
		{
			if (dxbc::is_declaration(instruction) || instruction.opcode.type == D3D10_SB_OPCODE_RET)
			{
				continue;
			}

			for (auto& operand : instruction.operands)
			{
				if (operand.type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					operand.indices[0].value.uint32 += first_temp;
				}
				else if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT)
				{
					operand.indices[0].value.uint32 = inputs.at(operand.indices[0].value.uint32);
				}
				else if (operand.type == D3D10_SB_OPERAND_TYPE_OUTPUT)
				{
					operand.indices[0].value.uint32 = 1;
				}
			}

			moved.emplace_back(std::move(instruction));
		}

		auto& instructions = stage.instructions();
		dxbc::check_single_return(instructions, "scene pass");
		instructions.insert(instructions.end() - 1, moved.begin(), moved.end());
		stage.program.add_output("SV_TARGET", 1, "xyzw", 1, alys::shader::TARGET, alys::shader::format_float, "xyzw");
		stage.declare([](auto& a)
		{
			a.dcl_output(asm_::o(1).select("xyzw"));
		});
	}

	void convert_outputs(shader_stage& stage, const pixel_options& options)
	{
		if (!options.exposed)
		{
			return;
		}

		const auto temp = add_temps(stage.instructions(), 1);
		const auto color = asm_::r(temp);
		for (auto& instruction : stage.instructions())
		{
			if (!dxbc::is_declaration(instruction) && dxbc::writes_operand(instruction, D3D10_SB_OPERAND_TYPE_OUTPUT, 0))
			{
				instruction.operands[0] = dxbc::as_temp(instruction.operands[0], temp);
			}
		}

		rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
			{
				return false;
			}

			a.mul(color.select("xyz"), color.select("xyzx"), constant_operand({IW8_BUFFER_SCENE, SCENE_ROW_EXPOSURE}).select("xxxx"));
			a.min(asm_::o(0).select("xyz"), color.select("xyzx"), asm_::l(32255.0f, 32255.0f, 32255.0f, 0.0f));
			a.mov(asm_::o(0).select("w"), color.select("w"));
			a.ret();
			return true;
		});
	}

	void convert_interface_output(shader_stage& stage) // IW8 encodes the interface for the display
	{
		const auto temp = add_temps(stage.instructions(), 5);
		const auto color = asm_::r(temp);
		const auto linear = asm_::r(temp + 1);
		const auto scaled = asm_::r(temp + 2);
		const auto numerator = asm_::r(temp + 3);
		const auto mode = asm_::r(temp + 4);
		const auto transform = constant_operand({IW8_BUFFER_PER_OBJECT, 0});
		const auto lut = asm_::t(LOCAL_SLOT_OUTPUT_LUT);
		const auto sampler = asm_::s(IW8_SAMPLER_LINEAR_CLAMP);
		const auto literal = [](const float value)
		{
			return asm_::l(value, value, value, 0.0f);
		};

		for (auto& instruction : stage.instructions())
		{
			if (!dxbc::is_declaration(instruction) && dxbc::writes_operand(instruction, D3D10_SB_OPERAND_TYPE_OUTPUT, 0))
			{
				instruction.operands[0] = dxbc::as_temp(instruction.operands[0], temp);
			}
		}

		stage.object_constant = target::CONST_SRC_CODE_HDR_OUTPUT_TRANSFORM;
		stage.resources.emplace(LOCAL_SLOT_OUTPUT_LUT, resource_binding{target::MTL_ARG_CODE_TEXTURE, CODE_TEXTURE_OUTPUT_LUT});
		stage.declare([&](auto& a)
		{
			a.dcl_resource(lut, asm_::texture3d, dxbc::float4_type);
			a.dcl_sampler(sampler);
		});

		rewrite(stage.instructions(), [&](auto& a, const instruction_t& instruction)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
			{
				return false;
			}

			const auto apply_range = [&](const alys::shader::operand_proxy::with_components& source)
			{
				a.mad(color.select("xyz"), source, transform.select("zzzz"), transform.select("wwww"));
			};

			a.and_(mode.select("xy"), transform.select("xxxx"), dxbc::uint_literals(127, 128, 0, 0));
			a.ieq(mode.select("z"), mode.select("x"), dxbc::uint_literal(3));
			a.if_nz(mode.select("z"));
			a.if_nz(mode.select("y"));
			a.mad(linear.select("xyz"), color.select("xyzx"), literal(0.96875f), literal(0.015625f));
			a.set_resource_dimension(asm_::texture3d);
			a.set_resource_return_type(asm_::t_float, asm_::t_float, asm_::t_float, asm_::t_float);
			a.sample_l_indexable(color.select("xyz"), linear.select("xyzx"), lut.select("xyzw"), sampler, asm_::l(0.0f));
			a.else_();
			a.max(linear.select("xyz"), color.select("xyzx"), literal(0.0f));
			a.log(linear.select("xyz"), linear.select("xyzx"));
			a.mul(linear.select("xyz"), linear.select("xyzx"), literal(2.4f));
			a.exp(linear.select("xyz"), linear.select("xyzx"));
			a.dp3(scaled.select("x"), linear.select("xyzx"), asm_::l(0.6274f, 0.3293f, 0.0433f, 0.0f)); // BT.709 to BT.2020
			a.dp3(scaled.select("y"), linear.select("xyzx"), asm_::l(0.0691f, 0.9195f, 0.0114f, 0.0f));
			a.dp3(scaled.select("z"), linear.select("xyzx"), asm_::l(0.0164f, 0.088f, 0.8956f, 0.0f));
			a.mul(linear.select("xyz"), scaled.select("xyzx"), transform.select("yyyy"));
			a.mul(scaled.select("xyz"), linear.select("xyzx"), literal(0.01f));
			a.mad(numerator.select("xyz"), linear.select("xyzx"), literal(5330.957520f), literal(47438308.0f));
			for (const auto value : {29063622.0f, 575216.75f, 383.091034f, 0.000488f})
			{
				a.mad(numerator.select("xyz"), scaled.select("xyzx"), numerator.select("xyzx"), literal(value));
			}

			a.mad(linear.select("xyz"), linear.select("xyzx"), literal(663913.5625f), literal(81884528.0f));
			for (const auto value : {4182885.0f, 10668.404297f, 1.0f})
			{
				a.mad(linear.select("xyz"), scaled.select("xyzx"), linear.select("xyzx"), literal(value));
			}

			a.div(linear.select("xyz"), numerator.select("xyzx"), linear.select("xyzx"));
			apply_range(linear.select("xyzx"));
			a.endif();
			a.else_();
			a.ieq(mode.select("z"), mode.select("x"), dxbc::uint_literal(4));
			a.if_nz(mode.select("z"));
			a.ge(mode.select("xyz"), literal(0.04045f), color.select("xyzx"));
			a.mul(linear.select("xyz"), color.select("xyzx"), literal(0.077399f));
			a.mad(scaled.select("xyz"), color.select("xyzx"), literal(0.947867f), literal(0.052133f));
			a.log(scaled.select("xyz"), scaled.select("xyzx"));
			a.mul(scaled.select("xyz"), scaled.select("xyzx"), literal(2.4f));
			a.exp(scaled.select("xyz"), scaled.select("xyzx"));
			a.movc(color.select("xyz"), mode.select("xyzx"), linear.select("xyzx"), scaled.select("xyzx"));
			a.else_();
			a.ieq(mode.select("z"), mode.select("x"), dxbc::uint_literal(0));
			a.if_nz(mode.select("z"));
			apply_range(color.select("xyzx"));
			a.endif();
			a.endif();
			a.endif();
			a.mov(asm_::o(0).select("xyzw"), color.select("xyzw"));
			a.ret();
			return true;
		});
	}

	void write_prepass(shader_stage& stage, const std::uint32_t input, const prepass_options& options)
	{
		const auto temp = add_temps(stage.instructions(), 1);
		const auto work = add_temps(stage.instructions(), 2);
		const auto normal = asm_::r(temp);
		auto& instructions = stage.instructions();
		std::erase_if(instructions, [](const instruction_t& instruction)
		{
			return !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT;
		});

		auto& outputs = stage.program.get_signatures()[alys::shader::chunk_osgn];
		outputs.clear();
		const auto moving = options.motion != model_motion::none;
		const auto front_face = input + (moving ? 3 : 1);
		const auto velocity = moving || options.object_id;
		if (velocity)
		{
			stage.program.add_output("SV_TARGET", 0, "xyzw", 0, alys::shader::TARGET, alys::shader::format_float, "");
			stage.declare([&](auto& a)
			{
				a.dcl_output(asm_::o(0).select("xyzw"));
			});
		}

		stage.program.add_output("SV_TARGET", 1, "x", 1, alys::shader::TARGET, alys::shader::format_uint, "yzw");
		stage.program.add_input("NORMAL", 0, "xyz", input, alys::shader::NONE, alys::shader::format_float, "xyz");
		for (auto i = 0u; moving && i < 2; i++)
		{
			stage.program.add_input("TEXCOORD", 14 + i, "xyzw", input + 1 + i, alys::shader::NONE, alys::shader::format_float, "xyw");
			stage.declare([&](auto& a)
			{
				a.dcl_input_ps(asm_::v(input + 1 + i).select("xyw"), asm_::linear);
			});
		}

		stage.program.add_input("SV_IsFrontFace", 0, "x", front_face, alys::shader::FFACE, alys::shader::format_uint, "x");
		stage.declare([&](auto& a)
		{
			a.dcl_input_ps(asm_::v(input).select("xyz"), asm_::linear);
			a.dcl_input_ps_sgv(asm_::v(front_face).select("x"), asm_::is_front_face, asm_::constant);
			a.dcl_output(asm_::o(1).select("x"));
		});

		rewrite(instructions, [&](auto& a, const instruction_t& instruction)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
			{
				return false;
			}

			if (velocity)
			{
				emit_velocity(a, input + 1, work, options);
			}

			a.movc(normal.select("w"), asm_::v(front_face).select("x"), asm_::l(1.0f), asm_::l(-1.0f));
			a.mul(normal.select("xyz"), asm_::v(input).select("xyzx"), normal.select("wwww"));
			a.dp3(normal.select("w"), normal.select("xyzx"), normal.select("xyzx"));
			a.rsq(normal.select("w"), normal.select("w"));
			a.mul(normal.select("xyz"), normal.select("xyzx"), normal.select("wwww"));
			a.mad_sat(normal.select("xyz"), normal.select("xyzx"), asm_::l(0.5f, 0.5f, 0.5f, 0.0f), asm_::l(0.5f, 0.5f, 0.5f, 0.0f));
			a.mul(normal.select("xyz"), normal.select("xyzx"), asm_::l(1023.0f, 1023.0f, 1023.0f, 0.0f));
			a.ftou(normal.select("xyz"), normal.select("xyzx"));
			a.ishl(normal.select("yz"), normal.select("yyzy"), dxbc::uint_literals(0, 10, 20, 0));
			a.or_(normal.select("x"), normal.select("x"), normal.select("y"));
			a.or_(asm_::o(1).select("x"), normal.select("x"), normal.select("z"));
			a.ret();
			return true;
		});
	}

	shader_stage make_prepass_pixel()
	{
		shader_stage stage{.flag = target::MTL_SHADER_STAGE_PS, .name = "iw7_prepass_ps", .program = {alys::shader::pixelshader}};
		stage.program.add_input("SV_POSITION", 0, "xyzw", 0, alys::shader::POS, alys::shader::format_float, "");
		auto a = stage.program.get_assembler();
		a.dcl_globalFlags(asm_::refactoring_allowed);
		a.ret();
		return stage;
	}
}
