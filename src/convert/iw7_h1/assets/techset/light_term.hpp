#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	using operand_marks = std::vector<std::uint8_t>; // component mask of each operand

	class light_term
	{
	public:
		light_term(const instruction_list& instructions, std::uint32_t temp_count, std::uint32_t color);

		instruction_list extract();

	private:
		const instruction_list& instructions;
		live_set marks; // scaled by the color, o0 is last

		instruction_list walk(std::size_t begin, std::size_t end);
		instruction_list walk_branches(std::size_t begin, std::size_t end);
		instruction_list visit(const instruction_t& instruction);

		operand_marks get_source_marks(const instruction_t& instruction) const;
		void set_target_marks(const instruction_t& instruction, std::uint8_t marked);
		bool uses_color(const instruction_t& instruction) const;
	};
}
