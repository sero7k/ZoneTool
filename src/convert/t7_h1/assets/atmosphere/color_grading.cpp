#include <std_include.hpp>
#include "color_grading.hpp"

#include <h1/assets/clut.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/gfximage.hpp>

#include <DirectXTex.h>

namespace zonetool::t7::converter::h1::atmosphere::color_grading
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;
		namespace source_image = zonetool::t7::converter::iw7::gfximage;

		using vec3 = std::array<float, 3>;

		constexpr auto table_size = 32u;

		struct color_table
		{
			std::vector<vec3> texels = std::vector<vec3>(table_size * table_size * table_size);

			vec3& at(const std::array<std::uint32_t, 3>& color)
			{
				return this->texels[(color[2] * table_size + color[1]) * table_size + color[0]];
			}

			vec3 sample(const vec3& color)
			{
				std::array<std::uint32_t, 3> cell{};
				vec3 fraction{};
				for (auto i = 0; i < 3; i++)
				{
					const auto position = std::clamp(color[i], 0.0f, 1.0f) * (table_size - 1);
					cell[i] = std::min(static_cast<std::uint32_t>(position), table_size - 2);
					fraction[i] = position - static_cast<float>(cell[i]);
				}

				vec3 result{};
				for (auto corner = 0u; corner < 8; corner++)
				{
					auto weight = 1.0f;
					auto position = cell;
					for (auto i = 0; i < 3; i++)
					{
						const auto upper = corner >> i & 1;
						position[i] += upper;
						weight *= upper ? fraction[i] : 1.0f - fraction[i];
					}

					const auto& texel = this->at(position);
					for (auto i = 0; i < 3; i++)
					{
						result[i] += texel[i] * weight;
					}
				}

				return result;
			}
		};

		template <typename Fn>
		color_table make_table(const Fn& get_color)
		{
			color_table table;
			for (auto i = 0u; i < table.texels.size(); i++)
			{
				table.texels[i] = get_color(std::array{i % table_size, i / table_size % table_size, i / (table_size * table_size)});
			}

			return table;
		}

		float decode_rec709(const float value)
		{
			return value <= 0.081f ? value / 4.5f : std::pow((value + 0.099f) / 1.099f, 1.0f / 0.45f);
		}

		float encode_rec709(const float value)
		{
			const auto color = std::clamp(value, 0.0f, 1.0f);
			return color <= 0.018f ? color * 4.5f : 1.099f * std::pow(color, 0.45f) - 0.099f;
		}

		float smoothstep(const float value)
		{
			const auto t = std::clamp(value, 0.0f, 1.0f);
			return t * t * (3.0f - 2.0f * t);
		}

		float get_affine(const vec4_t& row, const vec3& color)
		{
			return color[0] * row[0] + color[1] * row[1] + color[2] * row[2] + row[3];
		}

		const GfxImage* find_atlas(const GfxWorld* world)
		{
			const auto* material = world->lutMaterial;
			const auto* image = material && material->textureTable && material->textureCount ? material->textureTable[0].image : nullptr;
			return image ? image : source_image::find_image("img_luts_curve_blend");
		}

		std::uint32_t get_atlas_row(const GfxWorld* world)
		{
			const auto get_size = [](const GfxLutVolume& volume)
			{
				auto size = 1.0f;
				for (auto i = 0; i < 3; i++)
				{
					size *= std::max(0.0f, volume.maxs[i] - volume.mins[i]);
				}

				return size;
			};

			if (!world->lutVolumes || !world->lutVolumeCount)
			{
				return 0;
			}

			return std::ranges::max(std::span(world->lutVolumes, world->lutVolumeCount), {}, get_size).lutIndex;
		}

		std::optional<DirectX::ScratchImage> decode_atlas(const GfxImage* image)
		{
			source_image::image_pixels pixels;
			if (!image || !source_image::get_pixels(image, pixels) || pixels.data.empty())
			{
				return {};
			}

			DirectX::Image source{pixels.width, pixels.height, DirectX::MakeTypelessUNORM(DirectX::MakeTypeless(pixels.format)), 0, 0, pixels.data.data()};
			DirectX::ScratchImage result;
			if (FAILED(DirectX::ComputePitch(source.format, source.width, source.height, source.rowPitch, source.slicePitch))
				|| source.slicePitch > pixels.data.size())
			{
				return {};
			}

			const auto status = DirectX::IsCompressed(source.format) ? DirectX::Decompress(source, DXGI_FORMAT_R32G32B32A32_FLOAT, result)
				: DirectX::Convert(source, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, result);
			return SUCCEEDED(status) ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<color_table> read_table(const GfxWorld* world)
		{
			const auto* image = find_atlas(world);
			const auto atlas = decode_atlas(image);
			const auto first_row = get_atlas_row(world) * table_size;
			if (!atlas || atlas->GetMetadata().width < table_size * table_size || atlas->GetMetadata().height < first_row + table_size)
			{
				ZONETOOL_WARNING("color grading: row %u of \"%s\" cannot be read", first_row / table_size, image ? image->name : "(none)");
				return {};
			}

			const auto& level = *atlas->GetImage(0, 0, 0);
			const auto get_texel = [&](const std::array<std::uint32_t, 3>& position) // column of the slice, row, slice
			{
				const auto* row = reinterpret_cast<const float*>(level.pixels + (first_row + position[1]) * level.rowPitch);
				const auto* texel = row + (position[2] * table_size + position[0]) * 4;
				return vec3{texel[0], texel[1], texel[2]};
			};

			std::array<int, 3> channels{};
			for (auto i = 0; i < 3; i++)
			{
				std::array<std::uint32_t, 3> corner{};
				corner[i] = table_size - 1;
				const auto color = get_texel(corner);
				channels[i] = static_cast<int>(std::ranges::max_element(color) - color.begin());
			}

			if (std::set(channels.begin(), channels.end()).size() != 3)
			{
				ZONETOOL_WARNING("color grading: row %u of \"%s\" has no color axes", first_row / table_size, image->name);
				return {};
			}

			return make_table([&](const std::array<std::uint32_t, 3>& color)
			{
				return get_texel({color[channels[0]], color[channels[1]], color[channels[2]]});
			});
		}

		std::optional<GfxVCOLORGPU> find_color_volume(const GfxWorld* world)
		{
			const auto state = map::lighting_state();
			if (world->vcolor[state].vLumaM[3] > 0.0f)
			{
				return world->vcolor[state];
			}

			if (!world->sunVolumes || !world->sunVolumeCount)
			{
				return {};
			}

			const auto& color = world->sunVolumes[map::main_sun_volume(world)].vcolorSUN[state];
			return color.vLumaM[3] > 0.0f ? std::optional(color) : std::nullopt;
		}

		vec3 apply_color_volume(const vec3& color, const GfxVCOLORGPU& volume)
		{
			const auto luma = color[0] * volume.vLumaM[0] + color[1] * volume.vLumaM[1] + color[2] * volume.vLumaM[2];
			const auto get_range = [&](const int range)
			{
				return std::clamp(luma * volume.vRangeM[range] + volume.vRangeA[range], 0.0f, 1.0f);
			};

			vec3 weights{smoothstep(get_range(0)), smoothstep(get_range(2) * get_range(3)), smoothstep(get_range(1))};
			if (const auto sum = weights[0] + weights[1] + weights[2]; sum > 1e-6f)
			{
				for (auto& weight : weights)
				{
					weight /= sum;
				}
			}

			const vec3 linear{decode_rec709(color[0]), decode_rec709(color[1]), decode_rec709(color[2])};
			const vec4_t* shadow[]{&volume.vMtxSR, &volume.vMtxSG, &volume.vMtxSB};
			const vec4_t* middle[]{&volume.vMtxMR, &volume.vMtxMG, &volume.vMtxMB};
			const vec4_t* light[]{&volume.vMtxHR, &volume.vMtxHG, &volume.vMtxHB};
			const vec4_t* mix[]{&volume.vMixR, &volume.vMixG, &volume.vMixB};

			vec3 graded{};
			for (auto i = 0; i < 3; i++)
			{
				const auto value = get_affine(*shadow[i], linear) * weights[0] + get_affine(*middle[i], linear) * weights[1]
					+ get_affine(*light[i], linear) * weights[2];
				graded[i] = value > 0.0f ? std::pow(std::min(value, 1.0f), (*mix[i])[3]) : 0.0f;
			}

			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				const auto& row = *mix[i];
				const auto mixed = std::clamp(graded[0] * row[0] + graded[1] * row[1] + graded[2] * row[2], 0.0f, 1.0f);
				result[i] = encode_rec709(std::lerp(linear[i], mixed, volume.vLumaM[3]));
			}

			return result;
		}

		const GfxVBLOOMGPU& find_bloom(const GfxWorld* world)
		{
			const auto state = map::lighting_state();
			const auto get_size = [](const GfxBloomVolume& volume)
			{
				auto size = 1.0f;
				for (auto i = 0; i < 3; i++)
				{
					size *= std::max(0.0f, volume.planes[i * 2][3] + volume.planes[i * 2 + 1][3]);
				}

				return size;
			};

			const GfxBloomVolume* best = nullptr;
			const auto add_volumes = [&](const GfxBloomVolume* volumes, const unsigned int count)
			{
				for (auto i = 0u; volumes && i < count; i++)
				{
					const auto active = volumes[i].lightingStateMask & (1u << state) && volumes[i].weight > 0.0f;
					if (active && (!best || get_size(volumes[i]) > get_size(*best)))
					{
						best = &volumes[i];
					}
				}
			};

			add_volumes(world->bloomVolumes, world->bloomVolumeCount);
			add_volumes(world->fallbackBloomVolumes, world->fallbackBloomVolumeCount);
			return best ? best->bloom : world->vbloom[state];
		}

		float get_display_value(const float exposed) // BO3 tone curve
		{
			const auto x = std::clamp(std::log2(exposed + 0.00873f) * 0.072703f + 0.598206f, 0.0f, 1.0f);
			const auto y = ((((7.712947f * x - 19.311527f) * x + 14.275167f) * x - 2.490045f) * x + 0.878083f) * x - 0.066910f;
			return std::clamp(y, 0.0f, 1.0f);
		}

		float get_exposed_value(const float display)
		{
			auto low = 0.0f;
			auto high = 46.0f; // the curve clamps its input here
			for (auto step = 0; step < 32; step++)
			{
				const auto middle = (low + high) * 0.5f;
				(get_display_value(middle) < display ? low : high) = middle;
			}

			return (low + high) * 0.5f;
		}

		vec3 get_bloom(const GfxVBLOOMGPU& bloom, const vec3& exposed) // of an evenly lit area
		{
			const auto shape = [](const float value, const float exponent)
			{
				const auto relative = value / 0.18f;
				return 0.18f * std::pow(relative, relative < 1.0f ? exponent : 1.0f / exponent);
			};

			const vec4_t* color_weights[]{&bloom.vRGB1, &bloom.vRGB2, &bloom.vRGB3, &bloom.vRGB4, &bloom.vRGB5};
			const vec4_t* luma_weights[]{&bloom.vLUM1, &bloom.vLUM2, &bloom.vLUM3, &bloom.vLUM4, &bloom.vLUM5};
			const auto luma = shape(exposed[0] * bloom.vLUM1[3] + exposed[1] * bloom.vRGB2[3] + exposed[2] * bloom.vLUM2[3], bloom.vLUM3[3]);

			vec3 linear{};
			for (auto i = 0; i < 3; i++)
			{
				const auto color = shape(exposed[i] * bloom.vRGB1[3], bloom.vRGB3[3]);
				auto sum = 0.0f;
				for (auto level = 0; level < 5; level++)
				{
					sum += color * (*color_weights[level])[i] + luma * (*luma_weights[level])[i];
				}

				sum = std::max(sum, 0.0f);
				const auto range = std::max(bloom.vLIW[i] - bloom.vLIB[i], 1e-6f);
				const auto input = std::clamp((std::sqrt(sum / (1.0f + sum)) - bloom.vLIB[i]) / range, 0.0f, 1.0f);
				const auto output = std::clamp(std::pow(input, bloom.vLIG[i]) * (bloom.vLOW[i] - bloom.vLOB[i]) + bloom.vLOB[i], 0.0f, 1.0f);
				linear[i] = output * output;
			}

			return {encode_rec709(get_affine(bloom.vMXR, linear)), encode_rec709(get_affine(bloom.vMXG, linear)), encode_rec709(get_affine(bloom.vMXB, linear))};
		}

		color_table convert(const GfxWorld* world, color_table grading)
		{
			if (const auto volume = find_color_volume(world))
			{
				for (auto& texel : grading.texels)
				{
					texel = apply_color_volume(texel, *volume);
				}
			}

			std::array<float, table_size> exposed{};
			for (auto i = 0u; i < table_size; i++)
			{
				exposed[i] = get_exposed_value(static_cast<float>(i) / (table_size - 1));
			}

			const auto& bloom = find_bloom(world);
			return make_table([&](const std::array<std::uint32_t, 3>& color)
			{
				const auto glow = get_bloom(bloom, {exposed[color[0]], exposed[color[1]], exposed[color[2]]});
				vec3 display{};
				for (auto i = 0; i < 3; i++)
				{
					const auto value = static_cast<float>(color[i]) / (table_size - 1);
					display[i] = value + glow[i] - value * glow[i];
				}

				return grading.sample(display);
			});
		}
	}

	void dump(const map_source& source, const std::string& name)
	{
		auto grading = read_table(source.gfx_world);
		if (!grading)
		{
			grading = make_table([](const std::array<std::uint32_t, 3>& color)
			{
				const auto scale = 1.0f / (table_size - 1);
				return vec3{color[0] * scale, color[1] * scale, color[2] * scale};
			});
		}

		const auto table = convert(source.gfx_world, std::move(*grading));
		std::vector<std::uint8_t> pixels;
		for (const auto& texel : table.texels)
		{
			for (const auto channel : texel)
			{
				pixels.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(channel, 0.0f, 1.0f) * 255.0f)));
			}

			pixels.push_back(255);
		}

		target::Clut clut{};
		clut.width = table_size * table_size;
		clut.height = table_size;
		clut.depth = 1;
		clut.pixels = pixels.data();
		clut.name = name.data();
		target::clut::dump(&clut);
		add_csv_row("clut", name);
	}
}
