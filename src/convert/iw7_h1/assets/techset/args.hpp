#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	struct row_range
	{
		std::uint32_t buffer;
		std::uint32_t first;
		std::uint32_t count;
	};

	struct pass_args
	{
		std::vector<zonetool::h1::MaterialShaderArgument> args;
		std::array<std::uint32_t, ARG_GROUP_COUNT> counts;
		std::array<std::uint32_t, ARG_GROUP_COUNT> sizes;
	};

	void replace_fixed_constants(shader_stage& stage, bool shader_fog);
	void remove_unread_args(shader_stage& stage);
	void convert_source_args(shader_stage& stage, const std::set<std::uint32_t>& engine_slots, utils::memory::allocator& allocator);
	pass_args merge_args(const std::vector<shader_stage*>& stages);
}
