#pragma once

#include <formats/dxbc.hpp>

namespace zonetool::iw7::converter::h1::techset::native
{
	using instruction_list = std::vector<alys::shader::detail::instruction_t>;
	using live_set = std::vector<std::uint8_t>; // component mask of each temp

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
	resource_usage collect_usage(const instruction_list& instructions);
}
