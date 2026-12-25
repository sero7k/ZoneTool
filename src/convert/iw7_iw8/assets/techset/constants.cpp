#include <std_include.hpp>

#include "../../include.hpp"
#include "constants.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	namespace
	{
		alys::shader::operand_proxy scene(const std::uint32_t row)
		{
			return constant_operand({IW8_BUFFER_SCENE, row});
		}

		alys::shader::operand_proxy stable(const std::uint32_t row)
		{
			return constant_operand({IW8_BUFFER_STABLE, row});
		}

		std::optional<std::uint32_t> find_scene_row(const std::uint32_t source)
		{
			switch (source)
			{
			case CONST_SRC_CODE_SUN_LIGHT_DIR:
				return SCENE_ROW_SUN_DIRECTION;
			case CONST_SRC_CODE_SUN_LIGHT_COLOR_AND_UV:
				return SCENE_ROW_SUN_COLOR;
			case CONST_SRC_CODE_PREV_EYEPOSITION_TRANSFORM:
				return SCENE_ROW_REFLECTION_CAMERA;
			case CONST_SRC_CODE_VOLUMETRIC_DEPTH:
				return SCENE_ROW_VOLUMETRIC_DEPTH;
			case CONST_SRC_CODE_VOLUMETRIC_DEPTH_RCP:
				return SCENE_ROW_VOLUMETRIC_DEPTH_RCP;
			case CONST_SRC_CODE_FRUSTUM_GRID_CLUSTER_SIZE:
				return SCENE_ROW_CLUSTER_TILES;
			case CONST_SRC_CODE_DISTORTION_SAMPLE_LIMITS_PS:
				return SCENE_ROW_DISTORTION_LIMITS;
			case CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_FAR:
			case CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_DISTANT:
			case CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_TRANS:
				return SCENE_ROW_SUN_CASCADE_PARTITIONS + source - CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_FAR;
			case CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_NEAR:
			case CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_FAR:
			case CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_DISTANT:
			case CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_TRANS:
				return SCENE_ROW_SUN_CASCADE_OFFSETS + source - CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_NEAR;
			case CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_NEAR:
			case CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_FAR:
			case CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_DISTANT:
			case CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_TRANS:
				return SCENE_ROW_SUN_CASCADE_BLENDS + source - CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_NEAR;
			case CONST_SRC_CODE_SUN_SHADOWMAP_SIZE:
				return SCENE_ROW_SUN_CASCADE_SIZE;
			case CONST_SRC_CODE_CLOUD_SHADOW_LOOKUP_MATRIX_R0:
			case CONST_SRC_CODE_CLOUD_SHADOW_LOOKUP_MATRIX_R1:
			case CONST_SRC_CODE_CLOUD_SHADOW_PARAMS:
				return SCENE_ROW_CLOUD_SHADOW + source - CONST_SRC_CODE_CLOUD_SHADOW_LOOKUP_MATRIX_R0;
			case CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX:
			case CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX + 1:
			case CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX + 2:
				return SCENE_ROW_SUN_CASCADE_MATRIX + source - CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX;
			default:
				return {};
			}
		}

		std::optional<literal_row> find_literal_row(const std::uint32_t source, const bool fogged)
		{
			switch (source)
			{
			case CONST_SRC_CODE_LIGHTING_SCALE:
				return float_row(1.0f, 1.0f, 1.0f, 1.0f);
			case CONST_SRC_CODE_SHADER_LOD_SCALE:
				return float_row(20.0f, -4.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_REFLECTION_PROBE_NORMALIZE_PARAMS:
				return float_row(0.0f, 65504.0f, 0.0f, 0.0f); // the probe image is normalized
			case CONST_SRC_CODE_STATIC_SUN_SHADOW_PENUMBRA:
				return float_row(0.01f, 0.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_MATERIAL_COLOR:
				return float_row(1.0f, 1.0f, 1.0f, 0.0f);
			case CONST_SRC_CODE_CLIP_SPACE_LOOKUP_SCALE_AND_OFFSET:
				return float_row(0.5f, -0.5f, 0.5f, 0.5f);
			case CONST_SRC_CODE_CLIP_SPACE_LOOKUP_SCALE:
				return float_row(0.5f, -0.5f, 0.0f, 1.0f);
			case CONST_SRC_CODE_CLIP_SPACE_LOOKUP_OFFSET:
				return float_row(0.5f, 0.5f, 0.0f, 0.0f);
			case CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_NEAR:
			case CONST_SRC_CODE_SUN_SHADOWMAP_FILTER_RADIUS:
			case CONST_SRC_CODE_SUN_HEIGHTFIELD_PARAMS:
			case CONST_SRC_CODE_STATIC_SUN_SHADOW_PARAMS0:
			case CONST_SRC_CODE_STATIC_SUN_SHADOW_PARAMS1:
			case CONST_SRC_CODE_STATIC_SUN_SHADOW_PARAMS2:
			case CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX + 3:
			case CONST_SRC_CODE_ENTITY_ID:
			case CONST_SRC_CODE_FOG_HEIGHT:
			case CONST_SRC_CODE_RIM_LIGHT_PARAMS: // no rim in IW8
				return literal_row{};
			case CONST_SRC_CODE_SSR_CLIP_TO_FADE_SCALE_OFFSET_PS:
				return float_row(1.0f, 1.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_ZPLANES:
				return float_row(4.0f, 0.0f, 1.0f, 0.0f);
			case CONST_SRC_CODE_DUST_SHADER_DIRECTION: // TODO: the vision has no dust in IW8
				return float_row(0.0f, 0.0f, 1.0f, 1.0f);
			case CONST_SRC_CODE_DUST_SHADER_TANGENT:
				return float_row(1.0f, 0.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_DUST_SHADER_BINORMAL:
				return float_row(0.0f, 1.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_DUST_SHADER_TILING:
				return float_row(0.1f, 0.0f, 0.5f, 1.0f); // intensity 0
			default:
				break;
			}

			if (fogged)
			{
				switch (source) // the reflections of blended surfaces use the scene of this frame
				{
				case CONST_SRC_CODE_PREV_EYEPOSITION_TRANSFORM:
					return literal_row{};
				case CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_FADE:
					return float_row(1.0f, 0.0f, 0.0f, 0.0f);
				default:
					return {};
				}
			}

			switch (source)
			{
			case CONST_SRC_CODE_FOG:
				return float_row(0.0f, 1.0f, 0.0f, 0.0f);
			case CONST_SRC_CODE_FOG_SUN_DIR:
				return float_row(0.0f, 0.0f, 1.0f, 0.0f);
			case CONST_SRC_CODE_FOG_COLOR:
			case CONST_SRC_CODE_FOG_SUN_CONSTS:
			case CONST_SRC_CODE_FOG_SUN_COLOR:
				return literal_row{};
			default:
				return {};
			}
		}

		void emit_constant(alys::shader::assembler& a, shader_stage& stage, const std::uint32_t source, const std::uint32_t temp, const bool fogged)
		{
			const auto value = asm_::r(temp);
			const auto ln2 = 0.693147f;
			switch (source)
			{
			case CONST_SRC_CODE_GAMETIME:
				a.mov(value.select("xyzw"), stable(STABLE_ROW_GAME_TIME).select("xyzw"));
				break;
			case CONST_SRC_CODE_EYEOFFSET:
				a.mov(value.select("xyzw"), stable(STABLE_ROW_CAMERA_POSITION).select("xyzw"));
				break;
			case CONST_SRC_CODE_WORLD_MATRIX_EYE_OFFSET:
				a.itof(value.select("xyzw"), stable(STABLE_ROW_CAMERA_OFFSET).select("xyzw"));
				a.mul(value.select("xyz"), value.select("xyzx"), asm_::l(1.0f / 4096.0f, 1.0f / 4096.0f, 1.0f / 4096.0f, 0.0f));
				break;
			case CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_FADE:
				a.mov_sat(value.select("xyzw"), scene(SCENE_ROW_REFLECTION_FADE).select("xyzw")); // above 1 after the fade-in
				break;
			case CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX:
			case CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX + 1:
			case CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX + 2:
			case CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX + 3:
				a.mov(value.select("xyzw"), stable(STABLE_ROW_VIEW_PROJECTION + source - CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX).select("xyzw"));
				break;
			case CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0:
			case CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R1:
			case CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R2:
			case CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R3:
				if (!fogged)
				{
					a.mov(value.select("xyzw"), scene(SCENE_ROW_REFLECTION_PROJECTION + source - CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0).select("xyzw"));
					break;
				}

				for (auto i = 0u; i < 4; i++)
				{
					const std::string component(4, "xyzw"[source - CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0]);
					a.mov(value.select(std::string(1, "xyzw"[i])), stable(STABLE_ROW_VIEW_PROJECTION + i).select(component));
				}
				break;
			case CONST_SRC_CODE_RENDER_TARGET_SIZE:
				a.mul(value.select("zw"), stable(STABLE_ROW_RENDER_TARGET_SIZE).select("zzzw"), stable(STABLE_ROW_RESOLUTION_SCALE).select("xxxx"));
				a.mov(value.select("x"), scene(SCENE_ROW_SCREEN_SIZE).select("x"));
				a.div(value.select("y"), asm_::l(1.0f), value.select("w"));
				break;
			case CONST_SRC_CODE_MSAA_PARAMS:
				a.mov(value.select("xzw"), asm_::l(1.0f, 0.0f, 0.0f, 0.0f));
				a.mov(value.select("y"), scene(SCENE_ROW_MIP_BIAS).select("y"));
				break;
			case CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS:
				a.mov(value.select("xy"), scene(SCENE_ROW_CLUSTER_WORDS).select("xyxx"));
				a.add(value.select("zw"), scene(SCENE_ROW_CLUSTER_TILES).select("xxxy"), scene(SCENE_ROW_CLUSTER_OFFSET).select("xxxy"));
				a.add(value.select("zw"), value.select("zzzw"), asm_::l(0.0f, 0.0f, -1.0f, -1.0f));
				break;
			case CONST_SRC_CODE_TONEMAP_PARMS:
				a.div(value.select("x"), asm_::l(1.0f), scene(SCENE_ROW_EXPOSURE).select("x"));
				a.mov(value.select("yzw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				break;
			case CONST_SRC_CODE_FOG:
				a.mov(value.select("xz"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.mov(value.select("y"), scene(SCENE_ROW_FOG_SUN_COLOR).select("w"));
				a.mul(value.select("w"), scene(SCENE_ROW_FOG_SUN_DIRECTION).select("w"), scene(SCENE_ROW_FOG_DENSITY).select("x"));
				a.mul(value.select("w"), value.select("w"), asm_::l(-ln2));
				break;
			case CONST_SRC_CODE_FOG_SUN_CONSTS:
				a.mul(value.select("xw"), scene(SCENE_ROW_FOG_DENSITY).select("yyyx"), asm_::l(-ln2, 0.0f, 0.0f, -ln2));
				a.div(value.select("y"), scene(SCENE_ROW_FOG_SUN_FADE).select("y").neg(), scene(SCENE_ROW_FOG_SUN_FADE).select("x"));
				a.ne(value.select("z"), scene(SCENE_ROW_FOG_SUN_FADE).select("x"), asm_::l(0.0f));
				a.and_(value.select("y"), value.select("y"), value.select("z"));
				a.mov(value.select("z"), scene(SCENE_ROW_FOG_SUN_FADE).select("x"));
				break;
			case CONST_SCR_CODE_HDR_SKY_INTENSITY:
				a.mov(value.select("xyzw"), constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, sky_color_scale_name)}).select("xyzw"));
				break;
			case CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R0:
			case CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R1:
			case CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R2:
				a.mov(value.select("xyzw"), constant_operand({IW8_BUFFER_MATERIAL, add_material_constant(stage, sky_rotation_names[source - CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R0])}).select("xyzw"));
				break;
			case CONST_SRC_CODE_FOG_SUN_DIR:
				a.mov(value.select("xyzw"), scene(SCENE_ROW_FOG_SUN_DIRECTION).select("xyzw"));
				break;
			case CONST_SRC_CODE_FOG_SUN_COLOR:
				a.mov(value.select("xyzw"), scene(SCENE_ROW_FOG_SUN_COLOR).select("xyzw"));
				break;
			case CONST_SRC_CODE_FOG_COLOR:
				a.mov(value.select("xyzw"), scene(SCENE_ROW_FOG_COLOR).select("xyzw"));
				break;
			default:
				throw std::runtime_error(utils::string::va("code constant %u has no IW8 value", source));
			}
		}

		void select_atmosphere(alys::shader::assembler& a, const std::uint32_t source, const std::uint32_t temp, const std::uint32_t atmosphere)
		{
			const auto value = asm_::r(temp);
			const auto result = asm_::r(atmosphere);
			const auto mode = asm_::r(atmosphere + 1);
			switch (source)
			{
			case CONST_SRC_CODE_FOG:
				a.movc(value.select("y"), mode.select("x"), result.select("w"), value.select("y"));
				a.movc(value.select("w"), mode.select("x"), asm_::l(-1000.0f), value.select("w"));
				break;
			case CONST_SRC_CODE_FOG_SUN_CONSTS:
				a.movc(value.select("xyzw"), mode.select("xxxx"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f), value.select("xyzw"));
				break;
			case CONST_SRC_CODE_FOG_SUN_COLOR:
			case CONST_SRC_CODE_FOG_COLOR:
				a.movc(value.select("xyz"), mode.select("xxxx"), result.select("xyzx"), value.select("xyzx"));
				break;
			default:
				break;
			}
		}

		void convert_row(shader_stage& stage, const constant_row& constant, const std::uint32_t source, const bool fogged, const std::optional<std::uint32_t> atmosphere)
		{
			auto& instructions = stage.instructions();
			if (const auto literal = find_literal_row(source, fogged))
			{
				replace_constant(instructions, constant, *literal);
				return;
			}

			const auto temp = add_temps(instructions, 1);
			redirect_constant(instructions, constant, temp);
			stage.add_prologue([&](auto& a)
			{
				if (const auto row = find_scene_row(source))
				{
					a.mov(asm_::r(temp).select("xyzw"), scene(*row).select("xyzw"));
				}
				else
				{
					emit_constant(a, stage, source, temp, fogged);
				}

				if (atmosphere)
				{
					select_atmosphere(a, source, temp, *atmosphere);
				}
			});
		}

		literal_row read_literal(const MaterialShaderArgument& arg)
		{
			literal_row values;
			std::memcpy(values.data(), arg.u.literalConst, sizeof(values));
			return values;
		}
	}

	void convert_constants(shader_stage& stage, const bool fogged, const std::optional<std::uint32_t> atmosphere)
	{
		const auto usage = collect_usage(stage.instructions());
		for (const auto& [group, arg] : stage.source_args)
		{
			if (arg.type == MTL_ARG_MATERIAL_CONST)
			{
				stage.material_constants.emplace(arg.dest, arg.u.nameHash);
			}
		}

		for (const auto& [group, arg] : stage.source_args)
		{
			if (arg.type == MTL_ARG_LITERAL_CONST)
			{
				replace_constant(stage.instructions(), {group, arg.dest}, read_literal(arg));
				continue;
			}

			const auto rows = usage.rows.find(group);
			if (arg.type != MTL_ARG_CODE_CONST || rows == usage.rows.end())
			{
				continue;
			}

			for (auto row = 0u; row < arg.u.codeConst.rowCount; row++)
			{
				if (rows->second.contains(arg.dest + row))
				{
					convert_row(stage, {group, arg.dest + row}, arg.u.codeConst.index + arg.u.codeConst.firstRow + row, fogged, atmosphere);
				}
			}
		}
	}
}
