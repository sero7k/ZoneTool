#include <std_include.hpp>

#include "../../include.hpp"
#include "args.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		const std::unordered_map<std::int32_t, std::int32_t>& code_constants()
		{
#define SAME_CONSTANT(name) {CONST_SRC_CODE_##name, target::CONST_SRC_CODE_##name}
			static const std::unordered_map<std::int32_t, std::int32_t> constants
			{
				SAME_CONSTANT(GAMETIME),
				SAME_CONSTANT(EYEOFFSET),
				SAME_CONSTANT(WORLD_MATRIX_EYE_OFFSET),
				SAME_CONSTANT(RENDER_TARGET_SIZE),
				SAME_CONSTANT(MATERIAL_COLOR),
				SAME_CONSTANT(TRANSPOSE_WORLD_MATRIX0),
				SAME_CONSTANT(TRANSPOSE_WORLD_VIEW_MATRIX0),
				SAME_CONSTANT(TRANSPOSE_WORLD_VIEW_MATRIX1),
				SAME_CONSTANT(TRANSPOSE_WORLD_VIEW_MATRIX2),
				SAME_CONSTANT(PARTICLE_CLOUD_COLOR),
				SAME_CONSTANT(PARTICLE_CLOUD_MATRIX0),
				SAME_CONSTANT(PARTICLE_CLOUD_MATRIX1),
				SAME_CONSTANT(PARTICLE_CLOUD_MATRIX2),
				SAME_CONSTANT(PARTICLE_CLOUD_SPARK_COLOR0),
				SAME_CONSTANT(PARTICLE_CLOUD_SPARK_COLOR1),
				SAME_CONSTANT(PARTICLE_CLOUD_SPARK_COLOR2),
				SAME_CONSTANT(INVERSE_WORLD_VIEW_MATRIX0),
				SAME_CONSTANT(TRANSPOSE_WORLD_VIEW_PROJECTION_MATRIX0),
				SAME_CONSTANT(TRANSPOSE_VIEW_MATRIX),
				SAME_CONSTANT(TRANSPOSE_PROJECTION_MATRIX),
				SAME_CONSTANT(TRANSPOSE_VIEW_PROJECTION_MATRIX),
				SAME_CONSTANT(SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0),
				SAME_CONSTANT(SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R1),
				SAME_CONSTANT(SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R2),
				SAME_CONSTANT(SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R3),
				SAME_CONSTANT(PREV_EYEPOSITION_TRANSFORM),
				SAME_CONSTANT(CLIP_SPACE_LOOKUP_SCALE_AND_OFFSET),
				SAME_CONSTANT(SSR_CLIP_TO_FADE_SCALE_OFFSET_PS),
				SAME_CONSTANT(CLIP_SPACE_LOOKUP_SCALE),
				SAME_CONSTANT(CLIP_SPACE_LOOKUP_OFFSET),
				SAME_CONSTANT(DISTORTION_SAMPLE_LIMITS_PS),
				SAME_CONSTANT(FOG),
				SAME_CONSTANT(FOG_SUN_CONSTS),
				SAME_CONSTANT(FOG_SUN_DIR),
				{CONST_SRC_CODE_FOG_COLOR, target::CONST_SRC_CODE_FOG_COLOR_LINEAR},
				{CONST_SRC_CODE_FOG_SUN_COLOR, target::CONST_SRC_CODE_FOG_SUN_COLOR_LINEAR},
				{CONST_SRC_CODE_FOG_HEIGHT, target::CONST_SRC_CODE_FOG_SKY_FOG},
			};
#undef SAME_CONSTANT

			return constants;
		}

		const std::unordered_map<std::int32_t, const char*>& map_constants()
		{
			static const std::unordered_map<std::int32_t, const char*> constants
			{
				{CONST_SCR_CODE_HDR_SKY_INTENSITY, "skyIntensity"},
				{CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R0, "skyRotation0"},
				{CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R1, "skyRotation1"},
				{CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R2, "skyRotation2"},
				{CONST_SRC_CODE_RIM_LIGHT_PARAMS, "rimLight"},
				{CONST_SRC_CODE_DUST_SHADER_DIRECTION, "dustDirection"},
				{CONST_SRC_CODE_DUST_SHADER_TANGENT, "dustTangent"},
				{CONST_SRC_CODE_DUST_SHADER_BINORMAL, "dustBinormal"},
				{CONST_SRC_CODE_DUST_SHADER_TILING, "dustTiling"},
			};

			return constants;
		}

		const std::unordered_map<std::int32_t, literal_row>& literal_constants()
		{
			static const std::unordered_map<std::int32_t, literal_row> constants
			{
				{CONST_SRC_CODE_SHADER_LOD_SCALE, float_row(20.0f, -4.0f, 0.0f, 0.0f)},
				{CONST_SRC_CODE_REFLECTION_PROBE_NORMALIZE_PARAMS, float_row(0.0f, 3.0f, 0.0f, 0.0f)},
				{CONST_SRC_CODE_MSAA_PARAMS, float_row(1.0f, 0.0f, 0.0f, 0.0f)},
				{CONST_SRC_CODE_LIGHTING_SCALE, float_row(1.0f, 1.0f, 1.0f, 1.0f)},
				{CONST_SRC_CODE_STATIC_SUN_SHADOW_PENUMBRA, {}},
				{CONST_SRC_CODE_MISC_OBJECT_PARAMS, {}},
				{CONST_SRC_CODE_LOD_PARAMS, {}},
				{CONST_SRC_CODE_MATERIAL_LOD_PARAMS, {}},
				{CONST_SRC_CODE_VOLUMETRIC_DEPTH, {}},
				{CONST_SRC_CODE_VOLUMETRIC_DEPTH_RCP, {}},
				{CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_FADE, float_row(1.0f, 0.0f, 0.0f, 0.0f)},
				{CONST_SRC_CODE_ENTITY_ID, {}},
				{CONST_SRC_CODE_SSSS_MATERIAL_PARAMS, {}},
			};

			return constants;
		}

		const std::unordered_map<std::int32_t, literal_row>& no_fog_constants()
		{
			static const std::unordered_map<std::int32_t, literal_row> constants
			{
				{CONST_SRC_CODE_FOG, float_row(0.0f, 1.0f, 0.0f, 0.0f)},
				{CONST_SRC_CODE_FOG_SUN_DIR, float_row(0.0f, 0.0f, 1.0f, 0.0f)},
				{CONST_SRC_CODE_FOG_COLOR, {}},
				{CONST_SRC_CODE_FOG_SUN_CONSTS, {}},
				{CONST_SRC_CODE_FOG_SUN_COLOR, {}},
				{CONST_SRC_CODE_FOG_HEIGHT, {}},
			};

			return constants;
		}

		const std::unordered_map<std::uint32_t, std::int32_t>& code_textures()
		{
			static const std::unordered_map<std::uint32_t, std::int32_t> textures
			{
				{TEXTURE_SRC_CODE_BLACK, target::TEXTURE_SRC_CODE_BLACK},
				{TEXTURE_SRC_CODE_WHITE, target::TEXTURE_SRC_CODE_WHITE},
				{TEXTURE_SRC_CODE_IDENTITY_NORMAL_MAP, target::TEXTURE_SRC_CODE_IDENTITY_NORMAL_MAP},
				{TEXTURE_SRC_CODE_RESOLVED_SCENE, target::TEXTURE_SRC_CODE_RESOLVED_SCENE},
				{TEXTURE_SRC_CODE_LINEAR_CLAMP, target::TEXTURE_SRC_CODE_LINEAR_CLAMP},
				{TEXTURE_SRC_CODE_LINEAR_MIP_LINEAR_CLAMP, target::TEXTURE_SRC_CODE_LINEAR_CLAMP},
				{TEXTURE_SRC_CODE_POINT_CLAMP, target::TEXTURE_SRC_CODE_POINT_CLAMP},
			};

			return textures;
		}

		void replace_literals(shader_stage& stage, const std::unordered_map<std::int32_t, literal_row>& constants)
		{
			std::erase_if(stage.source_args, [&](const source_arg& source)
			{
				if (source.arg.type != MTL_ARG_CODE_CONST)
				{
					return false;
				}

				const auto entry = constants.find(source.arg.u.codeConst.index);
				if (entry == constants.end())
				{
					return false;
				}

				replace_constant(stage.program.get_instructions(), constant_row{source.group, source.arg.dest}, entry->second);
				return true;
			});
		}

		void bind_reflection_buffer(shader_stage& stage) // sub_1400831E0
		{
			std::erase_if(stage.source_args, [&](const source_arg& source)
			{
				const auto is_texture = source.arg.type == MTL_ARG_CODE_TEXTURE;
				if ((!is_texture && source.arg.type != MTL_ARG_CODE_SAMPLER) || source.arg.u.codeSampler != TEXTURE_SRC_CODE_RESOLVED_SCENE)
				{
					return false;
				}

				const auto bind = is_texture ? bind_code_texture : bind_code_sampler;
				bind(stage, source.arg.dest, target::TEXTURE_SRC_CODE_SSR_BUFFER);
				return true;
			});
		}

		template <typename Arg>
		std::optional<row_range> get_rows(const arg_group group, const Arg& arg)
		{
			switch (static_cast<std::int32_t>(arg.type))
			{
			case MTL_ARG_CODE_CONST:
				return row_range{group, arg.dest, std::max<std::uint32_t>(arg.u.codeConst.rowCount, 1)};
			case MTL_ARG_LITERAL_CONST:
				return row_range{group, arg.dest, 1};
			case MTL_ARG_MATERIAL_CONST:
				return row_range{MATERIAL_CONSTANT_BUFFER, arg.dest, 1};
			default:
				return {};
			}
		}

		template <typename Arg>
		bool is_read(const arg_group group, const Arg& arg, const resource_usage& usage)
		{
			if (const auto range = get_rows(group, arg))
			{
				if (usage.whole_buffers.contains(range->buffer))
				{
					return true;
				}

				const auto rows = usage.rows.find(range->buffer);
				if (rows == usage.rows.end())
				{
					return false;
				}

				const auto row = rows->second.lower_bound(range->first);
				return row != rows->second.end() && *row < range->first + range->count;
			}

			const auto is_texture = arg.type == MTL_ARG_CODE_TEXTURE || arg.type == MTL_ARG_MATERIAL_TEXTURE;
			return is_texture ? usage.textures.contains(arg.dest) : usage.samplers.contains(arg.dest);
		}

		void check_bindings(const shader_stage& stage, resource_usage usage, const std::set<std::uint32_t>& engine_slots)
		{
			for (const auto slot : engine_slots)
			{
				usage.textures.erase(slot);
				usage.samplers.erase(slot);
			}

			for (const auto& entry : stage.target_args)
			{
				if (const auto range = get_rows(entry.group, entry.arg))
				{
					auto& rows = usage.rows[range->buffer];
					for (auto row = range->first; row < range->first + range->count; row++)
					{
						rows.erase(row);
					}
				}
				else if (entry.arg.type == target::MTL_ARG_CODE_TEXTURE || entry.arg.type == target::MTL_ARG_MATERIAL_TEXTURE)
				{
					usage.textures.erase(entry.arg.dest);
				}
				else
				{
					usage.samplers.erase(entry.arg.dest);
				}
			}

			for (const auto& [buffer, rows] : usage.rows)
			{
				if (buffer <= MATERIAL_CONSTANT_BUFFER && !rows.empty())
				{
					throw std::runtime_error(utils::string::va("constant buffer %u row %u has no argument", buffer, *rows.begin()));
				}
			}

			if (!usage.textures.empty())
			{
				throw std::runtime_error(utils::string::va("texture slot %u has no argument", *usage.textures.begin()));
			}

			if (!usage.samplers.empty())
			{
				throw std::runtime_error(utils::string::va("sampler slot %u has no argument", *usage.samplers.begin()));
			}
		}

		target::MaterialShaderArgument convert_arg(const shader_stage& stage, const source_arg& source, utils::memory::allocator& allocator)
		{
			target::MaterialShaderArgument result{};
			result.shader = stage.flag;
			result.dest = source.arg.dest;

			switch (source.arg.type)
			{
			case MTL_ARG_CODE_CONST:
			{
				const auto entry = code_constants().find(source.arg.u.codeConst.index);
				if (entry == code_constants().end())
				{
					throw std::runtime_error(utils::string::va("code constant %u has no h1 source", source.arg.u.codeConst.index));
				}

				result.type = target::MTL_ARG_CODE_CONST;
				result.u.codeConst = {static_cast<unsigned short>(entry->second), source.arg.u.codeConst.firstRow, source.arg.u.codeConst.rowCount};
				break;
			}
			case MTL_ARG_CODE_TEXTURE:
			case MTL_ARG_CODE_SAMPLER:
			{
				const auto entry = code_textures().find(source.arg.u.codeSampler);
				if (entry == code_textures().end())
				{
					throw std::runtime_error(utils::string::va("code texture %u has no h1 source", source.arg.u.codeSampler));
				}

				result.type = source.arg.type == MTL_ARG_CODE_TEXTURE ? target::MTL_ARG_CODE_TEXTURE : target::MTL_ARG_CODE_SAMPLER;
				result.u.codeSampler = static_cast<unsigned int>(entry->second);
				break;
			}
			case MTL_ARG_LITERAL_CONST:
				result.type = target::MTL_ARG_LITERAL_CONST;
				result.u.literalConst = allocator.allocate_array<float>(4);
				std::memcpy(result.u.literalConst, source.arg.u.literalConst, sizeof(float) * 4);
				break;
			case MTL_ARG_MATERIAL_CONST:
				result.type = target::MTL_ARG_MATERIAL_CONST;
				result.u.nameHash = source.arg.u.nameHash;
				break;
			case MTL_ARG_MATERIAL_TEXTURE:
				result.type = target::MTL_ARG_MATERIAL_TEXTURE;
				result.u.nameHash = source.arg.u.nameHash;
				break;
			case MTL_ARG_MATERIAL_SAMPLER:
				result.type = target::MTL_ARG_MATERIAL_SAMPLER;
				result.u.nameHash = source.arg.u.nameHash;
				break;
			default:
				throw std::runtime_error(utils::string::va("argument type %u has no h1 type", source.arg.type));
			}

			return result;
		}

		bool is_material_value(const target::MaterialShaderArgument& arg)
		{
			return arg.type == target::MTL_ARG_MATERIAL_CONST || arg.type == target::MTL_ARG_MATERIAL_TEXTURE || arg.type == target::MTL_ARG_MATERIAL_SAMPLER;
		}

		bool is_ordered(const target::MaterialShaderArgument& left, const target::MaterialShaderArgument& right)
		{
			if (left.type != right.type)
			{
				return left.type < right.type;
			}

			return is_material_value(left) && left.u.nameHash < right.u.nameHash; // forward search (0x140605800, 0x1405EB5F0)
		}

		std::uint32_t last_row(const target::MaterialShaderArgument& arg)
		{
			switch (arg.type)
			{
			case target::MTL_ARG_CODE_CONST:
				return arg.dest + std::max<std::uint32_t>(arg.u.codeConst.rowCount, 1);
			case target::MTL_ARG_LITERAL_CONST:
				return arg.dest + 1u;
			default:
				return 0;
			}
		}
	}

	void replace_fixed_constants(shader_stage& stage, const bool shader_fog)
	{
		for (const auto& [source, name] : map_constants())
		{
			if (const auto constant = find_code_constant(stage, source))
			{
				replace_constant(stage.program.get_instructions(), *constant, bind_material_constant(stage, name));
			}
		}

		if (find_code_constant(stage, CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_FADE))
		{
			bind_reflection_buffer(stage);
		}

		replace_literals(stage, literal_constants());
		if (!shader_fog)
		{
			replace_literals(stage, no_fog_constants());
		}
	}

	void remove_unread_args(shader_stage& stage)
	{
		const auto usage = collect_usage(stage.program.get_instructions());
		std::erase_if(stage.source_args, [&](const source_arg& source)
		{
			return !is_read(source.group, source.arg, usage);
		});
	}

	void convert_source_args(shader_stage& stage, const std::set<std::uint32_t>& engine_slots, utils::memory::allocator& allocator)
	{
		const auto usage = collect_usage(stage.program.get_instructions());
		std::erase_if(stage.target_args, [&](const target_arg& entry)
		{
			return !is_read(entry.group, entry.arg, usage);
		});

		for (const auto& source : stage.source_args)
		{
			if (is_read(source.group, source.arg, usage))
			{
				stage.target_args.emplace_back(source.group, convert_arg(stage, source, allocator));
			}
		}

		stage.source_args.clear();
		check_bindings(stage, usage, engine_slots);
	}

	pass_args merge_args(const std::vector<shader_stage*>& stages)
	{
		pass_args result{};
		for (auto group = 0u; group < ARG_GROUP_COUNT; group++)
		{
			std::vector<target::MaterialShaderArgument> args;
			for (const auto* stage : stages)
			{
				for (const auto& entry : stage->target_args)
				{
					if (entry.group == group)
					{
						args.emplace_back(entry.arg);
						result.sizes[group] = std::max(result.sizes[group], last_row(entry.arg) * 16);
					}
				}
			}

			std::ranges::stable_sort(args, is_ordered);
			result.counts[group] = static_cast<std::uint32_t>(args.size());
			result.args.insert(result.args.end(), args.begin(), args.end());
		}

		return result;
	}
}
