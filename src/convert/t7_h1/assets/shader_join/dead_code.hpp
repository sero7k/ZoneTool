#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	using live_registers = std::map<std::uint32_t, std::uint32_t>; // temp register, components

	void for_each_operand(alys::shader::detail::operand_t& operand, const std::function<void(alys::shader::detail::operand_t&)>& callback);
	std::vector<alys::shader::detail::instruction_t> remove_dead_code(const std::vector<alys::shader::detail::instruction_t>& code, const live_registers& outputs);
}
