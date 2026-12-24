#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "alpha_mask.hpp"

#include <formats/dxbc.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		const MaterialPass* find_shadow_pass(const Material* material)
		{
			const auto* techset = material->techniqueSet;
			const auto bit = 1ull << TECHNIQUE_BUILD_SHADOWMAP_DEPTH;
			if (!techset || !techset->techniques || !(techset->techniqueMask[0] & bit))
			{
				return nullptr;
			}

			const auto* technique = techset->techniques[std::popcount(techset->techniqueMask[0] & (bit - 1))];
			return technique ? &technique->passArray[0] : nullptr;
		}

		std::optional<alpha_test> read_alpha_test(const MaterialPixelShader* shader)
		{
			const auto* loaded = shader ? static_cast<const MaterialPixelShader*>(db_find_asset(ASSET_TYPE_PIXELSHADER, shader->name)) : nullptr;
			if (!loaded || !loaded->prog.loadDef.program)
			{
				return std::nullopt;
			}

			std::optional<alpha_test> test;
			auto program = alys::shader::shader_object::parse(std::string(reinterpret_cast<const char*>(loaded->prog.loadDef.program), loaded->prog.loadDef.programSize));
			for (const auto& instruction : program.get_instructions())
			{
				if (instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE || instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE_B)
				{
					const auto& resource = instruction.operands[2];
					const auto written = std::bit_width(static_cast<std::uint32_t>(instruction.operands[0].components.mask)) - 1;
					test = alpha_test{resource.indices[0].value.uint32, resource.components.names[written], false};
				}
				else if (test && instruction.opcode.type == D3D10_SB_OPCODE_MUL)
				{
					test->uses_vertex_alpha |= std::ranges::any_of(instruction.operands, [](const auto& operand) { return operand.type == D3D10_SB_OPERAND_TYPE_INPUT; });
				}
			}

			return test;
		}

		const MaterialTextureDef* find_texture(const Material* material, const MaterialPass& pass, const std::uint32_t slot)
		{
			for (auto i = 0; i < pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount; i++)
			{
				const auto& arg = pass.args[i];
				if (arg.type == MTL_ARG_MATERIAL_TEXTURE && arg.shader & MTL_SHADER_STAGE_PS && arg.dest == slot)
				{
					const std::span textures(material->textureTable, material->textureCount);
					const auto texture = std::ranges::find(textures, arg.u.nameHash, &MaterialTextureDef::nameHash);
					return texture == textures.end() ? nullptr : &*texture;
				}
			}

			return nullptr;
		}

		mask_level read_level(const DirectX::Image& image, const std::uint32_t channel)
		{
			mask_level level{static_cast<std::int32_t>(image.width), static_cast<std::int32_t>(image.height)};
			level.texels.reserve(image.width * image.height);
			for (auto y = 0u; y < image.height; y++)
			{
				const auto* row = reinterpret_cast<const std::array<float, 4>*>(image.pixels + y * image.rowPitch);
				std::transform(row, row + image.width, std::back_inserter(level.texels), [&](const auto& texel)
				{
					return static_cast<std::uint8_t>(std::clamp(texel[channel], 0.0f, 1.0f) * 255.0f + 0.5f);
				});
			}

			return level;
		}

		mask_level halve(const mask_level& source)
		{
			mask_level level{std::max(source.width / 2, 1), std::max(source.height / 2, 1)};
			level.texels.resize(level.width * level.height);
			for (auto y = 0; y < level.height; y++)
			{
				for (auto x = 0; x < level.width; x++)
				{
					auto sum = 2;
					for (auto tap = 0; tap < 4; tap++)
					{
						sum += source.texels[std::min(y * 2 + tap / 2, source.height - 1) * source.width + std::min(x * 2 + tap % 2, source.width - 1)];
					}

					level.texels[y * level.width + x] = static_cast<std::uint8_t>(sum / 4);
				}
			}

			return level;
		}
	}

	alpha_mask::alpha_mask(const DirectX::ScratchImage& image, const alpha_test& test, const std::uint8_t sampler_state)
		: uses_vertex_alpha_(test.uses_vertex_alpha), clamps_s_(sampler_state & SAMPLER_CLAMP_U), clamps_t_(sampler_state & SAMPLER_CLAMP_V)
	{
		for (auto level = 0u; level < image.GetMetadata().mipLevels; level++)
		{
			this->levels_.emplace_back(read_level(*image.GetImage(level, 0, 0), test.channel));
		}

		while (this->levels_.back().width > 1 || this->levels_.back().height > 1)
		{
			this->levels_.emplace_back(halve(this->levels_.back()));
		}
	}

	std::int32_t alpha_mask::width() const
	{
		return this->levels_.front().width;
	}

	std::int32_t alpha_mask::height() const
	{
		return this->levels_.front().height;
	}

	double alpha_mask::sample(const mask_level& level, const double s, const double t) const
	{
		const auto x = s * level.width - 0.5;
		const auto y = t * level.height - 0.5;
		const auto column = std::floor(x);
		const auto row = std::floor(y);
		const auto wrap = [](const double texel, const std::int32_t size, const bool clamps)
		{
			return static_cast<std::int32_t>(clamps ? std::clamp(texel, 0.0, size - 1.0) : texel - std::floor(texel / size) * size);
		};

		const std::array<std::int32_t, 2> columns{wrap(column, level.width, this->clamps_s_), wrap(column + 1.0, level.width, this->clamps_s_)};
		const std::array<std::int32_t, 2> rows{wrap(row, level.height, this->clamps_t_), wrap(row + 1.0, level.height, this->clamps_t_)};
		const auto get_row = [&](const std::int32_t index)
		{
			return std::lerp(static_cast<double>(level.texels[index * level.width + columns[0]]), static_cast<double>(level.texels[index * level.width + columns[1]]), x - column);
		};

		return std::lerp(get_row(rows[0]), get_row(rows[1]), y - row) / 255.0;
	}

	bool alpha_mask::is_opaque(const double s, const double t, const double vertex_alpha, const double lod) const
	{
		const auto level = std::clamp(lod, 0.0, this->levels_.size() - 1.0);
		const auto first = static_cast<std::size_t>(level);
		const auto fraction = level - static_cast<double>(first);
		auto alpha = this->sample(this->levels_[first], s, t);
		if (fraction > 0.0)
		{
			alpha = std::lerp(alpha, this->sample(this->levels_[first + 1], s, t), fraction);
		}

		return alpha * (this->uses_vertex_alpha_ ? vertex_alpha : 1.0) >= 128.0 / 255.0;
	}

	std::optional<alpha_mask> load_shadow_mask(const Material* material)
	{
		const auto* pass = find_shadow_pass(material);
		const auto test = pass ? read_alpha_test(pass->pixelShader) : std::nullopt;
		const auto* texture = test ? find_texture(material, *pass, test->texture) : nullptr;
		const auto image = texture && texture->image ? gfximage::read_rgba(texture->image) : std::nullopt;
		if (!image)
		{
			ZONETOOL_WARNING("Material \"%s\" casts shadows without its alpha test", material->name);
			return std::nullopt;
		}

		return alpha_mask(*image, *test, texture->samplerState);
	}
}
