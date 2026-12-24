#include <std_include.hpp>

#include "shader_patch.hpp"

namespace zonetool::t9::converter::t7::shader_patch
{
	namespace
	{
		using token_list = std::vector<std::uint32_t>;

		enum shader_opcode : std::uint32_t
		{
			opcode_custom_data = 0x35,
			opcode_mov = 0x36,
			opcode_mul = 0x38,
			opcode_sample = 0x45,
			opcode_dcl_resource = 0x58,
			opcode_dcl_temps = 0x68,
		};

		enum operand_type : std::uint32_t
		{
			operand_temp = 0x0,
			operand_input = 0x1,
			operand_resource = 0x7,
		};

		struct sample_operands
		{
			std::uint32_t* target; // operand and register of the target, uv, texture and sampler
			std::uint32_t* uv;
			std::uint32_t* texture;
		};

		constexpr auto identity_swizzle = 0x00100E46u;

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

		std::optional<token_list> multiply_code(const std::span<const std::uint32_t> tokens, const std::span<const std::uint32_t> color_registers, const std::uint32_t factor_register)
		{
			auto instructions = split(tokens);
			std::optional<token_list> plain_sample;
			std::optional<std::uint32_t> factor_temp;
			for (auto& instruction : instructions)
			{
				if (get_opcode(instruction) == opcode_dcl_temps)
				{
					factor_temp = instruction[1]++;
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
			factor.target[0] = 0x00100072; // xyz
			factor.target[1] = *factor_temp;
			factor.texture[0] = (factor.texture[0] & ~0xFF0u) | 0xE40;
			factor.texture[1] = factor_register;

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

				const auto factor_operand = 0x00100006u | (sample->texture[0] & 0xFF0);
				result.insert(result.end(), plain_sample->begin(), plain_sample->end());
				result.insert(result.end(), {make_opcode(opcode_mov, 5), 0x00100082, *factor_temp, 0x00004001, std::bit_cast<std::uint32_t>(1.0f)}); // w
				result.insert(result.end(), {make_opcode(opcode_mul, 7), sample->target[0], sample->target[1], identity_swizzle, sample->target[1], factor_operand, *factor_temp});
				multiplied++;
			}

			result[1] = static_cast<std::uint32_t>(result.size());
			return declared && multiplied >= color_registers.size() ? std::optional(std::move(result)) : std::nullopt;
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
	}

	std::optional<std::vector<std::uint8_t>> multiply_textures(const std::span<const std::uint8_t> program, const std::span<const std::uint32_t> color_registers, const std::uint32_t factor_register)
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
			if (fourcc == 0x58454853 || fourcc == 0x52444853) // SHEX, SHDR
			{
				token_list tokens(size / sizeof(std::uint32_t));
				std::memcpy(tokens.data(), body.data(), tokens.size() * sizeof(std::uint32_t));
				const auto code = multiply_code(tokens, color_registers, factor_register);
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
