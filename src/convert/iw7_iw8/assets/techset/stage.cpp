#include <std_include.hpp>

#include "../../include.hpp"
#include "stage.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	namespace
	{
		namespace target = zonetool::iw8;

		void pack_resources(shader_stage& stage)
		{
			std::map<std::uint32_t, std::uint32_t> slots;
			std::map<std::uint32_t, resource_binding> resources;
			for (const auto slot : collect_usage(stage.instructions()).textures)
			{
				if (slot < LOCAL_SLOT_BASE)
				{
					continue;
				}

				const auto packed = static_cast<std::uint32_t>(slots.size());
				if (packed >= IW8_LOCAL_TEXTURE_COUNT)
				{
					throw std::runtime_error("shader has too many textures");
				}

				slots.emplace(slot, packed);
				resources.emplace(packed, stage.resources.at(slot));
			}

			relocate_slots(stage.instructions(), D3D10_SB_OPERAND_TYPE_RESOURCE, slots);
			stage.resources = std::move(resources);
		}

		std::optional<target::MaterialShaderArgument> make_stable_arg(const std::uint32_t row, const unsigned char stage)
		{
			const auto make = [&](const std::uint32_t dest, const target::ShaderCodeConstants index) -> target::MaterialShaderArgument
			{
				return {target::MTL_ARG_CODE_CONST, stage, static_cast<unsigned short>(dest), index};
			};

			switch (row)
			{
			case STABLE_ROW_VIEW_PROJECTION:
			case STABLE_ROW_VIEW_PROJECTION + 1:
			case STABLE_ROW_VIEW_PROJECTION + 2:
			case STABLE_ROW_VIEW_PROJECTION + 3:
				return make(STABLE_ROW_VIEW_PROJECTION, target::CONST_SRC_CODE_VIEW_PROJECTION_MATRIX);
			case STABLE_ROW_GAME_TIME:
				return make(row, target::CONST_SRC_CODE_GAME_TIME);
			case STABLE_ROW_CAMERA_OFFSET:
				return make(row, target::CONST_SRC_CODE_CAMERA_OFFSET);
			case STABLE_ROW_RENDER_TARGET_SIZE:
				return make(row, target::CONST_SRC_CODE_RENDER_TARGET_SIZE);
			case STABLE_ROW_RESOLUTION_SCALE:
				return make(row, target::CONST_SRC_CODE_RESOLUTION_SCALE);
			case STABLE_ROW_CAMERA_POSITION:
				return make(row, target::CONST_SRC_CODE_CAMERA_POSITION);
			case STABLE_ROW_PREVIOUS_VIEW_PROJECTION:
			case STABLE_ROW_PREVIOUS_VIEW_PROJECTION + 1:
			case STABLE_ROW_PREVIOUS_VIEW_PROJECTION + 2:
			case STABLE_ROW_PREVIOUS_VIEW_PROJECTION + 3:
				return make(row, static_cast<target::ShaderCodeConstants>(target::CONST_SRC_CODE_PREVIOUS_VIEW_PROJECTION_MATRIX_R0 + row - STABLE_ROW_PREVIOUS_VIEW_PROJECTION));
			case STABLE_ROW_PREVIOUS_CAMERA_OFFSET:
				return make(row, target::CONST_SRC_CODE_PREVIOUS_CAMERA_OFFSET);
			default:
				return {};
			}
		}

		void add_arg(std::vector<target::MaterialShaderArgument>& args, const target::MaterialShaderArgument& arg)
		{
			const auto shared = std::ranges::find_if(args, [&](const target::MaterialShaderArgument& other)
			{
				return arg.type == target::MTL_ARG_CODE_CONST && other.type == arg.type && other.dest == arg.dest && other.index == arg.index;
			});

			if (shared != args.end())
			{
				shared->shader |= arg.shader;
				return;
			}

			args.emplace_back(arg);
		}

		unsigned short find_index(const std::vector<std::uint32_t>& hashes, const std::uint32_t hash)
		{
			const auto entry = std::ranges::find(hashes, hash);
			if (entry == hashes.end())
			{
				throw std::runtime_error(utils::string::va("material input %u is not in the techset", hash));
			}

			return static_cast<unsigned short>(entry - hashes.begin());
		}
	}

	std::optional<std::uint32_t> find_code_texture(const shader_stage& stage, const std::int32_t source)
	{
		const auto entry = std::ranges::find_if(stage.source_args, [&](const source_arg& value)
		{
			return value.arg.type == MTL_ARG_CODE_TEXTURE && value.arg.u.codeSampler == static_cast<std::uint32_t>(source);
		});

		return entry != stage.source_args.end() ? std::optional<std::uint32_t>(entry->arg.dest) : std::nullopt;
	}

	std::optional<constant_row> find_code_constant(const shader_stage& stage, const std::int32_t source)
	{
		const auto entry = std::ranges::find_if(stage.source_args, [&](const source_arg& value)
		{
			return value.arg.type == MTL_ARG_CODE_CONST && value.arg.u.codeConst.index == source;
		});

		return entry != stage.source_args.end() ? std::optional<constant_row>({entry->group, entry->arg.dest}) : std::nullopt;
	}

	std::uint32_t get_output_count(shader_stage& stage)
	{
		auto count = 0u;
		for (const auto& element : stage.program.get_signatures()[alys::shader::chunk_osgn])
		{
			count = std::max(count, element.register_ + 1);
		}

		return count;
	}

	std::uint32_t add_material_constant(shader_stage& stage, const std::string_view name)
	{
		const auto hash = hash_name(std::string(name).c_str());
		auto row = 0u;
		for (const auto& [other, source] : stage.material_constants)
		{
			if (source == hash)
			{
				return other;
			}

			row = other + 1;
		}

		stage.material_constants.emplace(row, hash);
		return row;
	}

	void finish_stage(shader_stage& stage)
	{
		auto& instructions = stage.instructions();
		insert_prologue(instructions, stage.prologue);
		insert_prologue(instructions, stage.declarations);
		check_operands(instructions, stage.name);
		remove_dead_code(instructions);
		pack_resources(stage);
		remove_unused_declarations(instructions);
		compact_temps(instructions);
		check_operands(instructions, stage.name);
	}

	void add_stage_args(const shader_stage& stage, const std::vector<std::uint32_t>& textures, const std::vector<std::uint32_t>& constants,
		std::vector<target::MaterialShaderArgument>& args)
	{
		auto program = stage.program;
		auto usage = collect_usage(program.get_instructions());
		usage.whole_buffers.erase(IW8_BUFFER_PER_PRIM);
		if (!usage.whole_buffers.empty())
		{
			throw std::runtime_error("shader indexes a constant buffer");
		}

		for (const auto& [buffer, rows] : usage.rows)
		{
			if (buffer >= IW7_CONSTANT_BUFFER_BASE)
			{
				throw std::runtime_error(utils::string::va("source constant buffer %u is not converted", buffer - IW7_CONSTANT_BUFFER_BASE));
			}

			for (const auto row : rows)
			{
				if (buffer == IW8_BUFFER_STABLE)
				{
					const auto arg = make_stable_arg(row, stage.flag);
					if (!arg)
					{
						throw std::runtime_error(utils::string::va("constant row %u has no argument", row));
					}

					add_arg(args, *arg);
				}
				else if (buffer == IW8_BUFFER_PER_PRIM && stage.prim_constant)
				{
					add_arg(args, {target::MTL_ARG_CODE_CONST, stage.flag, 0, *stage.prim_constant});
				}
				else if (buffer == IW8_BUFFER_PER_OBJECT)
				{
					add_arg(args, {target::MTL_ARG_CODE_CONST, stage.flag, static_cast<unsigned short>(row), stage.object_constant});
				}
				else if (buffer == IW8_BUFFER_MATERIAL)
				{
					add_arg(args, {target::MTL_ARG_MATERIAL_CONST, stage.flag, static_cast<unsigned short>(row),
						find_index(constants, stage.material_constants.at(row))});
				}
			}
		}

		for (const auto& [slot, binding] : stage.resources)
		{
			const auto index = binding.type == target::MTL_ARG_MATERIAL_TEXTURE ? find_index(textures, binding.source)
				: static_cast<unsigned short>(binding.source);
			add_arg(args, {binding.type, stage.flag, static_cast<unsigned short>(slot), index});
		}

		if (usage.rows.contains(IW8_BUFFER_SCENE))
		{
			add_arg(args, {target::MTL_ARG_CODE_CBUFFER, stage.flag, IW8_BUFFER_SCENE, 0});
		}

		if (usage.textures.contains(IW8_TEXTURE_WORLD_SURFACES))
		{
			add_arg(args, {target::MTL_ARG_CODE_BUFFER, stage.flag, IW8_TEXTURE_WORLD_SURFACES, target::BUFFER_SRC_CODE_WORLD_SURFACE_DATA});
		}
	}
}
