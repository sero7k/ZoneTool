#include <std_include.hpp>
#include "dxbc_trace.hpp"

namespace dxbc
{
	namespace
	{
		enum opcode : std::uint32_t
		{
			opcode_add = 0,
			opcode_custom_data = 53,
			opcode_mad = 50,
			opcode_mov = 54,
			opcode_movc = 55,
			opcode_mul = 56,
			opcode_sample = 69,
			opcode_sample_l = 72,
			opcode_sample_d = 73,
			opcode_sample_b = 74,
			opcode_dcl_first = 88,
			opcode_dcl_input_ps = 98,
			opcode_dcl_last = 106,
		};

		enum operand_type : std::uint32_t
		{
			operand_temp = 0,
			operand_input = 1,
			operand_output = 2,
			operand_literal = 4,
			operand_resource = 7,
			operand_constant_buffer = 8,
		};

		struct operand
		{
			std::uint32_t type = ~0u;
			std::uint32_t mask = 0;
			std::array<std::uint8_t, 4> swizzle{0, 1, 2, 3};
			std::array<std::uint32_t, 3> indices{};
			std::array<float, 4> literals{};
			bool negative = false;
			bool absolute = false;
			bool relative = false;
		};

		struct reader
		{
			std::span<const std::uint32_t> tokens;
			std::size_t position = 0;

			std::uint32_t next()
			{
				if (this->position >= this->tokens.size())
				{
					throw std::runtime_error("shader token out of bounds");
				}

				return this->tokens[this->position++];
			}

			operand read_operand()
			{
				operand result;
				const auto token = this->next();
				const auto component_count = token & 3;
				const auto selection = (token >> 2) & 3;
				result.type = (token >> 12) & 0xFF;
				if (component_count == 1)
				{
					result.mask = 1;
					result.swizzle = {};
				}
				else if (component_count == 2 && selection == 0)
				{
					result.mask = (token >> 4) & 0xF;
				}
				else if (component_count == 2 && selection == 1)
				{
					for (auto i = 0; i < 4; i++)
					{
						result.swizzle[i] = static_cast<std::uint8_t>((token >> (4 + i * 2)) & 3);
					}
				}
				else if (component_count == 2)
				{
					result.swizzle.fill(static_cast<std::uint8_t>((token >> 4) & 3));
				}

				for (auto extended = token >> 31; extended;)
				{
					const auto modifier = this->next();
					if ((modifier & 0x3F) == 1)
					{
						result.negative = (modifier >> 6) & 1;
						result.absolute = (modifier >> 7) & 1;
					}

					extended = modifier >> 31;
				}

				if (result.type == operand_literal)
				{
					for (auto i = 0u; i < (component_count == 1 ? 1u : 4u); i++)
					{
						result.literals[i] = std::bit_cast<float>(this->next());
					}

					return result;
				}

				for (auto i = 0u; i < ((token >> 20) & 3); i++)
				{
					const auto representation = (token >> (22 + i * 3)) & 7;
					if (representation == 0 || representation == 3)
					{
						result.indices[i] = this->next();
					}

					if (representation >= 2)
					{
						result.relative = true;
						this->read_operand();
					}
				}

				return result;
			}
		};

		std::span<const std::uint8_t> find_part(const std::uint8_t* bytecode, const std::size_t size, const std::string_view name)
		{
			std::uint32_t count{};
			if (size < 32 || std::memcmp(bytecode, "DXBC", 4) != 0)
			{
				return {};
			}

			std::memcpy(&count, bytecode + 28, sizeof(count));
			for (auto i = 0u; i < count && 36 + i * 4 <= size; i++)
			{
				std::uint32_t offset{};
				std::uint32_t part_size{};
				std::memcpy(&offset, bytecode + 32 + i * 4, sizeof(offset));
				if (offset + 8ull > size)
				{
					return {};
				}

				std::memcpy(&part_size, bytecode + offset + 4, sizeof(part_size));
				if (std::memcmp(bytecode + offset, name.data(), 4) == 0 && offset + 8ull + part_size <= size)
				{
					return {bytecode + offset + 8, part_size};
				}
			}

			return {};
		}

		std::uint32_t read_color_mask(const std::span<const std::uint8_t> signature)
		{
			const auto element_size = 24u;
			std::uint32_t count{};
			if (signature.size() >= 8)
			{
				std::memcpy(&count, signature.data(), sizeof(count));
			}

			auto mask = 0u;
			for (auto i = 0u; i < count && 8ull + (i + 1) * element_size <= signature.size(); i++)
			{
				std::uint32_t element[6];
				std::memcpy(element, signature.data() + 8 + i * element_size, sizeof(element));
				if (element[0] < signature.size() && std::string_view(reinterpret_cast<const char*>(signature.data()) + element[0]) == "COLOR" && element[1] == 0)
				{
					mask |= (element[5] >> 8) & 0xF;
				}
			}

			return mask;
		}

		class tracer
		{
		public:
			tracer(pixel_shader& shader, const std::uint32_t constant_buffer)
				: shader_(shader), constant_buffer_(constant_buffer)
			{
			}

			void run(reader tokens)
			{
				tokens.position = 2;
				while (tokens.position < tokens.tokens.size())
				{
					const auto start = tokens.position;
					const auto token = tokens.next();
					const auto operation = token & 0x7FF;
					if (operation == opcode_custom_data)
					{
						tokens.position = start + std::max(tokens.next(), 2u);
						continue;
					}

					for (auto extended = token >> 31; extended;)
					{
						extended = tokens.next() >> 31;
					}

					const auto length = std::max((token >> 24) & 0x7F, 1u);
					const auto is_declaration = (operation >= opcode_dcl_first && operation <= opcode_dcl_last) || operation >= 143;
					if (!is_declaration)
					{
						this->trace(operation, tokens, start + length);
					}

					tokens.position = start + length;
				}
			}

		private:
			pixel_shader& shader_;
			std::uint32_t constant_buffer_;
			std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> temps_;

			std::uint32_t add(value&& entry)
			{
				this->shader_.values.emplace_back(std::move(entry));
				return static_cast<std::uint32_t>(this->shader_.values.size() - 1);
			}

			std::uint32_t load(const operand& source, const std::uint32_t component)
			{
				const auto channel = source.swizzle[component];
				value entry{};
				entry.component = channel;
				entry.index = source.indices[0];
				switch (source.type)
				{
				case operand_literal:
					entry.kind = value_kind::literal;
					entry.number = source.negative ? -source.literals[channel] : source.literals[channel];
					return this->add(std::move(entry));
				case operand_input:
					entry.kind = value_kind::input;
					break;
				case operand_constant_buffer:
					entry.kind = source.indices[0] == this->constant_buffer_ && !source.relative ? value_kind::constant : value_kind::unknown;
					entry.index = source.indices[1] * 16 + channel * 4;
					break;
				case operand_temp:
					if (const auto found = this->temps_.find({source.indices[0], channel}); found != this->temps_.end())
					{
						if (!source.negative && !source.absolute)
						{
							return found->second;
						}

						entry = this->shader_.values[found->second];
						if (source.absolute || entry.kind == value_kind::add || entry.kind == value_kind::unknown)
						{
							entry = {.kind = value_kind::multiply, .operands = {found->second}};
						}
					}
					break;
				default:
					break;
				}

				entry.negative ^= source.negative;
				return this->add(std::move(entry));
			}

			void store(const operand& target, const std::uint32_t component, const std::uint32_t index)
			{
				if (target.type == operand_temp)
				{
					this->temps_[{target.indices[0], component}] = index;
				}
				else if (target.type == operand_output)
				{
					this->shader_.outputs[{target.indices[0], component}] = index;
				}
			}

			void trace(const std::uint32_t operation, reader& tokens, const std::size_t end)
			{
				if (tokens.position >= end)
				{
					return;
				}

				std::vector<operand> operands;
				while (tokens.position < end)
				{
					operands.push_back(tokens.read_operand());
				}

				const auto& target = operands.front();
				std::vector<std::pair<std::uint32_t, std::uint32_t>> results; // a source can be the target too
				for (auto c = 0u; c < 4; c++)
				{
					if (target.mask >> c & 1)
					{
						results.emplace_back(c, this->evaluate(operation, operands, c));
					}
				}

				for (const auto& [component, index] : results)
				{
					this->store(target, component, index);
				}
			}

			std::uint32_t evaluate(const std::uint32_t operation, const std::vector<operand>& operands, const std::uint32_t c)
			{
				switch (operation)
				{
				case opcode_mov:
					return this->load(operands[1], c);
				case opcode_add:
					return this->add({.kind = value_kind::add, .operands = {this->load(operands[1], c), this->load(operands[2], c)}});
				case opcode_mul:
					return this->add({.kind = value_kind::multiply, .operands = {this->load(operands[1], c), this->load(operands[2], c)}});
				case opcode_mad:
				{
					const auto product = this->add({.kind = value_kind::multiply, .operands = {this->load(operands[1], c), this->load(operands[2], c)}});
					return this->add({.kind = value_kind::add, .operands = {product, this->load(operands[3], c)}});
				}
				case opcode_sample:
				case opcode_sample_l:
				case opcode_sample_d:
				case opcode_sample_b:
				{
					value entry{.kind = value_kind::sample, .component = operands[2].swizzle[c], .index = operands[2].indices[0]};
					entry.operands = {this->load(operands[1], 0), this->load(operands[1], 1)};
					return this->add(std::move(entry));
				}
				default:
				{
					value entry{};
					for (auto i = 1u; i < operands.size(); i++)
					{
						entry.operands.push_back(this->load(operands[i], c));
					}

					return this->add(std::move(entry));
				}
				}
			}
		};
	}

	pixel_shader::pixel_shader(const std::uint8_t* bytecode, const std::size_t size, const std::uint32_t constant_buffer)
	{
		auto code = find_part(bytecode, size, "SHEX");
		if (code.empty())
		{
			code = find_part(bytecode, size, "SHDR");
		}

		std::vector<std::uint32_t> tokens(code.size() / sizeof(std::uint32_t));
		std::memcpy(tokens.data(), code.data(), tokens.size() * sizeof(std::uint32_t));
		this->color_mask = read_color_mask(find_part(bytecode, size, "ISGN"));
		if (tokens.size() > 2)
		{
			tracer(*this, constant_buffer).run({tokens});
		}
	}

	std::vector<std::uint32_t> pixel_shader::find_all(const std::uint32_t root) const
	{
		std::vector<bool> seen(this->values.size());
		std::vector<std::uint32_t> found{root};
		seen[root] = true;
		for (std::size_t i = 0; i < found.size(); i++)
		{
			for (const auto operand : this->values[found[i]].operands)
			{
				if (!seen[operand])
				{
					seen[operand] = true;
					found.push_back(operand);
				}
			}
		}

		return found;
	}

	std::vector<std::uint32_t> pixel_shader::flatten(const std::uint32_t root, const value_kind kind) const
	{
		const auto& entry = this->values[root];
		if (entry.kind != kind)
		{
			return {root};
		}

		std::vector<std::uint32_t> result;
		for (const auto operand : entry.operands)
		{
			const auto parts = this->flatten(operand, kind);
			result.insert(result.end(), parts.begin(), parts.end());
		}

		return result;
	}

	bool pixel_shader::reads_texture(const std::uint32_t root, const std::uint32_t texture) const
	{
		return std::ranges::any_of(this->find_all(root), [&](const std::uint32_t index)
		{
			return this->values[index].kind == value_kind::sample && this->values[index].index == texture;
		});
	}
}
