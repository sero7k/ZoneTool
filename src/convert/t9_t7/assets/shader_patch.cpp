#include <std_include.hpp>

#include "shader_patch.hpp"

namespace zonetool::t9::converter::t7::shader_patch
{
	namespace
	{
		using token_list = std::vector<std::uint32_t>;

		enum shader_opcode : std::uint32_t
		{
			opcode_add = 0x00,
			opcode_and = 0x01,
			opcode_discard = 0x0D,
			opcode_div = 0x0E,
			opcode_dp3 = 0x10,
			opcode_exp = 0x19,
			opcode_ftou = 0x1C,
			opcode_ieq = 0x20,
			opcode_log = 0x2F,
			opcode_lt = 0x31,
			opcode_mad = 0x32,
			opcode_max = 0x34,
			opcode_custom_data = 0x35,
			opcode_mov = 0x36,
			opcode_movc = 0x37,
			opcode_mul = 0x38,
			opcode_ret = 0x3E,
			opcode_sample = 0x45,
			opcode_sqrt = 0x4B,
			opcode_dcl_resource = 0x58,
			opcode_dcl_constant_buffer = 0x59,
			opcode_dcl_input = 0x5F,
			opcode_dcl_input_ps_siv = 0x64,
			opcode_dcl_temps = 0x68,
		};

		enum operand_type : std::uint32_t
		{
			operand_temp = 0x0,
			operand_input = 0x1,
			operand_output = 0x2,
			operand_immediate = 0x4,
			operand_resource = 0x7,
		};

		struct sample_operands
		{
			std::uint32_t* target; // operand and register of the target, uv, texture and sampler
			std::uint32_t* uv;
			std::uint32_t* texture;
		};

		constexpr auto identity_swizzle = 0x00100E46u;
		constexpr auto immediate_vector = 0x00004002u;
		constexpr auto input_signature_name = 0x4E475349u; // ISGN
		constexpr auto output_signature_name = 0x4E47534Fu; // OSGN

		std::uint32_t get_opcode(const token_list& instruction)
		{
			return instruction[0] & 0x7FF;
		}

		std::uint32_t make_opcode(const shader_opcode opcode, const std::uint32_t length)
		{
			return opcode | length << 24;
		}

		std::uint32_t get_type(const std::uint32_t operand)
		{
			return operand >> 12 & 0xFF;
		}

		std::optional<sample_operands> read_sample(token_list& instruction)
		{
			if (get_opcode(instruction) != opcode_sample)
			{
				return {};
			}

			auto first = std::size_t{1};
			for (auto token = instruction[0]; token >> 31 && first < instruction.size(); first++)
			{
				token = instruction[first];
			}

			const auto is_plain = instruction.size() == first + 8 && get_type(instruction[first]) == operand_temp && get_type(instruction[first + 4]) == operand_resource;
			return is_plain ? std::optional(sample_operands{&instruction[first], &instruction[first + 2], &instruction[first + 4]}) : std::nullopt;
		}

		std::vector<token_list> split(const std::span<const std::uint32_t> tokens)
		{
			std::vector<token_list> instructions;
			for (auto i = std::size_t{2}; i < tokens.size();)
			{
				const auto length = (tokens[i] & 0x7FF) == opcode_custom_data && i + 1 < tokens.size() ? tokens[i + 1] : tokens[i] >> 24 & 0x7F;
				if (!length || i + length > tokens.size())
				{
					return {};
				}

				instructions.emplace_back(tokens.begin() + i, tokens.begin() + i + length);
				i += length;
			}

			return instructions;
		}

		std::optional<token_list> multiply_code(const std::span<const std::uint32_t> tokens, const std::span<const std::uint32_t> color_registers, const std::uint32_t factor_register, const bool with_alpha, const std::array<float, 2>& scale, const float strength)
		{
			auto instructions = split(tokens);
			std::optional<token_list> plain_sample;
			std::optional<std::uint32_t> factor_temp;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					factor_temp = instruction[1];
					instruction[1] += 2;
				}

				if (get_opcode(instruction) == opcode_dcl_resource && instruction[2] == factor_register)
				{
					return {};
				}

				const auto sample = read_sample(instruction);
				if (sample && !plain_sample && get_type(*sample->uv) == operand_input)
				{
					plain_sample = instruction;
				}
			}

			if (!plain_sample || !factor_temp)
			{
				return {};
			}

			const auto factor = *read_sample(*plain_sample);
			factor.target[0] = with_alpha ? 0x001000F2 : 0x00100072; // xyzw, xyz
			factor.target[1] = *factor_temp;
			factor.texture[0] = (factor.texture[0] & ~0xFF0u) | 0xE40;
			factor.texture[1] = factor_register;

			const auto to_bits = [](const float value) { return std::bit_cast<std::uint32_t>(value); };
			const auto uv_temp = *factor_temp + 1;
			const token_list scale_uv{make_opcode(opcode_mul, 10), 0x00100032, uv_temp, factor.uv[0], factor.uv[1], immediate_vector, to_bits(scale[0]), to_bits(scale[1]), 0, 0}; // xy
			const auto is_scaled = scale != std::array{1.0f, 1.0f};
			if (is_scaled)
			{
				factor.uv[0] = 0x00100046; // xyxx
				factor.uv[1] = uv_temp;
			}

			token_list result{tokens[0], 0};
			auto declared = false;
			auto multiplied = 0u;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_resource && !declared)
				{
					auto declaration = instruction;
					declaration[2] = factor_register;
					result.insert(result.end(), declaration.begin(), declaration.end());
					declared = true;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
				const auto sample = read_sample(instruction);
				if (!sample || !std::ranges::contains(color_registers, sample->texture[1]))
				{
					continue;
				}

				if (strength != 1.0f) // the colour fades to white, its alpha stays
				{
					token_list fade{make_opcode(opcode_mad, 15), sample->target[0], sample->target[1], identity_swizzle, sample->target[1], immediate_vector, 0, 0, 0, 0, immediate_vector, 0, 0, 0, 0};
					for (auto i = 0u; i < 4; i++)
					{
						const auto share = (sample->texture[0] >> (4 + i * 2) & 3) == 3 ? 1.0f : strength;
						fade[6 + i] = to_bits(share);
						fade[11 + i] = to_bits(1.0f - share);
					}

					result.insert(result.end(), fade.begin(), fade.end());
				}

				if (is_scaled)
				{
					result.insert(result.end(), scale_uv.begin(), scale_uv.end());
				}

				const auto factor_operand = 0x00100006u | (sample->texture[0] & 0xFF0);
				result.insert(result.end(), plain_sample->begin(), plain_sample->end());
				if (!with_alpha)
				{
					result.insert(result.end(), {make_opcode(opcode_mov, 5), 0x00100082, *factor_temp, 0x00004001, std::bit_cast<std::uint32_t>(1.0f)}); // w
				}

				result.insert(result.end(), {make_opcode(opcode_mul, 7), sample->target[0], sample->target[1], identity_swizzle, sample->target[1], factor_operand, *factor_temp});
				multiplied++;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && multiplied >= color_registers.size() ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<token_list> gloss_code(const std::span<const std::uint32_t> tokens, const std::uint32_t color_register, const std::uint32_t gloss_register, const std::uint32_t range_offset)
		{
			const auto row = range_offset / 16;
			const auto range_x = 0x0020800Au | (range_offset / 4 % 4) << 4;
			const auto range_y = 0x0020800Au | (range_offset / 4 % 4 + 1) << 4;
			auto instructions = split(tokens);
			token_list result{tokens[0], 0};
			auto temp = 0u;
			auto declared = false;
			auto sampled = false;
			auto scaled = false;
			for (auto& instruction : instructions)
			{
				const auto opcode = get_opcode(instruction);
				if (opcode == opcode_dcl_temps)
				{
					temp = instruction[1]++;
				}

				if (opcode == opcode_dcl_resource && !declared)
				{
					auto declaration = instruction;
					declaration[2] = gloss_register;
					result.insert(result.end(), declaration.begin(), declaration.end());
					declared = true;
				}

				if (opcode == opcode_dcl_resource && instruction[2] == gloss_register)
				{
					return {};
				}

				const auto is_scale = opcode == opcode_mul && instruction.size() == 8 && instruction[3] == range_y && instruction[4] == 0 && instruction[5] == row
					&& get_type(instruction[6]) == operand_immediate;
				if (is_scale && sampled && !scaled)
				{
					result.insert(result.end(), {make_opcode(opcode_add, 10), 0x00100022, temp, range_x | 0x80000000, 0x00000041, 0, row, range_y, 0, row});
					result.insert(result.end(), {make_opcode(opcode_mad, 10), 0x00100012, temp, 0x0010000A, temp, 0x0010001A, temp, range_x, 0, row});
					result.insert(result.end(), {(instruction[0] & 0x00FFFFFF) | 7 << 24, instruction[1], instruction[2], 0x0010000A, temp, instruction[6], instruction[7]});
					scaled = true;
					continue;
				}

				const auto sample = read_sample(instruction);
				if (sample && sample->texture[1] == color_register && !sampled)
				{
					auto gloss = instruction;
					const auto operands = *read_sample(gloss);
					operands.target[0] = 0x00100012;
					operands.target[1] = temp;
					operands.texture[1] = gloss_register;
					result.insert(result.end(), gloss.begin(), gloss.end());
					sampled = true;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && scaled ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<token_list> specular_code(const std::span<const std::uint32_t> tokens, const std::span<const specular_layer> layers, const std::optional<std::uint32_t> mix_register)
		{
			const auto plain = std::bit_cast<std::uint32_t>(0.04f);
			const auto half = std::bit_cast<std::uint32_t>(0.5f);
			const auto one = std::bit_cast<std::uint32_t>(1.0f);
			const auto target = 2u; // gbuffer target, red is the brightness of the reflection and green its hue
			const auto red_green = 0x30u;
			const auto position_input = 1u;
			auto instructions = split(tokens);
			auto temp = 0u;
			auto has_position = false;
			for (auto& instruction : instructions)
			{
				const auto opcode = get_opcode(instruction);
				if (opcode == opcode_dcl_temps)
				{
					temp = instruction[1];
					instruction[1] += 5;
				}

				has_position |= opcode == opcode_dcl_input_ps_siv && instruction[3] == position_input;
				if (opcode == opcode_dcl_resource && std::ranges::contains(layers, instruction[2], &specular_layer::specular_register))
				{
					return {};
				}
			}

			if (!temp || layers.size() > 2 || (layers.size() == 2 && !mix_register))
			{
				return {};
			}

			const auto reflection = temp + 2;
			const auto weight = temp + 3;
			const auto hue = temp + 4;
			token_list mixed{make_opcode(opcode_mov, 5), 0x00100072, reflection, 0x00100246, temp};
			if (layers.size() == 2)
			{
				mixed = {make_opcode(opcode_add, 8), 0x00100072, reflection, 0x80100246, 0x00000041, temp, 0x00100246, temp + 1};
				mixed.insert(mixed.end(), {make_opcode(opcode_mad, 9), 0x00100072, reflection, 0x00100006, weight, 0x00100246, reflection, 0x00100246, temp});
			}

			const token_list encoded // the end of the stock shaders with a specular map
			{
				make_opcode(opcode_ftou, 5), 0x00100032, weight, 0x00101046, 0,
				make_opcode(opcode_add, 8), 0x00100022, hue, 0x8010002A, 0x00000041, reflection, 0x0010000A, reflection,
				make_opcode(opcode_mad, 9), 0x00100042, weight, 0x0010001A, hue, 0x00004001, half, 0x0010002A, reflection,
				make_opcode(opcode_add, 8), 0x00100042, hue, 0x8010002A, 0x00000041, weight, 0x0010001A, reflection,
				make_opcode(opcode_mad, 9), 0x00100012, hue, 0x0010002A, hue, 0x00004001, half, 0x0010002A, weight,
				make_opcode(opcode_and, 10), 0x00100032, weight, 0x00100046, weight, immediate_vector, 1, 1, 0, 0,
				make_opcode(opcode_ieq, 7), 0x00100012, weight, 0x0010001A, weight, 0x0010000A, weight,
				make_opcode(opcode_movc, 9), 0x00100032, weight, 0x00100006, weight, 0x00100046, hue, 0x00100086, hue,
				make_opcode(opcode_mad, 15), 0x00102032, target, 0x00100046, weight, immediate_vector, one, half, 0, 0, immediate_vector, 0, half, 0, 0,
			};

			token_list result{tokens[0], 0};
			auto declared = false;
			auto weighed = !mix_register;
			auto sampled = 0u;
			auto written = 0u;
			for (auto& instruction : instructions)
			{
				const auto opcode = get_opcode(instruction);
				if (opcode == opcode_dcl_resource && !declared)
				{
					for (const auto& layer : layers)
					{
						auto declaration = instruction;
						declaration[2] = layer.specular_register;
						result.insert(result.end(), declaration.begin(), declaration.end());
					}

					declared = true;
				}

				if (!has_position && opcode >= opcode_dcl_input && opcode <= opcode_dcl_input_ps_siv)
				{
					result.insert(result.end(), {make_opcode(opcode_dcl_input_ps_siv, 4) | 4 << 11, 0x00101032, 0, position_input}); // linear noperspective v0.xy
					has_position = true;
				}

				const auto is_plain = [&](const std::size_t length, const std::uint32_t value)
				{
					return instruction.size() == length && instruction[length - 5] == immediate_vector && std::count(instruction.end() - 4, instruction.end(), value) == 3;
				};
				if (opcode == opcode_mov && instruction.size() == 8 && get_type(instruction[1]) == operand_output && instruction[2] == target && instruction[3] == immediate_vector
					&& (instruction[1] & red_green) == red_green && instruction[4] == plain)
				{
					instruction[1] &= ~red_green;
					if (instruction[1] & 0xF0)
					{
						result.insert(result.end(), instruction.begin(), instruction.end());
					}

					result.insert(result.end(), mixed.begin(), mixed.end());
					result.insert(result.end(), encoded.begin(), encoded.end());
					written += 2;
					continue;
				}

				if (opcode == opcode_add && is_plain(11, plain | 0x80000000)) // lerp(0.04, wet, amount)
				{
					result.insert(result.end(), mixed.begin(), mixed.end());
					result.push_back(make_opcode(opcode_add, 9));
					result.insert(result.end(), instruction.begin() + 1, instruction.begin() + 6);
					result.insert(result.end(), {0x80100246, 0x00000041, reflection});
					written++;
					continue;
				}

				if (opcode == opcode_mad && is_plain(13, plain))
				{
					result.push_back(make_opcode(opcode_mad, 10));
					result.insert(result.end(), instruction.begin() + 1, instruction.begin() + 8);
					result.insert(result.end(), {0x00100246, reflection});
					written++;
					continue;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
				const auto sample = read_sample(instruction);
				if (!sample)
				{
					continue;
				}

				if (mix_register && sample->texture[1] == *mix_register && !weighed)
				{
					const auto component = static_cast<std::uint32_t>(std::countr_zero(sample->target[0] >> 4 & 0xF));
					result.insert(result.end(), {make_opcode(opcode_mov, 5), 0x00100012, weight, 0x0010000A | component << 4, sample->target[1]});
					weighed = true;
				}

				const auto layer = std::ranges::find(layers, sample->texture[1], &specular_layer::color_register);
				if (layer == layers.end())
				{
					continue;
				}

				const auto layer_temp = temp + static_cast<std::uint32_t>(layer - layers.begin());
				auto specular = instruction;
				const auto operands = *read_sample(specular);
				operands.target[0] = 0x001000F2; // xyzw
				operands.target[1] = layer_temp;
				operands.texture[0] = (operands.texture[0] & ~0xFF0u) | 0xE40;
				operands.texture[1] = layer->specular_register;
				if ((sample->target[0] & 0x70) != 0x70 || (sample->texture[0] & 0x3F0) != 0x240)
				{
					return {};
				}

				result.insert(result.end(), specular.begin(), specular.end());
				result.insert(result.end(), {make_opcode(opcode_mul, 7), 0x00100072, sample->target[1], 0x00100246, sample->target[1], 0x00100FF6, layer_temp});
				sampled++;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && weighed && written == 2 && sampled == layers.size() ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<token_list> occlusion_code(const std::span<const std::uint32_t> tokens, const std::uint32_t occlusion_register)
		{
			const auto target = 2u; // gbuffer target, blue is the occlusion
			const auto blue = 0x40u;
			const auto one = std::bit_cast<std::uint32_t>(1.0f);
			auto instructions = split(tokens);
			std::optional<token_list> occlusion_sample;
			auto temp = 0u;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					temp = instruction[1];
					instruction[1] += 2;
				}

				if (get_opcode(instruction) == opcode_dcl_resource && instruction[2] == occlusion_register)
				{
					return {};
				}

				if (const auto sample = read_sample(instruction); sample && !occlusion_sample && get_type(*sample->uv) == operand_input)
				{
					occlusion_sample = instruction;
				}
			}

			if (!occlusion_sample || !temp)
			{
				return {};
			}

			const auto operands = *read_sample(*occlusion_sample);
			operands.target[0] = 0x00100012; // x
			operands.target[1] = temp;
			operands.texture[0] = (operands.texture[0] & ~0xFF0u) | 0xE40;
			operands.texture[1] = occlusion_register;

			token_list result{tokens[0], 0};
			auto declared = false;
			auto written = 0u;
			for (auto& instruction : instructions)
			{
				const auto opcode = get_opcode(instruction);
				if (opcode == opcode_dcl_resource && !declared)
				{
					auto declaration = instruction;
					declaration[2] = occlusion_register;
					result.insert(result.end(), declaration.begin(), declaration.end());
					declared = true;
				}

				const auto writes = (opcode == opcode_mov || opcode == opcode_mad) && get_type(instruction[1]) == operand_output && instruction[2] == target && instruction[1] & blue;
				if (!writes)
				{
					result.insert(result.end(), instruction.begin(), instruction.end());
					continue;
				}

				written++;
				result.insert(result.end(), occlusion_sample->begin(), occlusion_sample->end());
				const auto is_constant = opcode == opcode_mov && instruction.size() == 8 && get_type(instruction[3]) == operand_immediate && instruction[6] == one;
				const auto is_wet = opcode == opcode_mad && instruction.size() == 10 && (instruction[1] & 0xF0) == blue && (instruction[3] & 0x800FF000) == 0x00008000
					&& get_type(instruction[6]) == operand_temp && instruction[8] == 0x00004001 && instruction[9] == one;
				if (is_constant)
				{
					instruction[1] &= ~blue;
					if (instruction[1] & 0xF0)
					{
						result.insert(result.end(), instruction.begin(), instruction.end());
					}

					result.insert(result.end(), {make_opcode(opcode_mov, 5), 0x00102042, target, 0x0010000A, temp});
				}
				else if (is_wet) // lerp(1, wet, amount) gets the occlusion for the 1
				{
					auto dry = instruction;
					dry[1] = 0x00100012;
					dry[2] = temp + 1;
					result.insert(result.end(), dry.begin(), dry.end());
					result.insert(result.end(), {make_opcode(opcode_add, 7), 0x00100012, temp, 0x0010000A, temp, 0x00004001, std::bit_cast<std::uint32_t>(-1.0f)});
					result.insert(result.end(), {make_opcode(opcode_mad, 11), 0x00100012, temp, instruction[3] | 0x80000000, 0x00000041, instruction[4], instruction[5], 0x0010000A, temp, 0x0010000A, temp});
					result.insert(result.end(), {make_opcode(opcode_add, 7), 0x00102042, target, 0x0010000A, temp, 0x0010000A, temp + 1});
				}
				else
				{
					return {};
				}
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && written == 1 ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<token_list> soft_light_code(const std::span<const std::uint32_t> tokens, const std::uint32_t base_register) // PS of techset 5d0d1569a147e931
		{
			auto instructions = split(tokens);
			std::optional<token_list> base_sample;
			auto temp = 0u;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					temp = instruction[1];
					instruction[1] += 6;
				}

				if (get_opcode(instruction) == opcode_dcl_resource && instruction[2] == base_register)
				{
					return {};
				}

				if (const auto sample = read_sample(instruction); sample && !base_sample && get_type(*sample->uv) == operand_input)
				{
					base_sample = instruction;
				}
			}

			if (!base_sample || !temp)
			{
				return {};
			}

			const auto tile = temp, base = temp + 1, root = temp + 2, twice = temp + 3, dark = temp + 4, light = temp + 5;
			const auto operands = *read_sample(*base_sample);
			operands.target[0] = 0x00100072; // xyz
			operands.target[1] = base;
			operands.texture[0] = (operands.texture[0] & ~0xFF0u) | 0xE40;
			operands.texture[1] = base_register;

			constexpr auto target = 0x00100072u;
			constexpr auto source = 0x00100246u;
			constexpr auto negated = 0x80100246u;
			constexpr auto negate = 0x00000041u;
			const auto make_vector = [](const float value)
			{
				const auto bits = std::bit_cast<std::uint32_t>(value);
				return std::array{0x00004002u, bits, bits, bits, 0u};
			};
			const auto one = make_vector(1.0f);
			const auto minus_one = make_vector(-1.0f);
			const auto zero = make_vector(0.0f);
			const auto third = make_vector(1.0f / 3.0f);

			token_list result{tokens[0], 0};
			const auto emit = [&](std::initializer_list<token_list> parts)
			{
				const auto start = result.size();
				for (const auto& part : parts)
				{
					result.insert(result.end(), part.begin(), part.end());
				}

				result[start] |= static_cast<std::uint32_t>(result.size() - start) << 24;
			};
			const auto to_list = [](const auto& values) { return token_list(values.begin(), values.end()); };

			auto declared = false;
			auto written = 0u;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_resource && !declared)
				{
					auto declaration = instruction;
					declaration[2] = base_register;
					result.insert(result.end(), declaration.begin(), declaration.end());
					declared = true;
				}

				const auto opcode = get_opcode(instruction);
				const auto writes = (opcode == opcode_mad || opcode == opcode_mul || opcode == opcode_mov) && !(instruction[0] >> 31) && get_type(instruction[1]) == operand_output && instruction[2] == 0
					&& (instruction[1] & 0xF0) == 0x70;
				if (!writes)
				{
					result.insert(result.end(), instruction.begin(), instruction.end());
					continue;
				}

				written++;
				const auto lane = instruction[3] >> 4 & 0xFF;
				const auto has_grime = opcode == opcode_mad && instruction.size() == 9 && !(instruction[3] >> 31) && get_type(instruction[3]) == operand_temp && lane == (lane & 3) * 0x55;
				instruction[1] = target;
				instruction[2] = tile;
				result.insert(result.end(), instruction.begin(), instruction.end());
				result.insert(result.end(), base_sample->begin(), base_sample->end());
				emit({{opcode_sqrt, target, root, source, base}});
				emit({{opcode_add, target, twice, source, tile, source, tile}});
				emit({{opcode_add, target, dark, negated, negate, base}, to_list(one)});
				emit({{opcode_mad, target, dark, source, twice, source, dark, source, base}});
				emit({{opcode_mul, target, dark, source, dark, source, base}});
				emit({{opcode_add, target, twice, source, twice}, to_list(minus_one)});
				emit({{opcode_add, target, light, negated, negate, twice}, to_list(one)});
				emit({{opcode_max, target, twice, source, twice}, to_list(zero)});
				emit({{opcode_mul, target, root, source, root, source, twice}});
				emit({{opcode_mad, target, light, source, light, source, base, source, root}});
				emit({{opcode_dp3, 0x00100082, tile, source, tile}, to_list(third)});
				emit({{opcode_lt, 0x00100082, tile, 0x00004001, std::bit_cast<std::uint32_t>(0.5f), 0x0010003A, tile}});
				if (!has_grime)
				{
					emit({{opcode_movc, 0x00102072, 0, 0x00100FF6, tile, source, light, source, dark}});
					continue;
				}

				emit({{opcode_movc, target, dark, 0x00100FF6, tile, source, light, source, dark}});
				emit({{opcode_add, target, light, source, tile, negated, negate, dark}});
				emit({{opcode_mad, 0x00102072, 0, source, light, instruction[3], instruction[4], source, dark}}); // the grime covers the soft light too
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && written == 1 ? std::optional(std::move(result)) : std::nullopt;
		}

		struct shader_input
		{
			std::string name;
			std::uint32_t index;
			std::uint32_t location;
			std::uint32_t mask;
		};

		struct input_component
		{
			std::uint32_t location;
			std::uint32_t component;

			auto operator<=>(const input_component&) const = default;
		};

		using input_map = std::map<input_component, input_component>;

		bool move_input(std::uint32_t& operand, std::uint32_t& location, const input_map& inputs)
		{
			const auto mode = operand >> 2 & 3;
			const auto count = mode == 1 ? 4u : mode == 2 ? 1u : 0u; // swizzle, one component
			std::optional<std::uint32_t> target;
			std::array<std::optional<std::uint32_t>, 4> components;
			for (auto i = 0u; i < count; i++)
			{
				const auto found = inputs.find({location, operand >> (4 + i * 2) & 3});
				if (found == inputs.end())
				{
					continue;
				}

				if (target && *target != found->second.location)
				{
					return false;
				}

				target = found->second.location;
				components[i] = found->second.component;
			}

			const auto first = std::ranges::find_if(components, [](const auto& component) { return component.has_value(); });
			if (!target || first == components.end())
			{
				return false;
			}

			for (auto i = 0u; i < count; i++)
			{
				operand = (operand & ~(3u << (4 + i * 2))) | components[i].value_or(**first) << (4 + i * 2);
			}

			location = *target;
			return true;
		}

		std::optional<std::size_t> move_operand(token_list& instruction, std::size_t position, const input_map& inputs) // returns the position behind it
		{
			auto& operand = instruction[position++];
			const auto type = get_type(operand);
			const auto dimensions = operand >> 20 & 3;
			for (auto token = operand; token >> 31 && position < instruction.size(); position++)
			{
				token = instruction[position];
			}

			if (type == operand_immediate)
			{
				return position + ((operand & 3) == 2 ? 4 : 1);
			}

			for (auto i = 0u; i < dimensions; i++)
			{
				const auto representation = operand >> (22 + i * 3) & 7;
				if (representation == 0 || representation == 3)
				{
					if (position >= instruction.size() || (type == operand_input && !move_input(operand, instruction[position], inputs)))
					{
						return {};
					}

					position++;
				}

				if (representation == 2 || representation == 3)
				{
					const auto next = position < instruction.size() ? move_operand(instruction, position, inputs) : std::nullopt;
					if (!next)
					{
						return {};
					}

					position = *next;
				}

				if (representation == 1 || representation > 3)
				{
					return {};
				}
			}

			return position;
		}

		std::optional<token_list> world_code(const std::span<const std::uint32_t> tokens, const std::span<const std::uint32_t> world_tokens, const input_map& inputs, const std::uint32_t vertex_color,
			const std::span<const std::uint32_t> color_registers)
		{
			const auto is_input = [](const token_list& instruction) { return get_opcode(instruction) >= opcode_dcl_input && get_opcode(instruction) <= opcode_dcl_input_ps_siv; };
			token_list declarations;
			for (const auto& instruction : split(world_tokens))
			{
				if (is_input(instruction))
				{
					declarations.insert(declarations.end(), instruction.begin(), instruction.end());
				}
			}

			token_list result{tokens[0], 0};
			auto multiplied = 0u;
			auto in_code = false;
			for (auto& instruction : split(tokens))
			{
				if (is_input(instruction))
				{
					result.insert(result.end(), declarations.begin(), declarations.end());
					declarations.clear();
					continue;
				}

				if (in_code && get_opcode(instruction) != opcode_custom_data)
				{
					auto position = std::size_t{1};
					for (auto token = instruction[0]; token >> 31 && position < instruction.size(); position++)
					{
						token = instruction[position];
					}

					while (position < instruction.size())
					{
						const auto next = move_operand(instruction, position, inputs);
						if (!next)
						{
							return {};
						}

						position = *next;
					}
				}

				in_code |= get_opcode(instruction) == opcode_dcl_temps; // the last declaration
				result.insert(result.end(), instruction.begin(), instruction.end());
				const auto sample = read_sample(instruction);
				if (!sample || !std::ranges::contains(color_registers, sample->texture[1]))
				{
					continue;
				}

				if ((sample->target[0] & 0x70) != 0x70)
				{
					return {};
				}

				result.insert(result.end(), {make_opcode(opcode_mul, 7), 0x00100072, sample->target[1], identity_swizzle, sample->target[1], 0x00101246, vertex_color});
				multiplied++;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declarations.empty() && multiplied == color_registers.size() ? std::optional(std::move(result)) : std::nullopt;
		}

		struct mad_operands // plain operands only
		{
			std::uint32_t* target;
			std::uint32_t* factor;
			std::uint32_t* summand;
		};

		std::optional<mad_operands> read_mad(token_list& instruction)
		{
			if ((get_opcode(instruction) != opcode_mad) || instruction[0] >> 31)
			{
				return {};
			}

			std::array<std::size_t, 5> starts{1};
			for (auto i = 0u; i < 4; i++)
			{
				if (starts[i] >= instruction.size() || instruction[starts[i]] >> 31)
				{
					return {};
				}

				const auto type = get_type(instruction[starts[i]]);
				if (type != operand_temp && type != operand_input && type != operand_immediate)
				{
					return {};
				}

				starts[i + 1] = starts[i] + (type != operand_immediate ? 2 : (instruction[starts[i]] & 3) == 2 ? 5 : 2);
			}

			return starts[4] == instruction.size() && get_type(instruction[1]) == operand_temp
				? std::optional(mad_operands{&instruction[1], &instruction[starts[2]], &instruction[starts[3]]}) : std::nullopt;
		}

		std::vector<std::uint32_t> get_components(const std::uint32_t target)
		{
			std::vector<std::uint32_t> components;
			for (auto i = 0u; i < 4; i++)
			{
				if (target >> (4 + i) & 1)
				{
					components.push_back(i);
				}
			}

			return components;
		}

		std::optional<std::uint32_t> find_base_register(token_list& instruction) // position in the box x scale (zw) + base (xy)
		{
			const auto mad = read_mad(instruction);
			if (!mad || get_type(mad->factor[0]) != operand_input || get_type(mad->summand[0]) != operand_input || mad->factor[1] != mad->summand[1])
			{
				return {};
			}

			const auto components = get_components(mad->target[0]);
			const auto reads = [&](const std::uint32_t operand, const std::uint32_t first)
			{
				return (operand >> (4 + components[0] * 2) & 3) == first && (operand >> (4 + components[1] * 2) & 3) == first + 1;
			};
			return components.size() == 2 && reads(mad->factor[0], 2) && reads(mad->summand[0], 0) ? std::optional(mad->factor[1]) : std::nullopt;
		}

		bool is_normal_decode(token_list& instruction) // texel x 1.9921875 - 1
		{
			const auto mad = read_mad(instruction);
			return mad && get_type(mad->factor[0]) == operand_immediate && std::count(mad->factor + 1, mad->summand, std::bit_cast<std::uint32_t>(1.9921875f)) == 2;
		}

		token_list make_turn(const std::uint32_t* target, const std::uint32_t free_temp, const bool is_inverse) // cb0[3].zw = cosine and sine
		{
			const auto components = get_components(target[0]);
			const auto mask = [](const std::uint32_t component) { return 0x00100002u | 0x10u << component; };
			const auto select = [](const std::uint32_t component) { return 0x0010000Au | component << 4; };
			const auto constant = [](const std::uint32_t component) { return 0x0020800Au | component << 4; };
			const auto negate = 0x80000000u;
			const auto negated = 0x41u;
			token_list code;
			for (auto i = 0u; i < 2; i++)
			{
				const auto own = components[i];
				const auto other = components[1 - i];
				code.insert(code.end(), {make_opcode(opcode_mul, 8), mask(i), free_temp, select(other), target[1], constant(3), 0, 3});
				if ((i == 0) != is_inverse)
				{
					code.insert(code.end(), {make_opcode(opcode_mad, 11), mask(i), free_temp, select(own), target[1], constant(2), 0, 3, select(i) | negate, negated, free_temp});
				}
				else
				{
					code.insert(code.end(), {make_opcode(opcode_mad, 10), mask(i), free_temp, select(own), target[1], constant(2), 0, 3, select(i), free_temp});
				}
			}

			const auto swizzle = 0x00100006u | 1u << (4 + components[1] * 2);
			code.insert(code.end(), {make_opcode(opcode_mov, 5), target[0], target[1], swizzle, free_temp});
			return code;
		}

		std::optional<token_list> turn_code(const std::span<const std::uint32_t> tokens)
		{
			auto instructions = split(tokens);
			std::optional<std::uint32_t> uv_register; // the reveal mask has a lower one
			for (auto& instruction : instructions)
			{
				uv_register = std::max(uv_register, find_base_register(instruction));
			}

			if (!uv_register)
			{
				return {};
			}

			std::optional<std::uint32_t> free_temp;
			auto turned = false;
			token_list result{tokens[0], 0};
			for (auto i = std::size_t{}; i < instructions.size(); i++)
			{
				auto& instruction = instructions[i];
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					free_temp = instruction[1]++;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
				const auto is_uv = find_base_register(instruction) == uv_register;
				if (!free_temp || (!is_uv && !is_normal_decode(instruction)))
				{
					continue;
				}

				const auto target = read_mad(instruction)->target[0];
				const auto target_register = read_mad(instruction)->target[1];
				const auto is_summed_later = !is_uv && std::any_of(instructions.begin() + i + 1, instructions.end(), [&](token_list& later)
				{
					const auto mad = is_normal_decode(later) ? read_mad(later) : std::nullopt;
					return mad && get_type(mad->summand[0]) == operand_temp && mad->summand[1] == target_register;
				});
				if (is_summed_later)
				{
					continue;
				}

				const std::array operand{target, target_register};
				const auto turn = make_turn(operand.data(), *free_temp, !is_uv);
				result.insert(result.end(), turn.begin(), turn.end());
				turned |= is_uv;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return turned ? std::optional(std::move(result)) : std::nullopt;
		}

		struct reveal_code // the volume decals of BO3 use the box mask only as the threshold of the reveal map
		{
			std::size_t mask = 0; // mask x 0.998 + 0.001
			std::size_t coverage = 0;
			std::size_t color = 0;
		};

		std::optional<reveal_code> find_reveal_code(std::vector<token_list>& instructions, const std::uint32_t color_register)
		{
			reveal_code code;
			for (auto i = std::size_t{}; i < instructions.size(); i++)
			{
				auto& instruction = instructions[i];
				if (const auto sample = read_sample(instruction); sample && sample->texture[1] == color_register)
				{
					code.color = i;
				}

				if (const auto mad = !code.mask ? read_mad(instruction) : std::nullopt; mad && get_type(mad->factor[0]) == operand_immediate && mad->factor[1] == std::bit_cast<std::uint32_t>(0.998f))
				{
					code.mask = i;
				}

				if (code.mask && !code.coverage && get_opcode(instruction) == opcode_div)
				{
					code.coverage = i;
				}
			}

			const auto is_output = code.coverage && get_type(instructions[code.coverage][1]) == operand_output;
			return code.coverage && code.color && (is_output || code.color < code.coverage) ? std::optional(code) : std::nullopt;
		}

		std::optional<token_list> fade_code(const std::span<const std::uint32_t> tokens, const std::uint32_t color_register) // coverage x mask x color.w
		{
			auto instructions = split(tokens);
			const auto code = find_reveal_code(instructions, color_register);
			if (!code)
			{
				return {};
			}

			const auto x = 0x0010000Au;
			const auto y = 0x0010001Au;
			const auto z = 0x0010002Au;
			std::optional<std::uint32_t> free_temp;
			std::array<std::uint32_t, 2> coverage{};
			token_list result{tokens[0], 0};
			for (auto i = std::size_t{}; i < instructions.size(); i++)
			{
				auto& instruction = instructions[i];
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					free_temp = instruction[1]++;
				}

				if (i == code->mask)
				{
					result.insert(result.end(), {make_opcode(opcode_mov, 5), 0x00100012, *free_temp, instruction[3], instruction[4]});
				}

				if (i == code->coverage)
				{
					coverage = {instruction[1], instruction[2]};
					instruction[1] = 0x00100042; // z
					instruction[2] = *free_temp;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
				if (i == code->color)
				{
					auto alpha = instruction;
					const auto sample = *read_sample(alpha);
					sample.target[0] = 0x00100022; // y
					sample.target[1] = *free_temp;
					sample.texture[0] |= 0xFF0; // wwww
					result.insert(result.end(), alpha.begin(), alpha.end());
				}

				if (i == code->coverage)
				{
					result.insert(result.end(), {make_opcode(opcode_mul, 7), 0x00100042, *free_temp, z, *free_temp, x, *free_temp});
				}

				if (i == std::max(code->coverage, code->color))
				{
					result.insert(result.end(), {make_opcode(opcode_mul, 7), coverage[0], coverage[1], z, *free_temp, y, *free_temp});
				}
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return result;
		}

		std::optional<token_list> cut_code(const std::span<const std::uint32_t> tokens, const std::uint32_t color_register) // stock lit_alphatest: color.w < 0.5
		{
			auto instructions = split(tokens);
			std::optional<std::uint32_t> free_temp;
			token_list result{tokens[0], 0};
			auto is_cut = false;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					free_temp = instruction[1]++;
				}

				const auto sample = is_cut ? std::nullopt : read_sample(instruction);
				if (sample && free_temp && sample->texture[1] == color_register)
				{
					auto alpha = instruction;
					const auto operands = *read_sample(alpha);
					operands.target[0] = 0x00100012; // x
					operands.target[1] = *free_temp;
					operands.texture[0] |= 0xFF0; // wwww
					result.insert(result.end(), alpha.begin(), alpha.end());
					result.insert(result.end(), {make_opcode(opcode_lt, 7), 0x00100012, *free_temp, 0x0010000A, *free_temp, 0x00004001, std::bit_cast<std::uint32_t>(0.5f)});
					result.insert(result.end(), {make_opcode(opcode_discard, 3) | 0x40000, 0x0010000A, *free_temp});
					is_cut = true;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return is_cut ? std::optional(std::move(result)) : std::nullopt;
		}

		bool is_opacity(const token_list& instruction, const std::uint32_t color_register) // color.w x vertex alpha
		{
			const auto reads = [&](const std::size_t color, const std::size_t input)
			{
				return instruction[color] == 0x0010003A && instruction[color + 1] == color_register && (instruction[input] & ~0x30u) == 0x0010100A;
			};
			return get_opcode(instruction) == opcode_mul && instruction.size() == 7 && (instruction[1] & 0xFF) == 0x82 && (reads(3, 5) || reads(5, 3));
		}

		std::optional<std::uint32_t> find_view_angle(token_list& instruction) // uv of the reflectance table = (N.V, gloss) x 0.984375 + 0.0078125
		{
			const auto mad = read_mad(instruction);
			const auto is_table_uv = mad && get_type(instruction[3]) == operand_temp && get_type(mad->factor[0]) == operand_immediate
				&& std::count(mad->factor + 1, mad->summand, std::bit_cast<std::uint32_t>(0.984375f)) == 2;
			return is_table_uv ? std::optional(get_components(mad->target[0])[0]) : std::nullopt;
		}

		// T9 glass: opacity + (1 - opacity) x (1 - N.V)^3.4, and the light it mirrors is not multiplied by the opacity
		std::optional<token_list> tint_glow_code(const std::span<const std::uint32_t> tokens, const std::uint32_t tint_offset) // vertex colour x glow + light
		{
			auto instructions = split(tokens);
			std::optional<std::uint32_t> free_temp;
			token_list result{tokens[0], 0};
			auto count = 0u;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_constant_buffer && instruction[2] == 0)
				{
					instruction[3] = std::max(instruction[3], tint_offset / 16u + 1u);
				}

				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					free_temp = instruction[1]++;
				}

				const auto mad = free_temp ? read_mad(instruction) : std::nullopt;
				if (mad && mad->target[0] == 0x00100072 && instruction[3] == 0x00101246 && get_type(mad->factor[0]) == operand_temp && (mad->factor[0] >> 4 & 0xFF) % 0x55 == 0)
				{
					result.insert(result.end(), {make_opcode(opcode_mul, 8), 0x00100072, *free_temp, instruction[3], instruction[4], 0x00208246, 0, tint_offset / 16u});
					instruction[3] = 0x00100246;
					instruction[4] = *free_temp;
					count++;
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return count == 1 ? std::optional(std::move(result)) : std::nullopt;
		}

		bool is_reveal_opacity(const token_list& instruction, const std::uint32_t reveal_register) // div_sat r.w, r.w, x
		{
			const auto saturate = 1u << 13;
			return get_opcode(instruction) == opcode_div && instruction[0] & saturate && instruction.size() == 7 && instruction[1] == 0x00100082 && instruction[2] == reveal_register
				&& instruction[3] == 0x0010003A && instruction[4] == reveal_register;
		}

		std::optional<token_list> glaze_code(const std::span<const std::uint32_t> tokens)
		{
			auto instructions = split(tokens);
			std::optional<std::uint32_t> free_temp;
			std::optional<std::uint32_t> color_register;
			std::optional<std::array<std::uint32_t, 2>> opacity;
			auto has_reveal = false;
			auto has_edge = false;
			auto is_done = false;
			token_list result{tokens[0], 0};
			const auto one = std::bit_cast<std::uint32_t>(1.0f);
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					free_temp = instruction[1]++;
				}

				if (const auto sample = read_sample(instruction); sample && !color_register && sample->texture[1] == 0)
				{
					color_register = sample->target[1]; // the reveal map is read into its w
					has_reveal = sample->target[0] == 0x00100082;
				}

				const auto is_opacity_code = free_temp && color_register && !opacity
					&& (has_reveal ? is_reveal_opacity(instruction, *color_register) : is_opacity(instruction, *color_register));
				if (is_opacity_code)
				{
					opacity = {instruction[1], instruction[2]};
				}

				const auto mad = has_edge && !is_done ? read_mad(instruction) : std::nullopt;
				if (mad && mad->target[0] == 0x00100072 && mad->target[1] == *color_register && get_type(mad->factor[0]) == operand_temp
					&& mad->factor[1] == *color_register && get_type(mad->summand[0]) == operand_temp)
				{
					result.insert(result.end(), {make_opcode(opcode_div, 7), mad->target[0], mad->summand[1], mad->summand[0], mad->summand[1], 0x00100006, *free_temp});
					is_done = true;
				}

				if (get_opcode(instruction) == opcode_ret && opacity && get_type((*opacity)[0]) == operand_output)
				{
					result.insert(result.end(), {make_opcode(opcode_mov, 5), (*opacity)[0], (*opacity)[1], 0x0010000A, *free_temp});
				}

				result.insert(result.end(), instruction.begin(), instruction.end());
				if (is_opacity_code)
				{
					result[result.size() - 6] = 0x00100022; // y
					result[result.size() - 5] = *free_temp;
					if (get_type((*opacity)[0]) == operand_temp)
					{
						result.insert(result.end(), {make_opcode(opcode_mov, 5), (*opacity)[0], (*opacity)[1], 0x0010001A, *free_temp});
					}
				}

				const auto angle = opacity && !has_edge ? find_view_angle(instruction) : std::nullopt;
				if (!angle)
				{
					continue;
				}

				const auto component = instruction[3] >> (4 + *angle * 2) & 3;
				const auto x = 0x0010000Au;
				const auto y = 0x0010001Au;
				const auto temp = *free_temp;
				result.insert(result.end(), {make_opcode(opcode_mad, 9), 0x00100012, temp, 0x0010000Au | component << 4, instruction[4], 0x00004001, std::bit_cast<std::uint32_t>(-1.0f), 0x00004001, one});
				result.insert(result.end(), {make_opcode(opcode_max, 7), 0x00100012, temp, x, temp, 0x00004001, std::bit_cast<std::uint32_t>(0.000001f)});
				result.insert(result.end(), {make_opcode(opcode_log, 5), 0x00100012, temp, x, temp});
				result.insert(result.end(), {make_opcode(opcode_mul, 7), 0x00100012, temp, x, temp, 0x00004001, std::bit_cast<std::uint32_t>(3.4f)});
				result.insert(result.end(), {make_opcode(opcode_exp, 5), 0x00100012, temp, x, temp});
				result.insert(result.end(), {make_opcode(opcode_mad, 10), 0x00100022, temp, x | 0x80000000u, 0x41, temp, y, temp, y, temp});
				result.insert(result.end(), {make_opcode(opcode_mad, 9), 0x00100012, temp, x, temp, 0x00004001, one, y, temp});
				result.insert(result.end(), {make_opcode(opcode_max, 7), 0x00100012, temp, x, temp, 0x00004001, std::bit_cast<std::uint32_t>(0.001f)});
				if (get_type((*opacity)[0]) == operand_temp)
				{
					result.insert(result.end(), {make_opcode(opcode_mov, 5), (*opacity)[0], (*opacity)[1], x, temp});
				}

				has_edge = true;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return is_done ? std::optional(std::move(result)) : std::nullopt;
		}

		void add_md5_block(std::array<std::uint32_t, 4>& state, const std::uint8_t* block)
		{
			constexpr std::uint32_t shifts[4][4]{{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};
			std::array<std::uint32_t, 16> words;
			std::memcpy(words.data(), block, sizeof(words));
			auto [a, b, c, d] = state;
			for (auto i = 0u; i < 64; i++)
			{
				const auto round = i / 16;
				const auto mixed = round == 0 ? (b & c) | (~b & d) : round == 1 ? (d & b) | (~d & c) : round == 2 ? b ^ c ^ d : c ^ (b | ~d);
				const auto index = round == 0 ? i : round == 1 ? 5 * i + 1 : round == 2 ? 3 * i + 5 : 7 * i;
				const auto constant = static_cast<std::uint32_t>(std::abs(std::sin(i + 1.0)) * 4294967296.0);
				const auto sum = a + mixed + constant + words[index % 16];
				a = d;
				d = c;
				c = b;
				b += std::rotl(sum, static_cast<int>(shifts[round][i % 4]));
			}

			state = {state[0] + a, state[1] + b, state[2] + c, state[3] + d};
		}

		std::array<std::uint32_t, 4> get_checksum(const std::span<const std::uint8_t> data) // MD5 with the length in front of the last block
		{
			std::array<std::uint32_t, 4> state{0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
			const auto bit_count = static_cast<std::uint32_t>(data.size() * 8);
			const auto end_mark = bit_count >> 2 | 1;
			const auto rest = data.size() % 64;
			for (auto i = std::size_t{}; i + 64 <= data.size(); i += 64)
			{
				add_md5_block(state, data.data() + i);
			}

			std::array<std::uint8_t, 64> last{};
			const auto offset = rest >= 56 ? 0u : 4u;
			std::memcpy(last.data() + offset, data.data() + data.size() - rest, rest);
			last[offset + rest] = 0x80;
			if (rest >= 56)
			{
				add_md5_block(state, last.data());
				last = {};
			}

			std::memcpy(last.data(), &bit_count, sizeof(bit_count));
			std::memcpy(last.data() + 60, &end_mark, sizeof(end_mark));
			add_md5_block(state, last.data());
			return state;
		}

		std::uint32_t read_word(const std::span<const std::uint8_t> data, const std::size_t offset)
		{
			std::uint32_t value{};
			if (offset + sizeof(value) <= data.size())
			{
				std::memcpy(&value, data.data() + offset, sizeof(value));
			}

			return value;
		}

		void write_word(std::vector<std::uint8_t>& data, const std::size_t offset, const std::uint32_t value)
		{
			std::memcpy(data.data() + offset, &value, sizeof(value));
		}

		std::vector<std::uint8_t> read_part(const std::span<const std::uint8_t> program, const std::initializer_list<std::uint32_t> names)
		{
			for (auto i = 0u; i < read_word(program, 28); i++)
			{
				const auto offset = read_word(program, 32 + i * sizeof(std::uint32_t));
				const auto size = read_word(program, offset + 4);
				if (std::ranges::contains(names, read_word(program, offset)) && offset + 8ull + size <= program.size())
				{
					return {program.begin() + offset + 8, program.begin() + offset + 8 + size};
				}
			}

			return {};
		}

		std::vector<shader_input> read_inputs(const std::span<const std::uint8_t> signature)
		{
			std::vector<shader_input> inputs;
			const auto record_size = 24u;
			for (auto i = 0u; signature.size() >= 8 && i < read_word(signature, 0) && 8 + (i + 1) * record_size <= signature.size(); i++)
			{
				const auto record = 8 + i * record_size;
				const auto name = read_word(signature, record);
				if (name < signature.size())
				{
					inputs.push_back({reinterpret_cast<const char*>(signature.data() + name), read_word(signature, record + 4), read_word(signature, record + 16), read_word(signature, record + 20) & 0xF});
				}
			}

			return inputs;
		}

		std::optional<std::vector<std::uint8_t>> patch_program(const std::span<const std::uint8_t> program, const std::function<std::optional<token_list>(const token_list&)>& patch,
			const std::vector<std::uint8_t>& input_signature = {})
		{
			const auto header_size = std::size_t{32};
			const auto part_count = read_word(program, 28);
			std::vector<std::uint8_t> result(header_size + part_count * sizeof(std::uint32_t));
			if (program.size() < result.size())
			{
				return {};
			}

			std::memcpy(result.data(), program.data(), header_size);
			auto patched = false;
			for (auto i = 0u; i < part_count; i++)
			{
				const auto offset = read_word(program, header_size + i * sizeof(std::uint32_t));
				const auto fourcc = read_word(program, offset);
				const auto size = read_word(program, offset + 4);
				if (offset + 8ull + size > program.size())
				{
					return {};
				}

				write_word(result, header_size + i * sizeof(std::uint32_t), static_cast<std::uint32_t>(result.size()));
				auto body = std::vector(program.begin() + offset + 8, program.begin() + offset + 8 + size);
				if (fourcc == input_signature_name && !input_signature.empty())
				{
					body = input_signature;
				}

				if (fourcc == 0x58454853 || fourcc == 0x52444853) // SHEX, SHDR
				{
					token_list tokens(size / sizeof(std::uint32_t));
					std::memcpy(tokens.data(), body.data(), tokens.size() * sizeof(std::uint32_t));
					const auto code = patch(tokens);
					if (!code)
					{
						return {};
					}

					body.resize(code->size() * sizeof(std::uint32_t));
					std::memcpy(body.data(), code->data(), body.size());
					patched = true;
				}

				const auto start = result.size();
				result.resize(start + 8);
				write_word(result, start, fourcc);
				write_word(result, start + 4, static_cast<std::uint32_t>(body.size()));
				result.insert(result.end(), body.begin(), body.end());
			}

			write_word(result, 24, static_cast<std::uint32_t>(result.size()));
			const auto checksum = get_checksum(std::span(result).subspan(20));
			std::memcpy(result.data() + 4, checksum.data(), sizeof(checksum));
			return patched ? std::optional(std::move(result)) : std::nullopt;
		}
	}

	std::optional<std::vector<std::uint8_t>> multiply_textures(const std::span<const std::uint8_t> program, const std::span<const std::uint32_t> color_registers, const std::uint32_t factor_register, const bool with_alpha,
		const std::array<float, 2>& scale, const float strength)
	{
		return patch_program(program, [&](const token_list& tokens) { return multiply_code(tokens, color_registers, factor_register, with_alpha, scale, strength); });
	}

	std::optional<std::vector<std::uint8_t>> read_gloss(const std::span<const std::uint8_t> program, const std::uint32_t color_register, const std::uint32_t gloss_register, const std::uint32_t range_offset)
	{
		return patch_program(program, [&](const token_list& tokens) { return gloss_code(tokens, color_register, gloss_register, range_offset); });
	}

	std::optional<std::vector<std::uint8_t>> read_occlusion(const std::span<const std::uint8_t> program, const std::uint32_t occlusion_register)
	{
		return patch_program(program, [&](const token_list& tokens) { return occlusion_code(tokens, occlusion_register); });
	}

	std::optional<std::vector<std::uint8_t>> read_specular(const std::span<const std::uint8_t> program, const std::span<const specular_layer> layers, const std::optional<std::uint32_t> mix_register)
	{
		return patch_program(program, [&](const token_list& tokens) { return specular_code(tokens, layers, mix_register); });
	}

	std::optional<std::vector<std::uint8_t>> soft_light(const std::span<const std::uint8_t> program, const std::uint32_t base_register)
	{
		return patch_program(program, [&](const token_list& tokens) { return soft_light_code(tokens, base_register); });
	}

	std::optional<std::vector<std::uint8_t>> make_world(const std::span<const std::uint8_t> program, const std::span<const std::uint8_t> world_program, const std::span<const std::uint32_t> color_registers)
	{
		const auto signature = read_part(world_program, {input_signature_name});
		const auto world_inputs = read_inputs(signature);
		input_map inputs;
		for (const auto& input : read_inputs(read_part(program, {input_signature_name})))
		{
			const auto found = std::ranges::find_if(world_inputs, [&](const shader_input& candidate) { return candidate.name == input.name && candidate.index == input.index; });
			for (auto i = 0u; found != world_inputs.end() && i < 4; i++)
			{
				const auto target = i + std::countr_zero(found->mask);
				if (const auto source = i + std::countr_zero(input.mask); source < 4 && target < 4 && input.mask >> source & 1)
				{
					inputs[{input.location, source}] = {found->location, target};
				}
			}
		}

		const auto color = std::ranges::find_if(world_inputs, [](const shader_input& input) { return input.name == "COLOR" && input.index == 0; });
		const auto code = read_part(world_program, {0x58454853, 0x52444853});
		token_list world_tokens(code.size() / sizeof(std::uint32_t));
		std::memcpy(world_tokens.data(), code.data(), world_tokens.size() * sizeof(std::uint32_t));
		if (color == world_inputs.end() || world_tokens.size() < 2)
		{
			return {};
		}

		return patch_program(program, [&](const token_list& tokens) { return world_code(tokens, world_tokens, inputs, color->location, color_registers); }, signature);
	}

	bool has_same_outputs(const std::span<const std::uint8_t> program, const std::span<const std::uint8_t> other_program)
	{
		const auto outputs = read_part(program, {output_signature_name});
		return !outputs.empty() && std::ranges::equal(outputs, read_part(other_program, {output_signature_name}));
	}

	std::optional<std::vector<std::uint8_t>> turn_decal(const std::span<const std::uint8_t> program)
	{
		return patch_program(program, [](const token_list& tokens) { return turn_code(tokens); });
	}

	std::optional<std::vector<std::uint8_t>> fade_decal(const std::span<const std::uint8_t> program, const std::uint32_t color_register)
	{
		return patch_program(program, [&](const token_list& tokens) { return fade_code(tokens, color_register); });
	}

	std::optional<std::vector<std::uint8_t>> cut_out(const std::span<const std::uint8_t> program, const std::uint32_t color_register)
	{
		return patch_program(program, [&](const token_list& tokens) { return cut_code(tokens, color_register); });
	}

	std::optional<std::vector<std::uint8_t>> glaze(const std::span<const std::uint8_t> program)
	{
		return patch_program(program, [](const token_list& tokens) { return glaze_code(tokens); });
	}

	std::optional<std::vector<std::uint8_t>> tint_glow(const std::span<const std::uint8_t> program, const std::uint32_t tint_offset)
	{
		return patch_program(program, [&](const token_list& tokens) { return tint_glow_code(tokens, tint_offset); });
	}
}
