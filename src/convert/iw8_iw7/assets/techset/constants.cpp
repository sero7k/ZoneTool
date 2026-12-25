#include <std_include.hpp>

#include "../../include.hpp"
#include "constants.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
		std::optional<literal_row> find_literal_row(const std::uint32_t row)
		{
			switch (row)
			{
			case SCENE_ROW_COLOR_SCALE:
			case SCENE_ROW_EXPOSURE:
			case SCENE_ROW_LIGHTING_SCALE:
			case SCENE_ROW_OCCLUSION:
			case SCENE_ROW_LIGHTMAP_ATLAS:
			case 185: // cards keep their axis
			case SCENE_ROW_SUN_CASCADE_NEAR_WEIGHT:
			case SCENE_ROW_VIEW_FADE:
			case SCENE_ROW_REFLECTION_MODE:
				return float_row(1.0f, 1.0f, 1.0f, 1.0f);
			case SCENE_ROW_SCOPE_DISTORTION: // no distortion
				return float_row(0.0f, 0.0f, 1.0f, 0.0f);
			case SCENE_ROW_FLARE_FADE: // no exposure fade
				return float_row(-32.0f, 0.0f, 0.0f, 0.0f);
			case SCENE_ROW_SMOKE_DEPTH:
				return float_row(32768.0f, 0.0f, 1.0f, 1.0f);
			case SCENE_ROW_SCENE_LIMITS:
				return float_row(0.0f, 0.0f, 1.0f, 1.0f);
			case SCENE_ROW_SUN_CASCADE_FADE:
				return float_row(8.0f, 8.0f, 8.0f, 8.0f);
			case 0: // debug views
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 58:
			case SCENE_ROW_DITHER:
			case SCENE_ROW_OCCLUDER:
			case SCENE_ROW_OCCLUDER + 1:
			case SCENE_ROW_CONTACT_SHADOW_STEPS: // no contact shadows in IW7
			case SCENE_ROW_CONTACT_SHADOW:
			case SCENE_ROW_REFLECTION_PROJECTION: // TODO: screen space reflections
			case SCENE_ROW_REFLECTION_PROJECTION + 1:
			case SCENE_ROW_REFLECTION_PROJECTION + 2:
			case SCENE_ROW_REFLECTION_PROJECTION + 3:
			case SCENE_ROW_REFLECTION_PROJECTION + 4:
			case SCENE_ROW_REFLECTION_PROJECTION + 5:
			case SCENE_ROW_SUN_CASCADE_RANGE:
			case SCENE_ROW_SUN_TILE_MATRIX:
			case SCENE_ROW_SUN_TILE_MATRIX + 1:
			case SCENE_ROW_SUN_TILE_MATRIX + 2:
			case SCENE_ROW_FOG_HEIGHT: // TODO: height fog of IW7
			case SCENE_ROW_NEAR_FADE:
			case SCENE_ROW_DEBUG_ALPHA:
			case SCENE_ROW_CLUSTER_TILES: // the probe masks hold one cell
			case SCENE_ROW_CLUSTER_OFFSET:
			case SCENE_ROW_SUN_TILES:
			case SCENE_ROW_FRUSTUM:
			case SCENE_ROW_FRUSTUM + 1:
			case 107:
			case 109: // light type overlay
			case 189:
			case 191:
			case 192:
			case 193:
			case 194: // light grid of the world
				return literal_row{};
			default:
				return row >= SCENE_ROW_ATMOSPHERE && row <= SCENE_ROW_ATMOSPHERE_END ? std::optional(literal_row{}) : std::nullopt; // no atmospheric fog in IW7
			}
		}

		std::optional<std::uint32_t> find_code_constant(const std::uint32_t row)
		{
			switch (row)
			{
			case SCENE_ROW_SUN_DIRECTION:
				return target::CONST_SRC_CODE_SUN_LIGHT_DIR;
			case SCENE_ROW_SUN_COLOR:
				return target::CONST_SRC_CODE_SUN_LIGHT_COLOR_AND_UV;
			case SCENE_ROW_VOLUMETRIC_DEPTH:
				return target::CONST_SRC_CODE_VOLUMETRIC_DEPTH;
			case SCENE_ROW_VOLUMETRIC_DEPTH_RCP:
				return target::CONST_SRC_CODE_VOLUMETRIC_DEPTH_RCP;
			case SCENE_ROW_DISTORTION_LIMITS:
				return target::CONST_SRC_CODE_DISTORTION_SAMPLE_LIMITS_PS;
			case SCENE_ROW_SUN_CASCADE_PARTITIONS:
			case SCENE_ROW_SUN_CASCADE_PARTITIONS + 1:
			case SCENE_ROW_SUN_CASCADE_PARTITIONS + 2:
				return target::CONST_SRC_CODE_SUNSHADOW_SWITCH_PARTITION_FAR + row - SCENE_ROW_SUN_CASCADE_PARTITIONS;
			case SCENE_ROW_SUN_CASCADE_OFFSETS:
			case SCENE_ROW_SUN_CASCADE_OFFSETS + 1:
			case SCENE_ROW_SUN_CASCADE_OFFSETS + 2:
			case SCENE_ROW_SUN_CASCADE_OFFSETS + 3:
				return target::CONST_SRC_CODE_SUNSHADOW_EYE_OFFSET_NEAR + row - SCENE_ROW_SUN_CASCADE_OFFSETS;
			case SCENE_ROW_SUN_CASCADE_BLENDS:
			case SCENE_ROW_SUN_CASCADE_BLENDS + 1:
			case SCENE_ROW_SUN_CASCADE_BLENDS + 2:
			case SCENE_ROW_SUN_CASCADE_BLENDS + 3:
				return target::CONST_SRC_CODE_SUNSHADOW_BLEND_SCALE_NEAR + row - SCENE_ROW_SUN_CASCADE_BLENDS;
			case SCENE_ROW_SUN_CASCADE_SIZE:
				return target::CONST_SRC_CODE_SUN_SHADOWMAP_SIZE;
			case SCENE_ROW_SUN_CASCADE_MATRIX:
			case SCENE_ROW_SUN_CASCADE_MATRIX + 1:
			case SCENE_ROW_SUN_CASCADE_MATRIX + 2:
				return target::CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX + row - SCENE_ROW_SUN_CASCADE_MATRIX;
			case SCENE_ROW_SKY_ROTATION:
			case SCENE_ROW_SKY_ROTATION + 1:
			case SCENE_ROW_SKY_ROTATION + 2:
				return target::CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R0 + row - SCENE_ROW_SKY_ROTATION;
			case SCENE_ROW_SCENE_PROJECTION:
			case SCENE_ROW_SCENE_PROJECTION + 1:
			case SCENE_ROW_SCENE_PROJECTION + 2:
			case SCENE_ROW_SCENE_PROJECTION + 3:
				return target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX + row - SCENE_ROW_SCENE_PROJECTION;
			case SCENE_ROW_FOG_COLOR:
				return target::CONST_SRC_CODE_FOG_COLOR;
			case SCENE_ROW_CLOUD_SHADOW:
			case SCENE_ROW_CLOUD_SHADOW + 1:
			case SCENE_ROW_CLOUD_SHADOW + 2:
				return target::CONST_SRC_CODE_CLOUD_SHADOW_LOOKUP_MATRIX_R0 + row - SCENE_ROW_CLOUD_SHADOW;
			default:
				return {};
			}
		}

		void select_simple_fog(instruction_list& instructions)
		{
			for (auto& instruction : instructions)
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && !is_declaration(instruction) && operand.indices[0].value.uint32 == IW8_BUFFER_SCENE
						&& operand.indices[1].value.uint32 == SCENE_ROW_FOG_SUN_FADE && operand.components.names[0] == D3D10_SB_4_COMPONENT_Z)
					{
						operand = asm_::l(-1.0f);
					}
				}
			}
		}

		void emit_constant(alys::shader::assembler& a, const std::uint32_t row, const std::uint32_t temp, const std::optional<std::uint32_t> position_input,
			const std::optional<std::uint32_t> screen_input)
		{
			const auto value = asm_::r(temp);
			switch (row)
			{
			case SCENE_ROW_EXPOSURE_COMPENSATION:
				a.mov(value.select("x"), code_constant(target::CONST_SRC_CODE_TONEMAP_PARMS).select("x"));
				a.mov(value.select("yzw"), asm_::l(0.0f, 0.0f, 1.0f, 0.0f));
				break;
			case SCENE_ROW_CLUSTER_WORDS:
				a.mov(value.select("xyzw"), dxbc::uint_literals(0, 0, 2, 0));
				a.mov(value.select("x"), code_constant(target::CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS).select("x"));
				break;
			case SCENE_ROW_SCREEN_SIZE:
				a.mov(value.select("xyzw"), code_constant(target::CONST_SRC_CODE_RENDER_TARGET_SIZE).select("xyzw"));
				break;
			case SCENE_ROW_FRUSTUM + 2: // the camera relative position divided by the depth
				if (!position_input || !screen_input)
				{
					throw std::runtime_error("shader needs a position input");
				}

				a.div(value.select("xyz"), asm_::v(*position_input).select("xyzx"), asm_::v(*screen_input).select("wwww"));
				a.mov(value.select("w"), asm_::l(0.0f));
				break;
			case SCENE_ROW_PROBE_LERP:
				a.mov(value.select("x"), code_constant(target::CONST_SRC_CODE_SHADER_LOD_SCALE).select("x").neg());
				a.add(value.select("y"), code_constant(target::CONST_SRC_CODE_SHADER_LOD_SCALE).select("y").neg(), asm_::l(1.0f));
				a.mov(value.select("zw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				break;
			case SCENE_ROW_MIP_BIAS:
				a.mov(value.select("xyzw"), asm_::l(1.0f, 0.0f, 0.0f, 0.0f));
				a.mov(value.select("y"), code_constant(target::CONST_SRC_CODE_MSAA_PARAMS).select("y"));
				break;
			case SCENE_ROW_VIEW_SCALE:
				for (auto i = 0u; i < 2; i++)
				{
					const auto axis = code_constant(target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX + i).select("xyzx");
					a.dp3(value.select(alys::shader::component_z + i), axis, axis);
				}

				a.rsq(value.select("zw"), value.select("zzzw"));
				a.mov(value.select("w"), value.select("w").neg());
				a.add(value.select("xy"), value.select("zwzz"), value.select("zwzz"));
				break;
			case SCENE_ROW_FOG_SUN_DIRECTION: // w: start distance
				a.ne(value.select("w"), code_constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("w"), asm_::l(0.0f));
				a.div(value.select("x"), code_constant(target::CONST_SRC_CODE_FOG).select("w"), code_constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("w"));
				a.and_(value.select("w"), value.select("w"), value.select("x"));
				a.mov(value.select("xyz"), code_constant(target::CONST_SRC_CODE_FOG_SUN_DIR).select("xyzx"));
				break;
			case SCENE_ROW_FOG_DENSITY:
				a.mul(value.select("xyzw"), code_constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("wxww"), asm_::l(-1.442695f, -1.442695f, 0.0f, 0.0f));
				break;
			case SCENE_ROW_FOG_SUN_COLOR:
				a.mov(value.select("xyz"), code_constant(target::CONST_SRC_CODE_FOG_SUN_COLOR).select("xyzx"));
				a.mov(value.select("w"), code_constant(target::CONST_SRC_CODE_FOG).select("y"));
				break;
			case SCENE_ROW_FOG_SUN_FADE:
				a.mov(value.select("x"), code_constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("z"));
				a.mul(value.select("y"), code_constant(target::CONST_SRC_CODE_FOG_SUN_CONSTS).select("y").neg(), value.select("x"));
				a.mov(value.select("zw"), asm_::l(0.0f, 0.0f, -1.0f, 0.0f));
				break;
			case SCENE_ROW_VOLUMETRIC_SIZE_RCP:
				a.resinfo_rcpFloat(value.select("yz"), dxbc::uint_literal(0), asm_::t(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER)).select("xxyz"));
				a.mov(value.select("xw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				break;
			case SCENE_ROW_VOLUMETRIC_SIZE:
				a.resinfo(value.select("xy"), dxbc::uint_literal(0), asm_::t(code_slot(target::TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER)).select("xyzw"));
				a.mov(value.select("zw"), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				break;
			default:
				throw std::runtime_error(utils::string::va("scene constant row %u has no IW7 value", row));
			}
		}
	}

	void replace_known_constants(shader_stage& stage)
	{
		replace_stable_constant(stage, CONST_SRC_CODE_CAMERA_POSITION, target::CONST_SRC_CODE_EYEOFFSET);
		replace_stable_constant(stage, CONST_SRC_CODE_GAME_TIME, target::CONST_SRC_CODE_GAMETIME);
		replace_stable_constant(stage, CONST_SRC_CODE_RENDER_TARGET_SIZE, target::CONST_SRC_CODE_RENDER_TARGET_SIZE);
		replace_stable_constant(stage, CONST_SRC_CODE_RESOLUTION_SCALE, float_row(1.0f, 0.0f, 0.0f, 1.0f)); // z: mip

		auto& instructions = stage.instructions();
		for (const auto matrix : {CONST_SRC_CODE_VIEW_MATRIX, CONST_SRC_CODE_VIEW_PROJECTION_MATRIX, CONST_SRC_CODE_SCENE_VIEW_PROJECTION_MATRIX})
		{
			const auto row = find_stable_row(stage, matrix);
			const auto source = matrix == CONST_SRC_CODE_VIEW_MATRIX ? target::CONST_SRC_CODE_TRANSPOSE_VIEW_MATRIX : target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX;
			for (auto i = 0u; row && i < 4; i++)
			{
				replace_constant(instructions, {IW8_BUFFER_STABLE, *row + i}, code_row(source + i));
			}
		}

		replace_constant(instructions, {IW8_BUFFER_PER_OBJECT, 0}, literal_row{0x3C003C00, 0x3C00, 0, 0}); // tint, fade id
		replace_constant(instructions, {IW8_BUFFER_PER_OBJECT, 1}, float_row(0.0f, 1.0f, 0.0f, 0.0f)); // opacity add, scale
		replace_constant(instructions, {IW8_BUFFER_PER_OBJECT, 2}, literal_row{}); // eye override
		replace_stable_constant(stage, CONST_SRC_CODE_VIEWMODEL_SHADOW_CASCADE, literal_row{});
		replace_stable_constant(stage, CONST_SRC_CODE_CLIP_SPACE_LOOKUP_SCALE, float_row(0.5f, 0.5f, 0.5f, 0.5f));
		select_simple_fog(instructions);
		const auto usage = collect_usage(instructions);
		const auto rows = usage.rows.find(IW8_BUFFER_SCENE);
		if (rows == usage.rows.end())
		{
			return;
		}

		for (const auto row : rows->second)
		{
			if (const auto values = find_literal_row(row))
			{
				replace_constant(instructions, {IW8_BUFFER_SCENE, row}, *values);
			}
		}
	}

	void replace_cluster_word_count(instruction_list& instructions)
	{
		for (auto& instruction : instructions)
		{
			for (auto i = std::size_t{1}; !is_declaration(instruction) && i < instruction.operands.size(); i++)
			{
				auto& operand = instruction.operands[i];
				if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == IW8_BUFFER_SCENE
					&& operand.indices[1].value.uint32 == SCENE_ROW_CLUSTER_WORDS && operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE
					&& operand.components.names[0] == 0)
				{
					operand = code_constant(target::CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS).select("x");
				}
			}
		}
	}

	void convert_scene_constants(shader_stage& stage, const std::optional<std::uint32_t> position_input)
	{
		auto& instructions = stage.instructions();
		const auto usage = collect_usage(instructions);
		const auto rows = usage.rows.find(IW8_BUFFER_SCENE);
		if (rows == usage.rows.end())
		{
			return;
		}

		if (usage.whole_buffers.contains(IW8_BUFFER_SCENE))
		{
			throw std::runtime_error("shader indexes the scene constants");
		}

		replace_cluster_word_count(instructions);
		for (const auto row : rows->second)
		{
			if (const auto source = find_code_constant(row))
			{
				replace_constant(instructions, {IW8_BUFFER_SCENE, row}, code_row(*source));
				continue;
			}

			const auto temp = add_temps(instructions, 1);
			redirect_constant(instructions, {IW8_BUFFER_SCENE, row}, temp);
			stage.add_prologue([&](auto& a)
			{
				emit_constant(a, row, temp, position_input, find_input(stage, "SV_POSITION", 0));
			});
		}
	}
}
