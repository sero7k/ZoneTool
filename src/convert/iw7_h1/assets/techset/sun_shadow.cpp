#include <std_include.hpp>

#include "../../include.hpp"
#include "../techset.hpp"
#include "sun_shadow.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		sun_shadow_block load_block()
		{
			auto shader = alys::shader::shader_object::parse(read_h1_pixel_shader("lmo_sm_lmpb_l0d_l0sd_b0c0nl0sl0b1c1v1nl1sl1_nofog_vcl.hlsl"));
			const auto& instructions = shader.get_instructions();
			const auto position = dxbc::find_input(shader, "TEXCOORD", 5);
			sun_shadow_block result{};
			result.screen_input = dxbc::find_input(shader, "SV_POSITION", 0);

			const auto find = [&](const std::size_t from, const auto& accept) -> std::size_t
			{
				for (auto i = from; i < instructions.size(); i++)
				{
					if (accept(instructions[i]))
					{
						return i;
					}
				}

				throw std::runtime_error("h1 sun shadow block is not found");
			};

			const auto lookup = find(0, [&](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DP4 && dxbc::reads_constant(instruction, {1, SUN_BLOCK_OBJECT_ROW});
			});

			const auto noise = find(lookup, [&](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DP2 && dxbc::reads_input(instruction, result.screen_input);
			});

			const auto rotation = find(noise, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_SINCOS;
			});

			const auto discard = find(rotation, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DISCARD;
			});

			const auto end = discard - 2;
			auto depth = 0;
			for (auto i = rotation + 1; i <= end; i++)
			{
				depth += instructions[i].opcode.type == D3D10_SB_OPCODE_IF;
				depth -= instructions[i].opcode.type == D3D10_SB_OPCODE_ENDIF;
			}

			const auto valid = lookup >= 2 && instructions[lookup - 2].opcode.type == D3D10_SB_OPCODE_MOV && dxbc::reads_input(instructions[lookup - 2], position)
				&& dxbc::reads_constant(instructions[lookup + 1], {1, SUN_BLOCK_OBJECT_ROW + 1}) && dxbc::reads_constant(instructions[lookup + 2], {1, SUN_BLOCK_OBJECT_ROW + 2})
				&& rotation - noise == 5 && instructions[end].opcode.type == D3D10_SB_OPCODE_ENDIF && depth == 0;
			if (!valid)
			{
				throw std::runtime_error("h1 sun shadow block does not match");
			}

			for (const auto& range : {std::pair{lookup - 2, lookup + 3}, std::pair{noise, rotation + 1}, std::pair{rotation + 1, end + 1}})
			{
				result.code.insert(result.code.end(), instructions.begin() + range.first, instructions.begin() + range.second);
			}

			for (const auto& instruction : result.code)
			{
				for (const auto& operand : instruction.operands)
				{
					dxbc::collect_temps(operand, result.temps);
				}
			}

			dxbc::check_block_inputs(result.code, "h1 sun shadow block");
			result.position_temp = result.code.front().operands[0].indices[0].value.uint32;
			result.code.erase(result.code.begin());
			return result;
		}

		const sun_shadow_block& get_block()
		{
			static const auto block = load_block();
			return block;
		}

		void remap_operand(operand_t& operand, const sun_shadow_remap& remap)
		{
			for (auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					remap_operand(*index.extra_operand, remap);
				}
			}

			auto& slot = operand.indices[0].value.uint32;
			const auto remap_slot = [&](const std::map<std::uint32_t, std::uint32_t>& slots, const char* what)
			{
				const auto entry = slots.find(slot);
				if (entry == slots.end())
				{
					throw std::runtime_error(utils::string::va("h1 sun shadow block reads %s %u", what, slot));
				}

				slot = entry->second;
			};

			switch (operand.type)
			{
			case D3D10_SB_OPERAND_TYPE_TEMP:
				remap_slot(remap.temps, "temp");
				break;
			case D3D10_SB_OPERAND_TYPE_INPUT:
				remap_slot(remap.inputs, "input");
				break;
			case D3D10_SB_OPERAND_TYPE_RESOURCE:
				remap_slot(remap.textures, "texture");
				break;
			case D3D10_SB_OPERAND_TYPE_SAMPLER:
				remap_slot(remap.samplers, "sampler");
				break;
			case D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER:
			{
				auto& row = operand.indices[1].value.uint32;
				if (operand.indices[1].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32)
				{
					throw std::runtime_error("h1 sun shadow block indexes a constant buffer");
				}

				if (slot == 1 && row >= SUN_BLOCK_OBJECT_ROW && row < SUN_BLOCK_OBJECT_ROW + SUN_BLOCK_OBJECT_ROW_COUNT)
				{
					row = remap.object_row + row - SUN_BLOCK_OBJECT_ROW;
				}
				else if (slot == 2 && row >= SUN_BLOCK_STABLE_ROW && row < SUN_BLOCK_STABLE_ROW + SUN_BLOCK_STABLE_ROW_COUNT)
				{
					row = remap.stable_row + row - SUN_BLOCK_STABLE_ROW;
				}
				else
				{
					throw std::runtime_error(utils::string::va("h1 sun shadow block reads cb%u[%u]", slot, row));
				}
				break;
			}
			default:
				break;
			}
		}

		std::uint32_t bind_rows(shader_stage& stage)
		{
			static const std::vector<std::pair<std::uint32_t, std::int32_t>> constants
			{
				{0, target::CONST_SRC_CODE_SUN_SHADOWMAP_PIXEL_ADJUST_ARRAY_0},
				{1, target::CONST_SRC_CODE_SUN_SHADOWMAP_PIXEL_ADJUST_ARRAY_1},
				{2, target::CONST_SRC_CODE_SUN_SHADOWMAP_PIXEL_ADJUST_ARRAY_2},
				{3, target::CONST_SRC_CODE_SUN_SHADOWMAP_CASCADE_V_CLAMP},
				{6, target::CONST_SRC_CODE_SHADOWMAP_SWITCH_PARTITION_ARRAY_0},
				{7, target::CONST_SRC_CODE_SHADOWMAP_SWITCH_PARTITION_ARRAY_1},
				{8, target::CONST_SRC_CODE_SHADOWMAP_DISTANCE_BIAS},
				{9, target::CONST_SRC_CODE_SHADOWMAP_SCALE},
				{10, target::CONST_SRC_CODE_SHADOWMAP_PARTITION_UV_OFFSET},
				{11, target::CONST_SRC_CODE_SHADOWMAP_CASCADE_MASK},
				{12, target::CONST_SRC_CODE_SHADOWMAP_DISTANCE_BLEND},
			};

			const auto first_row = stage.rows->at(ARG_GROUP_STABLE);
			stage.rows->at(ARG_GROUP_STABLE) += SUN_BLOCK_STABLE_ROW_COUNT;
			for (const auto& [row, source] : constants)
			{
				add_code_constant(stage, {ARG_GROUP_STABLE, first_row + row}, source, 1);
			}

			return first_row;
		}
	}

	instruction_list add_sun_shadow(shader_stage& stage, const std::uint32_t result)
	{
		const auto& block = get_block();
		sun_shadow_remap remap{};
		auto temp = add_temps(stage, static_cast<std::uint32_t>(block.temps.size()));
		for (const auto source : block.temps)
		{
			remap.temps.emplace(source, temp++);
		}

		remap.inputs = {{block.screen_input, find_input(stage, "SV_POSITION", 0)}};
		remap.object_row = bind_code_constant(stage, ARG_GROUP_PER_OBJECT, target::CONST_SRC_CODE_TRANSPOSE_SHADOW_LOOKUP_MATRIX, SUN_BLOCK_OBJECT_ROW_COUNT).row;
		remap.stable_row = bind_rows(stage);

		for (const auto& [source, code_texture] : {std::pair{SUN_BLOCK_SHADOW_TEXTURE, target::TEXTURE_SRC_CODE_SHADOWMAP_SUN},
			std::pair{SUN_BLOCK_TRANSLUCENT_TEXTURE, target::TEXTURE_SRC_CODE_TRANS_SHADOWMAP_SUN}})
		{
			const auto slot = find_free_texture(stage);
			declare_texture(stage, slot, asm_::texture2d);
			bind_code_texture(stage, slot, code_texture);
			remap.textures.emplace(source, slot);
		}

		for (const auto& [source, code_sampler] : {std::pair{SUN_BLOCK_COMPARE_SAMPLER, target::TEXTURE_SRC_CODE_SHADOWMAP_SUN},
			std::pair{SUN_BLOCK_LINEAR_SAMPLER, target::TEXTURE_SRC_CODE_LINEAR_CLAMP}})
		{
			const auto slot = find_free_sampler(stage);
			declare_sampler(stage, slot, source == SUN_BLOCK_COMPARE_SAMPLER ? asm_::mode_comparison : asm_::mode_default);
			bind_code_sampler(stage, slot, code_sampler);
			remap.samplers.emplace(source, slot);
		}

		auto code = assemble([&](auto& a)
		{
			a.mov(asm_::r(remap.temps.at(block.position_temp)).select("xyz"), position_input(stage));
		});

		for (auto instruction : block.code)
		{
			for (auto& operand : instruction.operands)
			{
				remap_operand(operand, remap);
			}

			code.emplace_back(std::move(instruction));
		}

		const auto tail = assemble([&](auto& a)
		{
			a.mov(asm_::r(result).select("x"), asm_::r(remap.temps.at(SUN_BLOCK_VISIBILITY_TEMP)).select("w"));
			a.mov(asm_::r(result).select("y"), asm_::r(remap.temps.at(SUN_BLOCK_WEIGHT_TEMP)).select("y"));
		});

		code.insert(code.end(), tail.begin(), tail.end());
		return code;
	}
}
