#include <std_include.hpp>

#include "../include.hpp"
#include "color_grading.hpp"

#include <h1/assets/clut.hpp>

#include <DirectXTex.h>

namespace zonetool::iw7::converter::h1::color_grading
{
	namespace
	{
		namespace target = zonetool::h1;

		float saturate(const float value)
		{
			return std::clamp(value, 0.0f, 1.0f);
		}

		vec3 saturate(const vec3& color)
		{
			return {saturate(color[0]), saturate(color[1]), saturate(color[2])};
		}

		float luminance(const vec3& color)
		{
			return color[0] * 0.2126f + color[1] * 0.7152f + color[2] * 0.0722f;
		}

		float smooth(const float value)
		{
			const auto t = saturate(value);
			return t * t * (3.0f - 2.0f * t);
		}

		template <typename Fn>
		color_table make_table(const std::size_t size, const Fn& get_texel)
		{
			color_table table{size, std::vector<vec3>(size * size * size)};
			const auto scale = 1.0f / static_cast<float>(size - 1);
			auto* texel = table.texels.data();
			for (std::size_t b = 0; b < size; b++)
			{
				for (std::size_t g = 0; g < size; g++)
				{
					for (std::size_t r = 0; r < size; r++)
					{
						*texel++ = get_texel(vec3{r * scale, g * scale, b * scale});
					}
				}
			}

			return table;
		}

		std::optional<color_table> load_table(const std::string& name)
		{
			const auto* image = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, name.data()));
			if (!image || !image->pixelData || image->mapType != MAPTYPE_3D || image->width != image->height || image->width != image->depth)
			{
				return {};
			}

			const auto format = static_cast<::DXGI_FORMAT>(image->imageFormat);
			DirectX::ScratchImage source;
			if (FAILED(source.Initialize3D(format, image->width, image->height, image->depth, 1)) || source.GetPixelsSize() > image->dataLen1)
			{
				return {};
			}

			std::memcpy(source.GetPixels(), image->pixelData, source.GetPixelsSize());

			DirectX::ScratchImage texels;
			if (FAILED(DirectX::Convert(source.GetImages(), source.GetImageCount(), source.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT,
				DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, texels)))
			{
				return {};
			}

			const std::size_t size = image->width;
			return make_table(size, [&](const vec3& color)
			{
				const auto index = [&](const float value) { return static_cast<std::size_t>(std::lround(value * static_cast<float>(size - 1))); };
				const auto* slice = texels.GetImage(0, 0, index(color[2]));
				const auto* texel = reinterpret_cast<const float*>(slice->pixels + index(color[1]) * slice->rowPitch) + index(color[0]) * 4;
				return vec3{texel[0], texel[1], texel[2]};
			});
		}

		vec3 apply_band(const vec3& color, const vision::color_band& band, const float preserve_luminance)
		{
			vec3 scaled{};
			vec3 balanced{};
			for (auto i = 0; i < 3; i++)
			{
				scaled[i] = color[i] * band.scale[i];
				balanced[i] = std::pow(scaled[i], std::pow(8.0f, -0.01f * band.balance[i]));
			}

			const auto balanced_luminance = luminance(balanced);
			const auto ratio = balanced_luminance < 0.001961f ? 0.0f : luminance(scaled) / balanced_luminance;
			const auto gain = ratio * preserve_luminance + 1.0f - preserve_luminance;
			const auto gray = balanced_luminance * gain;
			const auto saturation = 1.0f + band.saturation * 0.01f;
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				result[i] = std::lerp(gray, balanced[i] * gain, saturation);
			}

			return result;
		}

		bool is_identity(const vision::color_band& band)
		{
			const auto near_zero = [](const float value) { return std::fabs(value) <= 0.01f; };
			return near_zero(band.saturation) && std::ranges::all_of(band.balance, near_zero)
				&& std::ranges::all_of(band.scale, [&](const float value) { return near_zero(value - 1.0f); });
		}

		vec3 apply_bands(const vec3& color, const vision::grading_set& grading)
		{
			if (is_identity(grading.low) && is_identity(grading.mid) && is_identity(grading.high))
			{
				return color;
			}

			const auto inverse = [](const float value) { return 1.0f / std::max(value, 0.0001f); };
			const auto value = luminance(color);

			const auto low_scale = inverse(grading.low_max - grading.low_max * grading.low_min);
			const auto low_weight = 1.0f - smooth((value - grading.low_min) * low_scale);

			const auto high_start = (1.0f - grading.high_min) * (1.0f - grading.high_max);
			const auto high_scale = inverse(1.0f - grading.high_max - high_start);
			const auto high_weight = smooth((value - high_start) * high_scale);

			const auto mid_scale = inverse(grading.mid_falloff);
			const auto mid_weight = 1.0001f - smooth((std::fabs(value - grading.mid_midpoint) - grading.mid_range) * mid_scale);

			const auto low = apply_band(color, grading.low, grading.preserve_luminance);
			const auto mid = apply_band(color, grading.mid, grading.preserve_luminance);
			const auto high = apply_band(color, grading.high, grading.preserve_luminance);
			const auto total = low_weight + mid_weight + high_weight;
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				result[i] = (low[i] * low_weight + mid[i] * mid_weight + high[i] * high_weight) / total;
			}

			return saturate(result);
		}

		vec3 apply_levels(const vec3& color, const vision::grading_set& grading)
		{
			const auto in_min = std::min(grading.levels_in_min, 254.0f) / 255.0f;
			const auto in_max = std::max(in_min + 1.0f / 255.0f, grading.levels_in_max / 255.0f);
			const auto out_min = grading.levels_out_min / 255.0f;
			const auto out_max = grading.levels_out_max / 255.0f;
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				const auto value = std::pow(saturate((color[i] - in_min) / (in_max - in_min)), 1.0f / grading.levels_in_gamma);
				result[i] = saturate(value * (out_max - out_min) + out_min);
			}

			return result;
		}

		vec3 apply_white_point(const vec3& color, const vec3& white_point)
		{
			const auto white_luminance = luminance(white_point);
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				result[i] = saturate(color[i] * white_luminance / std::max(white_point[i], 0.0001f));
			}

			return result;
		}

		float decode_screen_value(const float value)
		{
			return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
		}

		float encode_table_value(const float linear)
		{
			return std::max(1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f, 0.0f);
		}
	}

	vec3 color_table::sample(const vec3& color) const
	{
		std::array<std::size_t, 3> cell{};
		vec3 fraction{};
		for (auto i = 0; i < 3; i++)
		{
			const auto position = saturate(color[i]) * static_cast<float>(this->size - 1);
			cell[i] = std::min(static_cast<std::size_t>(position), this->size - 2);
			fraction[i] = position - static_cast<float>(cell[i]);
		}

		vec3 result{};
		for (auto corner = 0u; corner < 8; corner++)
		{
			std::array<std::size_t, 3> at{};
			auto weight = 1.0f;
			for (auto i = 0u; i < 3; i++)
			{
				const auto upper = (corner >> i) & 1;
				at[i] = cell[i] + upper;
				weight *= upper ? fraction[i] : 1.0f - fraction[i];
			}

			const auto& texel = this->texels[(at[2] * this->size + at[1]) * this->size + at[0]];
			for (auto i = 0; i < 3; i++)
			{
				result[i] += texel[i] * weight;
			}
		}

		return result;
	}

	void dump(const std::string& name, const vision::grading_set& grading)
	{
		std::vector<color_table> tables;
		for (const auto& table_name : grading.tables)
		{
			if (table_name.empty())
			{
				continue;
			}

			if (auto table = load_table(table_name))
			{
				tables.emplace_back(std::move(*table));
			}
			else
			{
				ZONETOOL_WARNING("clut \"%s\": the color table image \"%s\" is not loaded", name.data(), table_name.data());
			}
		}

		const auto macro_table = make_table(32, [&](const vec3& color)
		{
			auto graded = color;
			for (const auto& table : tables)
			{
				graded = table.sample(graded);
			}

			return apply_levels(apply_bands(graded, grading), grading);
		});

		const auto screen_table = make_table(32, [&](const vec3& screen)
		{
			const vec3 linear{decode_screen_value(screen[0]), decode_screen_value(screen[1]), decode_screen_value(screen[2])};
			const auto balanced = apply_white_point(linear, grading.white_point);
			return macro_table.sample({encode_table_value(balanced[0]), encode_table_value(balanced[1]), encode_table_value(balanced[2])});
		});

		std::vector<std::uint8_t> pixels;
		pixels.reserve(screen_table.texels.size() * 4);
		for (const auto& texel : screen_table.texels)
		{
			for (const auto channel : texel)
			{
				pixels.emplace_back(static_cast<std::uint8_t>(std::lround(saturate(channel) * 255.0f)));
			}

			pixels.emplace_back(static_cast<std::uint8_t>(255));
		}

		target::Clut clut{};
		clut.width = 1024;
		clut.height = 32;
		clut.depth = 1;
		clut.pixels = pixels.data();
		clut.name = name.data();
		target::clut::dump(&clut);
		add_csv_row("clut", name);
	}
}
