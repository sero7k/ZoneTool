#pragma once

#include "dxbc.hpp"

namespace dxbc
{
	using alys::shader::detail::instruction_t;
	using alys::shader::detail::operand_t;
	using instruction_list = std::vector<instruction_t>;
	using live_set = std::vector<std::uint8_t>; // component mask of each temp

	struct constant_row
	{
		std::uint32_t buffer;
		std::uint32_t row;
	};

	using literal_row = std::array<std::uint32_t, 4>;

	struct resource_usage
	{
		std::map<std::uint32_t, std::set<std::uint32_t>> rows;
		std::set<std::uint32_t> whole_buffers;
		std::set<std::uint32_t> textures;
		std::set<std::uint32_t> samplers;
	};

	struct temp_write
	{
		std::uint32_t temp;
		std::uint8_t mask;
	};

	struct instruction_effect
	{
		std::vector<temp_write> writes;
		bool has_side_effect;
		std::uint8_t live_mask;
		bool needed;
	};

	struct code_block
	{
		std::size_t begin;
		std::size_t middle; // else
	};

	struct block_exits
	{
		const live_set* at_break;
		const live_set* at_continue;
		live_set* at_labels;
	};

	class liveness
	{
	public:
		explicit liveness(const instruction_list& instructions);

		const instruction_effect& get(std::size_t index) const;

	private:
		const instruction_list& instructions;
		std::vector<instruction_effect> effects;
		std::unordered_map<std::size_t, code_block> blocks; // by end

		live_set walk(std::size_t begin, std::size_t end, live_set live, const block_exits& exits);
		live_set walk_block(const code_block& block, std::size_t end, const live_set& live, const block_exits& exits);
		void visit(std::size_t index, live_set& live);
		bool is_needed_block(const code_block& block, std::size_t end, const live_set& live) const;
	};

	void remove_dead_code(instruction_list& instructions);
	void fold_constants(instruction_list& instructions);
	resource_usage collect_usage(const instruction_list& instructions);

	std::size_t first_code(const instruction_list& instructions);
	literal_row float_row(float x, float y, float z, float w);
	void replace_range(instruction_list& instructions, std::size_t begin, std::size_t end, const instruction_list& code);
	void replace_constant(instruction_list& instructions, const constant_row& constant, const literal_row& values);
	void replace_constant(instruction_list& instructions, const constant_row& constant, const constant_row& value);
	void redirect_constant(instruction_list& instructions, const constant_row& constant, std::uint32_t temp);
	void remove_unused_declarations(instruction_list& instructions);
	bool reads_resource(const instruction_t& instruction, std::uint32_t slot);
	bool reads_temp(const instruction_t& instruction, std::uint32_t temp, std::uint8_t mask);
	bool writes_temp(const instruction_t& instruction, std::uint32_t temp, std::uint8_t mask);
	bool reads_constant(const instruction_t& instruction, const constant_row& constant);
	bool is_structured_load(const instruction_t& instruction, std::uint32_t slot);
	std::uint32_t literal_offset(const operand_t& operand);
	std::size_t find_block_end(const instruction_list& instructions, std::size_t begin);
	std::optional<std::size_t> find_block_else(const instruction_list& instructions, std::size_t begin, std::size_t end);
	instruction_list get_else_code(const instruction_list& instructions, std::size_t begin, std::size_t end);
	alys::shader::operand_proxy constant_operand(const constant_row& constant);
	void emit_bytes_to_dword(alys::shader::assembler& a, std::uint32_t temp);
	void emit_halves_to_dwords(alys::shader::assembler& a, std::uint32_t temp);

	std::uint32_t add_temps(instruction_list& instructions, std::uint32_t count);
	void compact_temps(instruction_list& instructions);
	void insert_prologue(instruction_list& instructions, const instruction_list& code);
	void replace_input(instruction_list& instructions, std::uint32_t input, std::uint32_t temp);
	void relocate_slots(instruction_list& instructions, std::uint32_t operand_type, const std::map<std::uint32_t, std::uint32_t>& slots);
	bool has_signature_element(alys::shader::shader_object& shader, std::uint32_t chunk, const std::string& name, std::uint32_t index);
	bool reads_input(const instruction_t& instruction, std::uint32_t input);
	std::uint32_t find_input(alys::shader::shader_object& shader, const char* name, std::uint32_t index);
	void collect_temps(const operand_t& operand, std::set<std::uint32_t>& temps);
	std::uint32_t find_free_slot(const instruction_list& instructions, std::uint32_t type, std::set<std::uint32_t>& taken);
	void check_block_inputs(const instruction_list& code, const char* name);
	void check_operands(const instruction_list& instructions, const std::string& name);
	void check_program(const std::string& program, const std::string& name);
	void check_linkage(alys::shader::shader_object& vertex, alys::shader::shader_object& pixel, const std::string& name);

	template <typename Callback>
	instruction_list assemble(Callback&& emit)
	{
		alys::shader::shader_object scratch;
		auto assembler = scratch.get_assembler();
		emit(assembler);
		return scratch.get_instructions();
	}

	template <typename Callback>
	void rewrite(instruction_list& instructions, Callback&& replace)
	{
		instruction_list result;
		for (const auto& instruction : instructions)
		{
			auto replaced = false;
			auto code = assemble([&](auto& a)
			{
				replaced = !is_declaration(instruction) && replace(a, instruction);
			});

			if (replaced)
			{
				std::ranges::move(code, std::back_inserter(result));
			}
			else
			{
				result.emplace_back(instruction);
			}
		}

		instructions = std::move(result);
	}
}
