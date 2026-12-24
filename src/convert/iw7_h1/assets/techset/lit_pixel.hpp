#pragma once

#include "shader_stage.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	struct lit_patch
	{
		shader_stage& stage;
		constant_row eye_offset;
		std::uint32_t cell;
		std::uint32_t range;
		std::uint32_t probe_base;
		std::uint32_t texel;
		std::uint32_t value;
		std::uint32_t scratch;

		instruction_list& instructions() const
		{
			return this->stage.program.get_instructions();
		}

		bool declares(const std::uint32_t slot) const
		{
			return dxbc::declares_resource(this->instructions(), slot);
		}

		template <typename Callback>
		void rewrite(Callback&& replace) const
		{
			instruction_list result;
			for (const auto& instruction : this->instructions())
			{
				auto replaced = false;
				auto code = assemble([&](auto& a)
				{
					replaced = !dxbc::is_declaration(instruction) && replace(a, instruction);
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

			this->instructions() = std::move(result);
		}
	};

	struct alpha_test
	{
		std::uint32_t texture;
		std::uint8_t component;
		std::uint32_t threshold;
		bool vertex_alpha;
	};

	void patch_lit_pixel(shader_stage& stage, bool lightmapped);
	void patch_exposure(shader_stage& stage);
	void remove_extra_targets(shader_stage& stage);
	std::optional<alpha_test> find_alpha_test(shader_stage& stage);
	void add_alpha_test(shader_stage& stage, const alpha_test& test);
}
