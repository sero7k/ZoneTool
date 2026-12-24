#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"

#include <formats/image_compress.hpp>
#include <io/output_cache.hpp>
#include <utils/flags.hpp>
#include <utils/io.hpp>

namespace zonetool::iw8::converter::iw7::gfximage
{
	namespace
	{
		using pixel_transform = std::function<std::optional<std::string>(std::string_view pixels, std::uint32_t first_level, std::uint32_t level_count)>;
		using channel_tables = std::array<std::array<std::uint8_t, 256>, 4>;
		using image_bake = std::function<void(const DirectX::Image& image)>;
		using color = std::array<float, 3>;

		std::string clean_name(std::string name)
		{
			std::ranges::replace(name, '*', '_');
			return name;
		}

		zonetool::iw7::MapType convert_map_type(const std::uint32_t flags)
		{
			switch (flags & IMG_DISK_FLAG_MAPTYPE_MASK)
			{
			case IMG_DISK_FLAG_MAPTYPE_CUBE:
				return zonetool::iw7::MAPTYPE_CUBE;
			case IMG_DISK_FLAG_MAPTYPE_3D:
				return zonetool::iw7::MAPTYPE_3D;
			case IMG_DISK_FLAG_MAPTYPE_1D:
				return zonetool::iw7::MAPTYPE_1D;
			case IMG_DISK_FLAG_MAPTYPE_ARRAY:
				return zonetool::iw7::MAPTYPE_ARRAY;
			case IMG_DISK_FLAG_MAPTYPE_CUBE_ARRAY:
				return zonetool::iw7::MAPTYPE_CUBE_ARRAY;
			default:
				return zonetool::iw7::MAPTYPE_2D;
			}
		}

		zonetool::iw7::TextureSemantic convert_semantic(const TextureSemantic semantic)
		{
			switch (semantic)
			{
			case TS_FUNCTION:
				return zonetool::iw7::TS_FUNCTION;
			case TS_COLOR_MAP:
				return zonetool::iw7::TS_COLOR_MAP;
			case TS_NORMAL_MAP:
			case TS_CARD_IMPOSTER_NORMAL:
				return zonetool::iw7::TS_NORMAL_MAP;
			case TS_NORMAL_OCCLUSION_GLOSS_MAP:
				return zonetool::iw7::TS_NORMAL_OCCLUSSION_GLOSS_MAP;
			default:
				return zonetool::iw7::TS_2D;
			}
		}

		std::uint32_t convert_image_flags(const GfxImage* asset, const zonetool::iw7::GfxImage& image)
		{
			std::uint32_t flags = 0;
			if (asset->flags & IMG_DISK_FLAG_STREAMED)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_STREAMED;
			}

			if (asset->flags & IMG_DISK_FLAG_NOPICMIP)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_NOPICMIP;
			}

			if (asset->flags & IMG_DISK_FLAG_NOMIPMAPS)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS;
			}

			if (asset->flags & IMG_DISK_FLAG_CLAMP_U)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_CLAMP_U;
			}

			if (asset->flags & IMG_DISK_FLAG_CLAMP_V)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_CLAMP_V;
			}

			switch (image.mapType)
			{
			case zonetool::iw7::MAPTYPE_CUBE:
				flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE;
				break;
			case zonetool::iw7::MAPTYPE_3D:
				flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_3D;
				break;
			case zonetool::iw7::MAPTYPE_1D:
				flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_1D;
				break;
			case zonetool::iw7::MAPTYPE_ARRAY:
				flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_ARRAY;
				break;
			case zonetool::iw7::MAPTYPE_CUBE_ARRAY:
				flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE_ARRAY;
				break;
			default:
				break;
			}

			if (image.semantic == zonetool::iw7::TS_COLOR_SPECULAR_MAP)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_GAMMA_SRGB | zonetool::iw7::IMG_DISK_FLAG_PACKED_ATLAS | zonetool::iw7::IMG_DISK_FLAG_AUTOMETALNESS;
			}
			else if (image.semantic == zonetool::iw7::TS_NORMAL_OCCLUSSION_GLOSS_MAP)
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_NORMAL_OCCLUSON_GLOSS | zonetool::iw7::IMG_DISK_FLAG_PACKED_ATLAS;
			}
			else if (image.semantic == zonetool::iw7::TS_COLOR_MAP || DirectX::IsSRGB(image.imageFormat))
			{
				flags |= zonetool::iw7::IMG_DISK_FLAG_GAMMA_SRGB;
			}

			return flags;
		}

		zonetool::iw7::GfxImage convert(const GfxImage* asset)
		{
			zonetool::iw7::GfxImage image{};
			image.imageFormat = get_dxgi_format(asset->format);
			image.mapType = convert_map_type(asset->flags);
			image.semantic = convert_semantic(asset->semantic);
			image.category = static_cast<zonetool::iw7::GfxImageCategory>(asset->category);
			image.width = asset->width;
			image.height = asset->height;
			image.depth = asset->depth;
			image.numElements = asset->numElements;
			image.levelCount = asset->levelCount;
			image.name = asset->name;
			image.flags = static_cast<zonetool::iw7::GfxImageFlags>(convert_image_flags(asset, image));
			return image;
		}

		std::array<float, 3> get_cube_direction(const std::size_t face, const float s, const float t)
		{
			switch (face)
			{
			case 0:
				return {1.0f, -t, -s};
			case 1:
				return {-1.0f, -t, s};
			case 2:
				return {s, 1.0f, t};
			case 3:
				return {s, -1.0f, -t};
			case 4:
				return {s, -t, 1.0f};
			default:
				return {-s, -t, -1.0f};
			}
		}

		std::array<float, 2> encode_octahedron(const std::array<float, 3>& direction)
		{
			const auto length = std::abs(direction[0]) + std::abs(direction[1]) + std::abs(direction[2]);
			auto x = direction[0] / length;
			auto y = direction[1] / length;
			if (direction[2] < 0.0f)
			{
				const auto folded_x = (1.0f - std::abs(y)) * (x >= 0.0f ? 1.0f : -1.0f);
				const auto folded_y = (1.0f - std::abs(x)) * (y >= 0.0f ? 1.0f : -1.0f);
				x = folded_x;
				y = folded_y;
			}

			return {x * 0.5f + 0.5f, y * 0.5f + 0.5f};
		}

		DirectX::XMVECTOR sample_bilinear(const DirectX::Image& image, const std::array<float, 2>& uv)
		{
			const auto x = std::clamp(uv[0] * image.width - 0.5f, 0.0f, static_cast<float>(image.width - 1));
			const auto y = std::clamp(uv[1] * image.height - 0.5f, 0.0f, static_cast<float>(image.height - 1));
			const auto x0 = static_cast<std::size_t>(x);
			const auto y0 = static_cast<std::size_t>(y);
			const auto x1 = std::min(x0 + 1, image.width - 1);
			const auto y1 = std::min(y0 + 1, image.height - 1);

			const auto texel = [&](const std::size_t column, const std::size_t row)
			{
				const auto* line = reinterpret_cast<const DirectX::XMFLOAT4*>(image.pixels + row * image.rowPitch);
				return DirectX::XMLoadFloat4(&line[column]);
			};

			const auto top = DirectX::XMVectorLerp(texel(x0, y0), texel(x1, y0), x - x0);
			const auto bottom = DirectX::XMVectorLerp(texel(x0, y1), texel(x1, y1), x - x0);
			return DirectX::XMVectorLerp(top, bottom, y - y0);
		}

		float get_probe_irradiance(const GfxSH3Vec& luminance, const std::array<float, 3>& direction)
		{
			const auto [x, y, z] = direction;
			const auto length = std::sqrt(x * x + y * y + z * z);
			const auto ambient = 0.282095f * luminance.coeffs[0];
			const auto irradiance = ambient + 0.488603f * (-y * luminance.coeffs[1] + z * luminance.coeffs[2] - x * luminance.coeffs[3]) / length;
			return std::max({irradiance, 0.1f * ambient, 0.001f});
		}

		void write_cube_face(const DirectX::Image& source, const std::size_t source_level, const GfxSH3Vec* luminance, const DirectX::Image& face_image,
			const std::size_t face)
		{
			const auto border = static_cast<float>(4u << std::min<std::size_t>(source_level, 3));
			const auto scale = 1.0f - border / 128.0f;
			const auto offset = border / 256.0f;
			for (auto row = 0u; row < face_image.height; row++)
			{
				auto* line = reinterpret_cast<DirectX::XMFLOAT4*>(face_image.pixels + row * face_image.rowPitch);
				for (auto column = 0u; column < face_image.width; column++)
				{
					const auto s = (column + 0.5f) * 2.0f / face_image.width - 1.0f;
					const auto t = (row + 0.5f) * 2.0f / face_image.height - 1.0f;
					const auto direction = get_cube_direction(face, s, t);
					const auto uv = encode_octahedron(direction);
					const auto irradiance = luminance ? get_probe_irradiance(*luminance, direction) : 1.0f;
					const auto color = DirectX::XMVectorScale(sample_bilinear(source, {uv[0] * scale + offset, uv[1] * scale + offset}), irradiance);
					DirectX::XMStoreFloat4(&line[column], DirectX::XMVectorSetW(color, 1.0f));
				}
			}
		}

		std::uint32_t get_stream_first_level(const GfxImage* asset, const int stream)
		{
			return asset->levelCount - asset->streams[stream].levelCount;
		}

		std::uint32_t get_stream_level_count(const GfxImage* asset, const int stream)
		{
			const auto smaller_levels = stream > 0 ? asset->streams[stream - 1].levelCount : 0u;
			return asset->streams[stream].levelCount - smaller_levels;
		}

		void dump_header(const std::string& path, zonetool::iw7::GfxImage* image)
		{
			assetmanager::dumper write;
			if (!write.open(path))
			{
				return;
			}

			write.dump_single(image);
			write.dump_string(image->name);
			if (image->pixelData)
			{
				write.dump_array(image->pixelData, image->dataLen1);
			}

			write.close();
		}

		bool dump_streamed(const GfxImage* asset, zonetool::iw7::GfxImage& image, const pixel_transform& transform)
		{
			const auto name = clean_name(image.name);

			image.streamed = 1;
			std::uint32_t total_size{};
			for (auto i = 0; i < static_cast<int>(std::size(asset->streams)); i++)
			{
				const auto& stream = asset->streams[i];
				if (!stream.xpakEntry.key)
				{
					break;
				}

				const auto first_level = get_stream_first_level(asset, i);
				const auto level_count = get_stream_level_count(asset, i);
				const auto pixels = get_image_stream_pixels(asset, i);
				const auto tight_pixels = pixels ? remove_level_padding(asset, *pixels, first_level, level_count) : std::nullopt;
				const auto converted = tight_pixels ? transform(*tight_pixels, first_level, level_count) : std::nullopt;
				if (!converted)
				{
					ZONETOOL_WARNING("Cannot convert stream %d of image \"%s\"", i, image.name);
					return false;
				}

				total_size += static_cast<std::uint32_t>(converted->size());
				image.streams[i].width = stream.width;
				image.streams[i].height = stream.height;
				image.streams[i].levelCountAndSize.levelCount = stream.levelCount;
				image.streams[i].levelCountAndSize.pixelSize = total_size;

				const auto path = std::format("{}streamed_images\\{}_stream{}.pixels", filesystem::get_dump_path(), name, i);
				if (!utils::io::write_file(path, *converted, false))
				{
					ZONETOOL_WARNING("Cannot write stream %d of image \"%s\" to \"%s\"", i, image.name, path.data());
					return false;
				}
			}

			image.dataLen2 = total_size;
			dump_header("streamed_images\\" + name + ".iw7Image", &image);
			return true;
		}

		bool dump_resident(const GfxImage* asset, zonetool::iw7::GfxImage& image, const pixel_transform& transform)
		{
			const auto pixels = get_image_pixels(asset);
			const auto tight_pixels = pixels ? remove_level_padding(asset, *pixels, 0, asset->levelCount) : std::nullopt;
			auto converted = tight_pixels ? transform(*tight_pixels, 0, asset->levelCount) : std::nullopt;
			if (!converted)
			{
				ZONETOOL_WARNING("Cannot convert the pixels of image \"%s\"", image.name);
				return false;
			}

			image.pixelData = reinterpret_cast<unsigned char*>(converted->data());
			image.dataLen1 = static_cast<unsigned int>(converted->size());
			image.dataLen2 = image.dataLen1;
			dump_header("images\\" + clean_name(image.name) + ".iw7Image", &image);
			return true;
		}

		std::uint64_t get_fingerprint(const GfxImage* asset, const zonetool::iw7::GfxImage& image)
		{
			fingerprint result;
			result.add_value(cache_revision::iw8_iw7_image).add("iw8_iw7_v3").add(image.name).add_value(image.imageFormat).add_value(image.flags)
				.add_value(image.semantic).add_value(asset->format).add_value(asset->flags).add_value(asset->width).add_value(asset->height)
				.add_value(asset->depth).add_value(asset->numElements).add_value(asset->levelCount);
			for (const auto& stream : asset->streams)
			{
				result.add_value(stream.xpakEntry.key);
			}

			return result.value();
		}

		bool dump_pixels(const GfxImage* asset, zonetool::iw7::GfxImage& image, const pixel_transform& transform)
		{
			const auto streamed = (asset->flags & IMG_DISK_FLAG_STREAMED) != 0;
			const auto output = std::format("{}{}\\{}.iw7Image", filesystem::get_dump_path(), streamed ? "streamed_images" : "images", clean_name(image.name));
			const auto fingerprint = get_fingerprint(asset, image);
			if (is_dump_current(output, fingerprint))
			{
				return true;
			}

			const auto dumped = streamed ? dump_streamed(asset, image, transform) : dump_resident(asset, image, transform);
			if (dumped)
			{
				update_dump_cache(output, fingerprint);
			}

			return dumped;
		}

		float srgb_to_linear(const float srgb)
		{
			return srgb <= 0.04045f ? srgb / 12.92f : std::pow((srgb + 0.055f) / 1.055f, 2.4f);
		}

		float srgb_to_linear(const int value)
		{
			return srgb_to_linear(value / 255.0f);
		}

		float linear_to_srgb(const float value)
		{
			const auto linear = std::clamp(value, 0.0f, 1.0f);
			return linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
		}

		float pq_to_linear(const float value)
		{
			const auto power = std::pow(std::clamp(value, 0.0f, 1.0f), 1.0f / 78.84375f);
			return std::pow(std::max(power - 0.8359375f, 0.0f) / (18.8515625f - 18.6875f * power), 1.0f / 0.1593017578125f);
		}

		float linear_to_pq(const float value)
		{
			const auto power = std::pow(std::clamp(value, 0.0f, 1.0f), 0.1593017578125f);
			return std::pow((0.8359375f + 18.8515625f * power) / (1.0f + 18.6875f * power), 78.84375f);
		}

		color transform(const std::array<color, 3>& matrix, const color& value)
		{
			color result{};
			for (auto row = 0u; row < result.size(); row++)
			{
				result[row] = matrix[row][0] * value[0] + matrix[row][1] * value[1] + matrix[row][2] * value[2];
			}

			return result;
		}

		color sample_clut(const std::uint16_t* texels, const std::size_t size, const color& coordinate)
		{
			std::array<std::size_t, 3> base{};
			color fraction{};
			for (auto axis = 0u; axis < base.size(); axis++)
			{
				const auto position = std::clamp(coordinate[axis], 0.0f, 1.0f) * (size - 1);
				base[axis] = std::min(static_cast<std::size_t>(position), size - 2);
				fraction[axis] = position - base[axis];
			}

			color result{};
			for (auto corner = 0u; corner < 8; corner++)
			{
				auto weight = 1.0f;
				std::array<std::size_t, 3> position{};
				for (auto axis = 0u; axis < position.size(); axis++)
				{
					const auto upper = (corner >> axis) & 1;
					position[axis] = base[axis] + upper;
					weight *= upper ? fraction[axis] : 1.0f - fraction[axis];
				}

				const auto* texel = &texels[((position[2] * size + position[1]) * size + position[0]) * 4];
				for (auto channel = 0u; channel < result.size(); channel++)
				{
					result[channel] += weight * texel[channel] / 65535.0f;
				}
			}

			return result;
		}

		double evaluate_spline(const std::array<double, 6>& knots, const double position)
		{
			const auto index = std::clamp(static_cast<int>(position), 0, 3);
			const auto t = position - index;
			const auto c0 = knots[index];
			const auto c1 = knots[index + 1];
			const auto c2 = knots[index + 2];
			return t * t * (0.5 * c0 - c1 + 0.5 * c2) + t * (c1 - c0) + 0.5 * (c0 + c1);
		}

		double segmented_spline_c5(const double value)
		{
			const std::array<double, 6> low{-4.0, -4.0, -3.157377, -0.485250, 1.847732, 1.847732};
			const std::array<double, 6> high{-0.718548, 2.081031, 3.668124, 4.0, 4.0, 4.0};

			const auto log_x = std::log2(std::max(value, 1e-30));
			const auto log_y = log_x <= -17.473930 ? -4.0
				: log_x < -2.473931 ? evaluate_spline(low, (log_x * 0.301030 + 5.260177) * 0.664386)
				: log_x < 15.526069 ? evaluate_spline(high, (log_x * 0.301030 + 0.744727) * 0.553655)
				: 4.0;
			return std::exp2(log_y * 3.321928);
		}

		color apply_aces_rrt_and_display(const color& bt2020_scene)
		{
			const std::array<color, 3> to_bt709{{{1.6605f, -0.5877f, -0.0728f}, {-0.1246f, 1.1330f, -0.0084f}, {-0.0182f, -0.1006f, 1.1187f}}};
			const std::array<color, 3> to_aces{{{0.679086f, 0.157701f, 0.163213f}, {0.046002f, 0.859054f, 0.094943f}, {-0.000574f, 0.028468f, 0.972106f}}};
			const std::array<color, 3> to_ap1{{{1.451439f, -0.236511f, -0.214929f}, {-0.076554f, 1.176230f, -0.099676f}, {0.008316f, -0.006032f, 0.997716f}}};
			const std::array<color, 3> desaturate{{{0.970889f, 0.026963f, 0.002148f}, {0.010889f, 0.986963f, 0.002148f}, {0.010889f, 0.026963f, 0.962148f}}};
			const std::array<color, 3> to_xyz{{{0.695452f, 0.140679f, 0.163869f}, {0.044795f, 0.859671f, 0.095534f}, {-0.005526f, 0.004025f, 1.001501f}}};
			const std::array<color, 3> to_output{{{1.490409f, -0.266171f, -0.224239f}, {-0.080168f, 1.182167f, -0.102000f}, {0.003228f, -0.034776f, 1.031549f}}};

			auto aces = transform(to_aces, bt2020_scene);
			const auto [r, g, b] = aces;
			const auto maximum = std::max({r, g, b});
			const auto minimum = std::min({r, g, b});
			const auto saturation = (std::max(maximum, 0.0f) - std::max(minimum, 0.0f)) / std::max(maximum, 0.01f);
			const auto chroma = std::sqrt(std::max(b * (b - g) + g * (g - r) + r * (r - b), 0.0f));
			const auto sum = r + g + b + 1.75f * chroma;
			const auto s = 2.5f * (saturation - 0.4f);
			const auto t = std::max(1.0f - std::abs(s), 0.0f);
			const auto gain = 0.025f * (1.0f + (s > 0.0f ? 1.0f : s < 0.0f ? -1.0f : 0.0f) * (1.0f - t * t));
			const auto glow = sum <= 0.16f ? gain : sum >= 0.48f ? 0.0f : gain * (0.08f / (sum / 3.0f) - 0.5f);
			for (auto& channel : aces)
			{
				channel = std::max(channel * (1.0f + glow), 0.0f);
			}

			auto curve = transform(desaturate, transform(to_ap1, aces));
			for (auto& channel : curve)
			{
				channel = static_cast<float>(segmented_spline_c5(std::max(static_cast<double>(channel), 0.0)));
			}

			auto value = transform(to_output, transform(to_xyz, curve));
			for (auto& channel : value)
			{
				channel = std::max(channel, 0.0f) / 333.0f;
			}

			const auto luma = [](const color& c)
			{
				return 0.2627f * c[0] + 0.6780f * c[1] + 0.0593f * c[2];
			};

			color shoulder{};
			for (auto i = 0u; i < 3; i++)
			{
				shoulder[i] = value[i] < 0.15f ? value[i] : 0.15f + 0.85f * (1.0f - std::exp2(-1.697288f * (value[i] - 0.15f)));
			}

			const auto input_luminance = luma(value);
			if (input_luminance > 0.0f)
			{
				const auto scale = luma(shoulder) / input_luminance;
				for (auto& channel : value)
				{
					channel *= scale;
				}
			}

			const auto scaled_luminance = luma(value);
			auto desat = input_luminance < 2.5f ? 0.2f * input_luminance
				: 0.5f + 0.5f * (1.0f - std::exp2((0.2f * input_luminance - 0.5f) * -2.88539f));
			desat = (desat * 1.1f - 0.1f) * 0.8f;

			auto excess = 0.5f;
			if (scaled_luminance <= 0.0f)
			{
				excess = 0.0f;
			}
			else if (scaled_luminance < 1.0f)
			{
				excess = 0.0f;
				for (const auto channel : transform(to_bt709, value))
				{
					const auto distance = channel - scaled_luminance;
					excess = std::max(excess, distance > 0.0f ? (std::max(channel, 1.0f) - 1.0f) / distance : 0.0f);
				}

				excess *= 0.5f;
			}

			desat = std::max(desat, excess);
			for (auto& channel : value)
			{
				channel += desat * (scaled_luminance - channel);
			}

			auto output = transform(to_bt709, value);
			for (auto& channel : output)
			{
				channel = std::pow(std::clamp(channel, 0.0f, 1.0f), 1.0f / 2.2f);
			}

			return output;
		}

		float apply_iw7_filmic(const float value)
		{
			constexpr double black_point = 0.0;
			constexpr double white_point = 512.0;
			constexpr double crossover = 0.25;
			const double shoulder = std::pow(0.95, 0.25);
			const double toe = 0.2 * 0.2;
			const double low = (crossover - black_point) * (1.0 - toe);
			const double split = low / (low + (white_point - crossover) * (1.0 - shoulder));
			const double x = value / 0.18;
			if (x < crossover)
			{
				return static_cast<float>(split * (1.0 - toe) * (x - black_point) / (crossover - (1.0 - toe) * black_point - toe * x));
			}

			return static_cast<float>(((1.0 - split * (1.0 - shoulder)) * x + split * white_point * (1.0 - shoulder) - crossover)
				/ (shoulder * x + (1.0 - shoulder) * white_point - crossover));
		}

		float inverse_iw7_tonemap(const float display)
		{
			const auto target = srgb_to_linear(std::clamp(display, 0.0f, 0.9999f));
			auto lo = 0.0f;
			auto hi = 100.0f;
			for (auto i = 0; i < 24; i++)
			{
				const auto mid = 0.5f * (lo + hi);
				if (apply_iw7_filmic(mid) < target)
				{
					lo = mid;
				}
				else
				{
					hi = mid;
				}
			}

			return 0.5f * (lo + hi);
		}

		color grade_display_color(const std::uint16_t* texels, const std::size_t size, const std::array<color, 3>& white_balance, const color& display)
		{
			const std::array<color, 3> bt709_to_bt2020{{{0.6274f, 0.3293f, 0.0433f}, {0.0691f, 0.9195f, 0.0114f}, {0.0164f, 0.0880f, 0.8956f}}};

			color scene{};
			for (auto channel = 0u; channel < scene.size(); channel++)
			{
				scene[channel] = inverse_iw7_tonemap(display[channel]);
			}

			scene = transform(white_balance, scene);
			for (auto& value : scene)
			{
				value = std::max(value, 0.0f) * 2.828427f; // r_tonemapUniversalBaseExposureAdjust
			}

			auto encoded = transform(bt709_to_bt2020, scene);
			for (auto& value : encoded)
			{
				value = linear_to_pq(value / 1024.0f);
			}

			auto graded = sample_clut(texels, size, encoded);
			for (auto& value : graded)
			{
				value = pq_to_linear(value) * 1024.0f;
			}

			return apply_aces_rrt_and_display(graded);
		}

		std::uint8_t to_squared_gamma(const int value)
		{
			return static_cast<std::uint8_t>(std::lround(std::sqrt(srgb_to_linear(value)) * 255.0f));
		}

		std::uint8_t to_byte(const float value)
		{
			return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
		}

		std::uint8_t to_range(const int value, const unsigned char scale, const unsigned char offset)
		{
			return to_byte(value / 255.0f * (scale + 1) / 256.0f + offset / 256.0f);
		}

		std::uint8_t to_normal_scale(const int value, const unsigned char scale)
		{
			return to_byte((value / 255.0f - 0.5f) * (scale + 1) / 256.0f + 0.5f);
		}

		std::optional<DirectX::ScratchImage> decode_rgba8(const DXGI_FORMAT format, const std::size_t width, const std::size_t height,
			const std::uint32_t level_count, const std::string_view pixels)
		{
			DirectX::ScratchImage source;
			if (FAILED(source.Initialize2D(DirectX::MakeLinear(format), width, height, 1, level_count)) || source.GetPixelsSize() != pixels.size())
			{
				return {};
			}

			std::memcpy(source.GetPixels(), pixels.data(), pixels.size());
			if (source.GetMetadata().format == DXGI_FORMAT_R8G8B8A8_UNORM)
			{
				return source;
			}

			DirectX::ScratchImage decoded;
			const auto result = DirectX::IsCompressed(format)
				? DirectX::Decompress(source.GetImages(), source.GetImageCount(), source.GetMetadata(), DXGI_FORMAT_R8G8B8A8_UNORM, decoded)
				: DirectX::Convert(source.GetImages(), source.GetImageCount(), source.GetMetadata(), DXGI_FORMAT_R8G8B8A8_UNORM,
					DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(result))
			{
				return {};
			}

			return decoded;
		}

		DXGI_FORMAT get_repacked_format(const GfxImage* asset)
		{
			return asset->width % 4 == 0 && asset->height % 4 == 0 ? DXGI_FORMAT_BC7_UNORM : DXGI_FORMAT_R8G8B8A8_UNORM;
		}

		void apply_tables(const DirectX::Image& image, const channel_tables& tables)
		{
			for (auto row = 0u; row < image.height; row++)
			{
				auto* texel = image.pixels + row * image.rowPitch;
				for (auto column = 0u; column < image.width; column++, texel += 4)
				{
					for (auto channel = 0u; channel < tables.size(); channel++)
					{
						texel[channel] = tables[channel][texel[channel]];
					}
				}
			}
		}

		std::optional<std::string> repack(const GfxImage* asset, const std::string_view pixels, const std::uint32_t first_level,
			const std::uint32_t level_count, const image_bake& bake)
		{
			const auto width = std::max(1, asset->width >> first_level);
			const auto height = std::max(1, asset->height >> first_level);
			auto decoded = decode_rgba8(get_dxgi_format(asset->format), width, height, level_count, pixels);
			if (!decoded)
			{
				return {};
			}

			for (auto i = 0u; i < decoded->GetImageCount(); i++)
			{
				bake(decoded->GetImages()[i]);
			}

			if (get_repacked_format(asset) != DXGI_FORMAT_BC7_UNORM)
			{
				return std::string(reinterpret_cast<const char*>(decoded->GetPixels()), decoded->GetPixelsSize());
			}

			const auto compressed = image_compress::compress(*decoded, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_BC7_QUICK);
			if (!compressed)
			{
				return {};
			}

			return std::string(reinterpret_cast<const char*>(compressed->GetPixels()), compressed->GetPixelsSize());
		}

		std::unordered_map<std::string, bool>& image_dump_status()
		{
			static std::unordered_map<std::string, bool> status;
			return status;
		}

		std::optional<std::string> dump_repacked(const GfxImage* asset, const std::string& name, const zonetool::iw7::TextureSemantic semantic,
			const image_bake& bake)
		{
			if (const auto it = image_dump_status().find(name); it != image_dump_status().end())
			{
				return it->second ? std::optional(name) : std::nullopt;
			}

			auto image = convert(asset);
			if (image.imageFormat == DXGI_FORMAT_UNKNOWN || image.mapType != zonetool::iw7::MAPTYPE_2D)
			{
				image_dump_status()[name] = false;
				return {};
			}

			image.name = name.data();
			image.imageFormat = get_repacked_format(asset);
			image.semantic = semantic;
			const auto dumped = dump_pixels(asset, image, [&](const std::string_view pixels, const std::uint32_t first_level, const std::uint32_t level_count)
			{
				return repack(asset, pixels, first_level, level_count, bake);
			});

			image_dump_status()[name] = dumped;
			if (!dumped)
			{
				ZONETOOL_WARNING("Failed to repack image \"%s\" -> \"%s\"", asset->name, name.data());
			}

			return dumped ? std::optional(name) : std::nullopt;
		}

		std::optional<std::string> dump_repacked(const GfxImage* asset, const std::string& name, const zonetool::iw7::TextureSemantic semantic,
			const channel_tables& tables)
		{
			return dump_repacked(asset, name, semantic, [&tables](const DirectX::Image& image) { apply_tables(image, tables); });
		}

		std::uint32_t get_name_hash(const GfxImage* asset)
		{
			std::uint32_t hash = 2166136261u;
			for (const auto* character = asset->name; character && *character; character++)
			{
				hash = (hash ^ static_cast<unsigned char>(*character)) * 16777619u;
			}

			return hash;
		}

		float blend_height(const float height, const float weight, const float sharpness)
		{
			const auto low = std::clamp(1.0f - weight - sharpness * std::sqrt(weight), 0.0f, 1.0f);
			const auto high = std::clamp(1.0f - weight + sharpness * std::sqrt(1.0f - weight), 0.0f, 1.0f);
			return high > low ? std::clamp((height - low) / (high - low), 0.0f, 1.0f) : height > low ? 1.0f : 0.0f;
		}

		float get_mean_red(const DirectX::Image& mask, const DirectX::Image& image, const std::size_t row, const std::size_t column)
		{
			const auto first_row = row * mask.height / image.height;
			const auto last_row = std::max(first_row + 1, (row + 1) * mask.height / image.height);
			const auto first_column = column * mask.width / image.width;
			const auto last_column = std::max(first_column + 1, (column + 1) * mask.width / image.width);

			auto sum = 0u;
			for (auto mask_row = first_row; mask_row < last_row; mask_row++)
			{
				for (auto mask_column = first_column; mask_column < last_column; mask_column++)
				{
					sum += mask.pixels[mask_row * mask.rowPitch + mask_column * 4];
				}
			}

			return static_cast<float>(sum) / static_cast<float>((last_row - first_row) * (last_column - first_column)) / 255.0f;
		}

		std::optional<std::string> transcode_bc1_srgb(const GfxImage* asset, const std::string_view pixels, const std::uint32_t first_level,
			const std::uint32_t level_count)
		{
			const auto width = std::max(1, asset->width >> first_level);
			const auto height = std::max(1, asset->height >> first_level);
			const auto decoded = decode_rgba8(DXGI_FORMAT_BC1_UNORM_SRGB, width, height, level_count, pixels);
			const auto compressed = decoded ? image_compress::compress(*decoded, DXGI_FORMAT_BC3_UNORM, DirectX::TEX_COMPRESS_DEFAULT) : std::nullopt;
			if (!compressed)
			{
				return {};
			}

			return std::string(reinterpret_cast<const char*>(compressed->GetPixels()), compressed->GetPixelsSize());
		}

		std::optional<DirectX::ScratchImage> decode_raw(const GfxImageRaw& raw, const DXGI_FORMAT target_format)
		{
			const auto format = get_dxgi_format(raw.desc.format);
			DirectX::ScratchImage source;
			if (format == DXGI_FORMAT_UNKNOWN || !raw.pixels || FAILED(source.Initialize2D(format, raw.desc.width, raw.desc.height, 1, 1))
				|| source.GetPixelsSize() != raw.desc.totalSize)
			{
				return {};
			}

			std::memcpy(source.GetPixels(), raw.pixels, source.GetPixelsSize());

			DirectX::ScratchImage decoded;
			const auto result = DirectX::IsCompressed(format)
				? DirectX::Decompress(*source.GetImage(0, 0, 0), target_format, decoded)
				: DirectX::Convert(*source.GetImage(0, 0, 0), target_format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(result))
			{
				return {};
			}

			return decoded;
		}

		bool has_size(const DirectX::ScratchImage& image, const GfxImageDesc& desc)
		{
			return image.GetMetadata().width == desc.width && image.GetMetadata().height == desc.height;
		}

		template <typename T>
		T* get_row(const DirectX::Image& image, const std::size_t row)
		{
			return reinterpret_cast<T*>(image.pixels + row * image.rowPitch);
		}

		float get_octahedron_z(const std::array<std::uint8_t, 2>& encoded)
		{
			const auto u = encoded[0] / 255.0f * 2.0f - 1.0f;
			const auto v = encoded[1] / 255.0f * 2.0f - 1.0f;
			const auto x = (u + v) * 0.5f;
			const auto y = (u - v) * 0.5f;
			const auto z = 1.0f - std::abs(x) - std::abs(y);
			return z / std::sqrt(x * x + y * y + z * z);
		}

		void dump_lightmap_image(const std::string& name, const DXGI_FORMAT format, const std::size_t width, const std::size_t height, const std::string_view pixels)
		{
			zonetool::iw7::GfxImage image{};
			image.imageFormat = format;
			image.flags = zonetool::iw7::IMG_DISK_FLAG_NOPICMIP | zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS | zonetool::iw7::IMG_DISK_FLAG_NORMAL_OCCLUSON_GLOSS
				| zonetool::iw7::IMG_DISK_FLAG_CLAMP_U | zonetool::iw7::IMG_DISK_FLAG_CLAMP_V;
			image.mapType = zonetool::iw7::MAPTYPE_2D;
			image.semantic = zonetool::iw7::TS_FUNCTION;
			image.category = zonetool::iw7::IMG_CATEGORY_LIGHTMAP;
			image.width = static_cast<unsigned short>(width);
			image.height = static_cast<unsigned short>(height);
			image.depth = 1;
			image.numElements = 1;
			image.levelCount = 1;
			image.name = name.data();
			image.pixelData = reinterpret_cast<unsigned char*>(const_cast<char*>(pixels.data()));
			image.dataLen1 = static_cast<unsigned int>(pixels.size());
			image.dataLen2 = image.dataLen1;
			dump_header("images\\" + clean_name(name) + ".iw7Image", &image);
		}

		std::string dump_constant_reveal(const unsigned char coverage)
		{
			const auto name = std::format("~layer_reveal_{:02x}80", coverage);
			if (!mark_dumped(ASSET_TYPE_IMAGE, name))
			{
				return name;
			}

			std::string pixels;
			for (auto i = 0; i < 16; i++)
			{
				pixels += static_cast<char>(coverage);
				pixels.append("\x80\x00\xFF", 3);
			}

			zonetool::iw7::GfxImage image{};
			image.imageFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
			image.flags = zonetool::iw7::IMG_DISK_FLAG_NOPICMIP | zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS;
			image.mapType = zonetool::iw7::MAPTYPE_2D;
			image.semantic = zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP;
			image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
			image.width = 4;
			image.height = 4;
			image.depth = 1;
			image.numElements = 1;
			image.levelCount = 1;
			image.name = name.data();
			image.pixelData = reinterpret_cast<unsigned char*>(pixels.data());
			image.dataLen1 = static_cast<unsigned int>(pixels.size());
			image.dataLen2 = image.dataLen1;
			dump_header("images\\" + name + ".iw7Image", &image);
			return name;
		}
	}

	bool dump(GfxImage* asset)
	{
		if (const auto it = image_dump_status().find(asset->name); it != image_dump_status().end())
		{
			return it->second;
		}

		auto image = convert(asset);
		if (image.imageFormat == DXGI_FORMAT_UNKNOWN)
		{
			ZONETOOL_WARNING("Image \"%s\" has the unsupported format %d", asset->name, asset->format);
			image_dump_status()[asset->name] = false;
			return false;
		}

		bool dumped = false;
		if (image.imageFormat == DXGI_FORMAT_BC1_UNORM_SRGB)
		{
			image.imageFormat = DXGI_FORMAT_BC3_UNORM_SRGB; // IW7 has no BC1_UNORM_SRGB mip size (0x140E03040)
			dumped = dump_pixels(asset, image, [&](const std::string_view pixels, const std::uint32_t first_level, const std::uint32_t level_count)
			{
				return transcode_bc1_srgb(asset, pixels, first_level, level_count);
			});
		}
		else
		{
			dumped = dump_pixels(asset, image, [](const std::string_view pixels, std::uint32_t, std::uint32_t)
			{
				return std::optional<std::string>(pixels);
			});
		}

		image_dump_status()[asset->name] = dumped;
		return dumped;
	}

	std::optional<std::string> dump_grading_clut(const GfxGradingClut* clut, const std::array<std::array<float, 3>, 3>& white_balance)
	{
		const auto* source = clut->hdrClutImage ? static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, clut->hdrClutImage->name)) : nullptr;
		if (!source || clut->inputColorimetry != HDR_GRADING_CLUT_INPUT_COLORIMETRY_BT2020_PQ
			|| clut->outputColorimetry != HDR_GRADING_CLUT_OUTPUT_COLORIMETRY_BT2020_PQ || get_dxgi_format(source->format) != DXGI_FORMAT_R16G16B16A16_UNORM
			|| source->width < 2 || source->width != source->height || source->width != source->depth)
		{
			ZONETOOL_WARNING("Grading CLUT \"%s\" has an unsupported format", clut->name);
			return {};
		}

		if (!mark_dumped(ASSET_TYPE_IMAGE, clut->name))
		{
			return clut->name;
		}

		const std::size_t size = source->width;
		const auto pixels = get_image_pixels(source);
		const auto tight_pixels = pixels ? remove_level_padding(source, *pixels, 0, 1) : std::nullopt;
		if (!tight_pixels || tight_pixels->size() < size * size * size * 8)
		{
			ZONETOOL_WARNING("Cannot read the pixels of grading CLUT \"%s\"", clut->name);
			return {};
		}

		const auto* texels = reinterpret_cast<const std::uint16_t*>(tight_pixels->data());
		std::string converted(size * size * size * 4, '\0');
		auto* texel = reinterpret_cast<std::uint8_t*>(converted.data());
		for (auto blue = 0u; blue < size; blue++)
		{
			for (auto green = 0u; green < size; green++)
			{
				for (auto red = 0u; red < size; red++, texel += 4)
				{
					const color display{red / (size - 1.0f), green / (size - 1.0f), blue / (size - 1.0f)};
					const auto graded = grade_display_color(texels, size, white_balance, display);
					for (auto channel = 0u; channel < graded.size(); channel++)
					{
						texel[channel] = to_byte(graded[channel]);
					}
					texel[3] = 0xFF;
				}
			}
		}

		zonetool::iw7::GfxImage image{};
		image.imageFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
		image.flags = zonetool::iw7::IMG_DISK_FLAG_NOPICMIP | zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS | zonetool::iw7::IMG_DISK_FLAG_CLAMP_U
			| zonetool::iw7::IMG_DISK_FLAG_CLAMP_V | zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_3D;
		image.mapType = zonetool::iw7::MAPTYPE_3D;
		image.semantic = zonetool::iw7::TS_COLOR_MAP;
		image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
		image.width = static_cast<unsigned short>(size);
		image.height = static_cast<unsigned short>(size);
		image.depth = static_cast<unsigned short>(size);
		image.numElements = 1;
		image.levelCount = 1;
		image.name = clut->name;
		image.pixelData = reinterpret_cast<unsigned char*>(converted.data());
		image.dataLen1 = static_cast<unsigned int>(converted.size());
		image.dataLen2 = image.dataLen1;
		dump_header("images\\" + clean_name(clut->name) + ".iw7Image", &image);
		return clut->name;
	}

	static std::optional<DirectX::ScratchImage> read_highest_mip_decoded(const GfxImage* asset, const DXGI_FORMAT dst_format)
	{
		const auto format = get_dxgi_format(asset->format);
		if (format == DXGI_FORMAT_UNKNOWN)
		{
			return {};
		}

		std::optional<std::string> pixels;
		std::uint32_t first_level = 0;
		std::uint32_t level_count = 1;
		if (asset->flags & IMG_DISK_FLAG_STREAMED)
		{
			for (int stream = static_cast<int>(std::size(asset->streams)) - 1; stream >= 0; --stream)
			{
				if (!asset->streams[stream].xpakEntry.key)
				{
					continue;
				}

				first_level = get_stream_first_level(asset, stream);
				level_count = get_stream_level_count(asset, stream);
				pixels = get_image_stream_pixels(asset, stream);
				if (pixels)
				{
					break;
				}
			}
		}
		else
		{
			pixels = get_image_pixels(asset);
		}

		const auto tight_pixels = pixels ? remove_level_padding(asset, *pixels, first_level, level_count) : std::nullopt;
		const auto width = std::max<std::size_t>(1, asset->width >> first_level);
		const auto height = std::max<std::size_t>(1, asset->height >> first_level);
		DirectX::ScratchImage source;
		if (!tight_pixels
			|| FAILED(source.Initialize2D(DirectX::MakeLinear(format), width, height, 1, level_count))
			|| source.GetPixelsSize() != tight_pixels->size())
		{
			return {};
		}

		std::memcpy(source.GetPixels(), tight_pixels->data(), tight_pixels->size());
		if (source.GetMetadata().format == dst_format)
		{
			return source;
		}

		DirectX::ScratchImage decoded;
		const auto* img = source.GetImage(0, 0, 0);
		const auto hr = DirectX::IsCompressed(format)
			? DirectX::Decompress(*img, dst_format, decoded)
			: DirectX::Convert(*img, dst_format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
		if (FAILED(hr))
		{
			return {};
		}

		return {std::move(decoded)};
	}

	std::optional<std::string> dump_color(const GfxImage* asset)
	{
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(asset->format));

		channel_tables tables{};
		for (auto i = 0; i < 256; i++)
		{
			tables[0][i] = tables[1][i] = tables[2][i] = srgb ? to_squared_gamma(i) : static_cast<std::uint8_t>(i);
			tables[3][i] = static_cast<std::uint8_t>(i);
		}

		return dump_repacked(asset, std::format("{}~c", asset->name), zonetool::iw7::TS_COLOR_MAP, tables);
	}

	std::optional<std::string> dump_color_specular(const GfxImage* asset, const unsigned char scale, const unsigned char offset,
		const GfxImage* tint_mask, const std::array<float, 3>& tint)
	{
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(asset->format));
		const auto has_tint = tint != std::array<float, 3>{1.0f, 1.0f, 1.0f};
		if (!has_tint)
		{
			channel_tables tables{};
			for (auto i = 0; i < 256; i++)
			{
				tables[0][i] = tables[1][i] = tables[2][i] = srgb ? to_squared_gamma(i) : static_cast<std::uint8_t>(i);
				tables[3][i] = to_range(i, scale, offset);
			}

			return dump_repacked(asset, std::format("{}~cs{:02x}{:02x}", asset->name, scale, offset), zonetool::iw7::TS_COLOR_SPECULAR_MAP, tables);
		}

		if (!tint_mask)
		{
			channel_tables tables{};
			for (auto i = 0; i < 256; i++)
			{
				const auto linear = srgb ? srgb_to_linear(i) : i / 255.0f;
				for (auto c = 0u; c < 3; c++)
				{
					tables[c][i] = to_byte(std::sqrt(linear * tint[c]));
				}
				tables[3][i] = to_range(i, scale, offset);
			}

			const auto name = std::format("{}~cs{:02x}{:02x}_{:02x}{:02x}{:02x}", asset->name, scale, offset,
				to_byte(tint[0]), to_byte(tint[1]), to_byte(tint[2]));
			return dump_repacked(asset, name, zonetool::iw7::TS_COLOR_SPECULAR_MAP, tables);
		}

		const auto name = std::format("{}~cs{:02x}{:02x}_t{:02x}{:02x}{:02x}_{:08x}", asset->name, scale, offset,
			to_byte(tint[0]), to_byte(tint[1]), to_byte(tint[2]), get_name_hash(tint_mask));
		if (const auto it = image_dump_status().find(name); it != image_dump_status().end())
		{
			return it->second ? std::optional(name) : std::nullopt;
		}

		const auto mask_decoded = read_highest_mip_decoded(tint_mask, DXGI_FORMAT_R8G8B8A8_UNORM);
		if (!mask_decoded)
		{
			ZONETOOL_WARNING("Cannot decode tint mask \"%s\" for \"%s\"", tint_mask->name, asset->name);
			image_dump_status()[name] = false;
			return {};
		}

		auto image = convert(asset);
		if (image.imageFormat == DXGI_FORMAT_UNKNOWN || image.mapType != zonetool::iw7::MAPTYPE_2D)
		{
			image_dump_status()[name] = false;
			return {};
		}

		image.name = name.data();
		image.imageFormat = get_repacked_format(asset);
		image.semantic = zonetool::iw7::TS_COLOR_SPECULAR_MAP;
		image.flags = static_cast<zonetool::iw7::GfxImageFlags>(convert_image_flags(asset, image));

		const auto& mask_img = *mask_decoded->GetImage(0, 0, 0);
		const auto dumped = dump_pixels(asset, image, [&](const std::string_view pixels, const std::uint32_t first_level, const std::uint32_t level_count) -> std::optional<std::string>
		{
			const auto width = std::max(1, asset->width >> first_level);
			const auto height = std::max(1, asset->height >> first_level);
			auto decoded = decode_rgba8(get_dxgi_format(asset->format), width, height, level_count, pixels);
			if (!decoded)
			{
				return {};
			}

			for (auto i = 0u; i < decoded->GetImageCount(); i++)
			{
				const auto& dst = decoded->GetImages()[i];
				for (auto row = 0u; row < dst.height; row++)
				{
					auto* texel = dst.pixels + row * dst.rowPitch;
					const auto m_row = std::min<std::size_t>((row * mask_img.height) / dst.height, mask_img.height - 1);
					const auto* m_line = mask_img.pixels + m_row * mask_img.rowPitch;
					for (auto col = 0u; col < dst.width; col++, texel += 4)
					{
						const auto m_col = std::min<std::size_t>((col * mask_img.width) / dst.width, mask_img.width - 1);
						const auto mask = m_line[m_col * 4] / 255.0f;
						for (auto c = 0u; c < 3; c++)
						{
							const auto linear = srgb ? srgb_to_linear(texel[c]) : texel[c] / 255.0f;
							texel[c] = to_byte(std::sqrt(linear * std::lerp(1.0f, tint[c], mask)));
						}
						texel[3] = to_range(texel[3], scale, offset);
					}
				}
			}

			if (get_repacked_format(asset) != DXGI_FORMAT_BC7_UNORM)
			{
				return std::string(reinterpret_cast<const char*>(decoded->GetPixels()), decoded->GetPixelsSize());
			}

			const auto compressed = image_compress::compress(*decoded, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_BC7_QUICK);
			if (!compressed)
			{
				return {};
			}

			return std::string(reinterpret_cast<const char*>(compressed->GetPixels()), compressed->GetPixelsSize());
		});

		image_dump_status()[name] = dumped;
		if (!dumped)
		{
			ZONETOOL_WARNING("Failed to repack tinted image \"%s\" -> \"%s\"", asset->name, name.data());
		}

		return dumped ? std::optional(name) : std::nullopt;
	}

	std::optional<std::string> dump_emissive(const GfxImage* asset, const std::array<float, 3>& tint)
	{
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(asset->format));

		channel_tables tables{};
		for (auto i = 0; i < 256; i++)
		{
			const auto linear = srgb ? srgb_to_linear(i) : i / 255.0f;
			for (auto channel = 0u; channel < tint.size(); channel++)
			{
				tables[channel][i] = to_byte(std::sqrt(linear * tint[channel]));
			}
			tables[3][i] = 0xFF;
		}

		const auto name = std::format("{}~e{:02x}{:02x}{:02x}", asset->name, to_byte(tint[0]), to_byte(tint[1]), to_byte(tint[2]));
		return dump_repacked(asset, name, zonetool::iw7::TS_COLOR_MAP, tables);
	}

	std::optional<std::string> dump_normal_gloss(const GfxImage* asset, const unsigned char gloss_scale, const unsigned char gloss_offset,
		const unsigned char normal_scale)
	{
		channel_tables tables{};
		for (auto i = 0; i < 256; i++)
		{
			tables[0][i] = to_range(i, gloss_scale, gloss_offset);
			tables[1][i] = tables[3][i] = to_normal_scale(i, normal_scale);
			tables[2][i] = to_byte(std::sqrt(i / 255.0f));
		}

		const auto name = std::format("{}~ng{:02x}{:02x}{:02x}", asset->name, gloss_scale, gloss_offset, normal_scale);
		return dump_repacked(asset, name, zonetool::iw7::TS_NORMAL_OCCLUSSION_GLOSS_MAP, tables);
	}

	std::string dump_layer_reveal(GfxImage* mask, const bool use_coverage, const bool use_height)
	{
		if (!mask || (!use_coverage && !use_height))
		{
			return dump_constant_reveal(0xFF);
		}

		if (use_coverage && use_height)
		{
			dump(mask);
			return mask->name;
		}

		channel_tables tables{};
		for (auto i = 0; i < 256; i++)
		{
			tables[0][i] = use_coverage ? static_cast<std::uint8_t>(i) : 0xFF;
			tables[1][i] = use_height ? static_cast<std::uint8_t>(i) : 0x80;
			tables[2][i] = tables[3][i] = static_cast<std::uint8_t>(i);
		}

		if (const auto name = dump_repacked(mask, std::format("{}~rv{:d}{:d}", mask->name, use_coverage, use_height), zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, tables))
		{
			return *name;
		}

		return dump_constant_reveal(0xFF);
	}

	std::optional<std::string> dump_opacity(GfxImage* mask, const opacity_blend& blend)
	{
		if (!mask || (!blend.uses_mask && !blend.uses_height))
		{
			return dump_constant_reveal(blend.weight);
		}

		if (!blend.uses_height && blend.weight == 0xFF)
		{
			return dump(mask) ? std::optional<std::string>(mask->name) : std::nullopt;
		}

		const auto weight = blend.weight / 255.0f;
		const auto sharpness = blend.sharpness / 255.0f;
		const auto name = std::format("{}~op{:d}{:d}{:02x}{:02x}", mask->name, blend.uses_mask, blend.uses_height, blend.weight, blend.sharpness);
		return dump_repacked(mask, name, zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, [&](const DirectX::Image& image)
		{
			for (auto row = 0u; row < image.height; row++)
			{
				auto* texel = image.pixels + row * image.rowPitch;
				for (auto column = 0u; column < image.width; column++, texel += 4)
				{
					const auto coverage = blend.uses_mask ? texel[0] / 255.0f : 1.0f;
					texel[0] = to_byte(coverage * (blend.uses_height ? blend_height(texel[1] / 255.0f, weight, sharpness) : weight));
				}
			}
		});
	}

	std::optional<std::string> dump_glass_opacity(const GfxImage* transmission, const std::array<float, 3>& tint, const GfxImage* mask)
	{
		const auto coverage = mask ? read_highest_mip_decoded(mask, DXGI_FORMAT_R8G8B8A8_UNORM) : std::nullopt;
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(transmission->format));
		const auto name = std::format("{}~go{:02x}{:02x}{:02x}_{:08x}", transmission->name, to_byte(tint[0]), to_byte(tint[1]), to_byte(tint[2]),
			mask ? get_name_hash(mask) : 0);
		return dump_repacked(transmission, name, zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP, [&](const DirectX::Image& image)
		{
			for (auto row = 0u; row < image.height; row++)
			{
				auto* texel = image.pixels + row * image.rowPitch;
				for (auto column = 0u; column < image.width; column++, texel += 4)
				{
					auto transmitted = 0.0f;
					for (auto channel = 0u; channel < tint.size(); channel++)
					{
						transmitted += (srgb ? srgb_to_linear(texel[channel]) : texel[channel] / 255.0f) * tint[channel] / 3.0f;
					}

					texel[0] = to_byte((1.0f - transmitted) * (coverage ? get_mean_red(*coverage->GetImage(0, 0, 0), image, row, column) : 1.0f));
				}
			}
		});
	}

	std::optional<std::string> dump_color_coverage(const GfxImage* asset, const GfxImage* mask)
	{
		const auto coverage = mask ? read_highest_mip_decoded(mask, DXGI_FORMAT_R8G8B8A8_UNORM) : std::nullopt;
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(asset->format));
		const auto name = std::format("{}~cc{:08x}", asset->name, mask ? get_name_hash(mask) : 0);
		return dump_repacked(asset, name, zonetool::iw7::TS_COLOR_MAP, [&](const DirectX::Image& image)
		{
			for (auto row = 0u; row < image.height; row++)
			{
				auto* texel = image.pixels + row * image.rowPitch;
				for (auto column = 0u; column < image.width; column++, texel += 4)
				{
					for (auto channel = 0u; channel < 3; channel++)
					{
						texel[channel] = srgb ? to_squared_gamma(texel[channel]) : texel[channel];
					}

					texel[3] = coverage ? to_byte(get_mean_red(*coverage->GetImage(0, 0, 0), image, row, column)) : 0xFF;
				}
			}
		});
	}

	std::optional<std::array<float, 3>> get_mean_color(const GfxImage* asset, const GfxImage* mask)
	{
		const auto decoded = read_highest_mip_decoded(asset, DXGI_FORMAT_R8G8B8A8_UNORM);
		const auto coverage = mask ? read_highest_mip_decoded(mask, DXGI_FORMAT_R8G8B8A8_UNORM) : std::nullopt;
		if (!decoded)
		{
			return {};
		}

		const auto& image = *decoded->GetImage(0, 0, 0);
		const auto srgb = DirectX::IsSRGB(get_dxgi_format(asset->format));

		std::array<double, 3> sum{};
		auto count = 0u;
		for (auto row = 0u; row < image.height; row++)
		{
			const auto* texel = image.pixels + row * image.rowPitch;
			for (auto column = 0u; column < image.width; column++, texel += 4)
			{
				if (coverage && get_mean_red(*coverage->GetImage(0, 0, 0), image, row, column) < 0.5f)
				{
					continue;
				}

				for (auto channel = 0u; channel < sum.size(); channel++)
				{
					sum[channel] += srgb ? srgb_to_linear(texel[channel]) : texel[channel] / 255.0f;
				}

				count++;
			}
		}

		if (!count)
		{
			return {};
		}

		return std::array{static_cast<float>(sum[0] / count), static_cast<float>(sum[1] / count), static_cast<float>(sum[2] / count)};
	}

	std::optional<std::array<std::string, 3>> dump_lightmap(const GfxLightmapRaw& lightmap, const std::string& name, const float scale)
	{
		const auto fraction = decode_raw(lightmap.textures[0], DXGI_FORMAT_R32G32B32A32_FLOAT);
		const auto irradiance = decode_raw(lightmap.textures[1], DXGI_FORMAT_R32G32B32A32_FLOAT);
		const auto direction = decode_raw(lightmap.textures[2], DXGI_FORMAT_R8G8_UNORM);
		const auto& desc = lightmap.textures[1].desc;
		if (!fraction || !irradiance || !direction || !has_size(*fraction, desc) || !has_size(*direction, desc))
		{
			ZONETOOL_WARNING("Cannot decode lightmap \"%s\"", name.data());
			return {};
		}

		const std::size_t width = desc.width;
		const std::size_t height = desc.height;
		DirectX::ScratchImage lighting;
		if (FAILED(lighting.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height * 2, 1, 1)))
		{
			return {};
		}

		const auto& target = *lighting.GetImage(0, 0, 0);
		for (auto row = 0u; row < height; row++)
		{
			const auto* fraction_row = get_row<DirectX::XMFLOAT4>(*fraction->GetImage(0, 0, 0), row);
			const auto* irradiance_row = get_row<DirectX::XMFLOAT4>(*irradiance->GetImage(0, 0, 0), row);
			const auto* direction_row = get_row<std::array<std::uint8_t, 2>>(*direction->GetImage(0, 0, 0), row);
			auto* ambient_row = get_row<DirectX::XMFLOAT4>(target, row);
			auto* directional_row = get_row<DirectX::XMFLOAT4>(target, height + row);
			for (auto column = 0u; column < width; column++)
			{
				const auto ambient = fraction_row[column].x * scale;
				const auto directional = (1.0f - fraction_row[column].x) * scale / std::max(get_octahedron_z(direction_row[column]), 0.001f);
				const auto& light = irradiance_row[column];
				ambient_row[column] = {light.x * ambient, light.y * ambient, light.z * ambient, 1.0f};
				directional_row[column] = {light.x * directional, light.y * directional, light.z * directional, 1.0f};
			}
		}

		const auto secondary = image_compress::compress(lighting, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		if (!secondary)
		{
			ZONETOOL_WARNING("Cannot encode lightmap \"%s\"", name.data());
			return {};
		}

		std::string primary(width / 4 * height / 4 * 8, '\0');
		for (auto block = 0u; block < primary.size(); block += 8)
		{
			primary[block] = primary[block + 1] = '\xFF';
		}

		const std::array<std::string, 3> names{name + "_primary", name + "_secondary", name + "_secondunorm"};
		const auto& direction_image = *direction->GetImage(0, 0, 0);
		dump_lightmap_image(names[0], DXGI_FORMAT_BC4_UNORM, width, height, primary);
		dump_lightmap_image(names[1], DXGI_FORMAT_BC6H_UF16, width, height * 2,
			{reinterpret_cast<const char*>(secondary->GetPixels()), secondary->GetPixelsSize()});
		dump_lightmap_image(names[2], DXGI_FORMAT_R8G8_UNORM, width, height,
			{reinterpret_cast<const char*>(direction_image.pixels), direction_image.slicePitch});
		return names;
	}

	void dump_reflection_probe_array(const GfxImage* octahedron, const GfxSH3Vec* luminance, const std::size_t luminance_count, const char* name)
	{
		const auto format = get_dxgi_format(octahedron->format);
		const auto pixels = get_image_pixels(octahedron);
		const auto tight_pixels = pixels ? remove_level_padding(octahedron, *pixels, 0, octahedron->levelCount) : std::nullopt;
		const auto elements = std::max<std::size_t>(1, octahedron->numElements);

		DirectX::ScratchImage source;
		if (!tight_pixels || format == DXGI_FORMAT_UNKNOWN
			|| FAILED(source.Initialize2D(format, octahedron->width, octahedron->height, elements, octahedron->levelCount))
			|| source.GetPixelsSize() != tight_pixels->size())
		{
			ZONETOOL_WARNING("Cannot read the reflection probes of image \"%s\"", octahedron->name);
			return;
		}

		auto* level_pixels = tight_pixels->data();
		for (auto level = 0u; level < octahedron->levelCount; level++)
		{
			for (auto element = 0u; element < elements; element++)
			{
				const auto* image = source.GetImage(level, element, 0);
				std::memcpy(image->pixels, level_pixels, image->slicePitch);
				level_pixels += image->slicePitch;
			}
		}

		DirectX::ScratchImage decoded;
		if (FAILED(DirectX::Decompress(source.GetImages(), source.GetImageCount(), source.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)))
		{
			ZONETOOL_WARNING("Cannot decode the reflection probes of image \"%s\"", octahedron->name);
			return;
		}

		const std::size_t face_size = std::max(1, octahedron->width / 2);
		std::size_t levels = 1;
		while ((face_size >> levels) > 0)
		{
			levels++;
		}

		DirectX::ScratchImage cubes;
		if (FAILED(cubes.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, face_size, face_size, elements, levels)))
		{
			return;
		}

		for (auto element = 0u; element < elements; element++)
		{
			for (auto level = 0u; level < levels; level++)
			{
				const auto source_level = std::min<std::size_t>(level, octahedron->levelCount - 1);
				for (auto face = 0u; face < 6; face++)
				{
					write_cube_face(*decoded.GetImage(source_level, element, 0), source_level, element < luminance_count ? &luminance[element] : nullptr,
						*cubes.GetImage(level, element * 6 + face, 0), face);
				}
			}
		}

		const auto compressed = image_compress::compress(cubes, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			ZONETOOL_WARNING("Cannot encode the reflection probes of image \"%s\"", octahedron->name);
			return;
		}

		zonetool::iw7::GfxImage image{};
		image.imageFormat = DXGI_FORMAT_BC6H_UF16;
		image.flags = zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE_ARRAY | zonetool::iw7::IMG_DISK_FLAG_PACKED_ATLAS
			| zonetool::iw7::IMG_DISK_FLAG_GAMMA_SRGB | zonetool::iw7::IMG_DISK_FLAG_NOPICMIP;
		image.mapType = zonetool::iw7::MAPTYPE_CUBE_ARRAY;
		image.semantic = zonetool::iw7::TS_FUNCTION;
		image.category = zonetool::iw7::IMG_CATEGORY_AUTO_GENERATED;
		image.width = static_cast<unsigned short>(face_size);
		image.height = static_cast<unsigned short>(face_size);
		image.depth = 1;
		image.numElements = static_cast<unsigned short>(elements);
		image.levelCount = static_cast<unsigned char>(levels);
		image.name = name;
		image.pixelData = compressed->GetPixels();
		image.dataLen1 = static_cast<unsigned int>(compressed->GetPixelsSize());
		image.dataLen2 = image.dataLen1;
		dump_header("images\\" + clean_name(name) + ".iw7Image", &image);
	}

	std::optional<std::string> dump_sky_cubemap(const GfxImage* asset, const std::array<float, 4>& sky_params, float& out_sky_intensity)
	{
		if (!asset)
		{
			return {};
		}

		static std::unordered_map<std::string, float> sky_intensities;
		const auto name = std::string(asset->name) + "_cube";
		if (const auto cached = sky_intensities.find(name); cached != sky_intensities.end())
		{
			out_sky_intensity = cached->second;
			return name;
		}

		const auto decoded = read_highest_mip_decoded(asset, DXGI_FORMAT_R32G32B32A32_FLOAT);
		if (!decoded)
		{
			ZONETOOL_WARNING("Cannot read/decode sky image \"%s\"", asset->name);
			return {};
		}

		const auto* src_img = decoded->GetImage(0, 0, 0);
		const bool hemisphere = (std::bit_cast<std::uint32_t>(sky_params[1]) & 1u) != 0;
		const auto get_sky_uv = [&](const std::array<float, 3>& d) -> std::array<float, 2>
		{
			const auto z = hemisphere ? std::abs(d[2]) : d[2];
			const auto denom = std::max(std::abs(d[0]) + std::abs(d[1]) + std::abs(z), 1e-6f);
			const auto px = d[0] / denom;
			const auto py = d[1] / denom;
			const auto a = z >= 0.0f ? py - px - 1.0f : px - py + 1.0f;
			const auto u = hemisphere ? a * 0.5f + 1.0f : a * 0.25f + 0.5f;
			const auto v = (px + py) * 0.5f + 0.5f;
			if (hemisphere)
			{
				return {u, v};
			}

			return {u * (1.0f - 2.0f * sky_params[2]) + sky_params[2], v * (1.0f - 2.0f * sky_params[3]) + sky_params[3]};
		};

		constexpr std::size_t face_size = 512;
		DirectX::ScratchImage cubes;
		if (FAILED(cubes.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, face_size, face_size, 1, 1)))
		{
			return {};
		}

		auto max_val = 0.0f;
		for (auto face = 0u; face < 6; face++)
		{
			const auto& dst = *cubes.GetImage(0, face, 0);
			for (auto row = 0u; row < face_size; row++)
			{
				auto* line = reinterpret_cast<DirectX::XMFLOAT4*>(dst.pixels + row * dst.rowPitch);
				for (auto col = 0u; col < face_size; col++)
				{
					const auto s = (col + 0.5f) * 2.0f / face_size - 1.0f;
					const auto t = (row + 0.5f) * 2.0f / face_size - 1.0f;
					const auto dir = get_cube_direction(face, s, t);
					const auto uv = get_sky_uv(dir);
					const auto sample = sample_bilinear(*src_img, uv);
					DirectX::XMFLOAT4 val{};
					DirectX::XMStoreFloat4(&val, DirectX::XMVectorScale(sample, std::max(sky_params[0], 0.001f)));
					val.x = std::max(val.x, 0.0f);
					val.y = std::max(val.y, 0.0f);
					val.z = std::max(val.z, 0.0f);
					val.w = 1.0f;
					max_val = std::max({max_val, val.x, val.y, val.z});
					line[col] = val;
				}
			}
		}

		out_sky_intensity = 1.0f;
		if (max_val > 8.0f)
		{
			const auto scale = max_val / 8.0f;
			out_sky_intensity = std::clamp(scale, 1.0f, 10.0f);
			const auto inv = 1.0f / out_sky_intensity;
			for (auto face = 0u; face < 6; face++)
			{
				const auto& dst = *cubes.GetImage(0, face, 0);
				for (auto row = 0u; row < face_size; row++)
				{
					auto* line = reinterpret_cast<DirectX::XMFLOAT4*>(dst.pixels + row * dst.rowPitch);
					for (auto col = 0u; col < face_size; col++)
					{
						line[col].x *= inv;
						line[col].y *= inv;
						line[col].z *= inv;
					}
				}
			}
		}

		const auto compressed = image_compress::compress(cubes, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			ZONETOOL_WARNING("Cannot compress sky cubemap \"%s\"", name.data());
			return {};
		}

		zonetool::iw7::GfxImage image{};
		image.imageFormat = DXGI_FORMAT_BC6H_UF16;
		image.flags = zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE | zonetool::iw7::IMG_DISK_FLAG_NOPICMIP
			| zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS | zonetool::iw7::IMG_DISK_FLAG_CLAMP_U | zonetool::iw7::IMG_DISK_FLAG_CLAMP_V;
		image.mapType = zonetool::iw7::MAPTYPE_CUBE;
		image.semantic = zonetool::iw7::TS_2D;
		image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
		image.width = static_cast<unsigned short>(face_size);
		image.height = static_cast<unsigned short>(face_size);
		image.depth = 1;
		image.numElements = 1;
		image.levelCount = 1;
		image.name = name.data();
		image.pixelData = compressed->GetPixels();
		image.dataLen1 = static_cast<unsigned int>(compressed->GetPixelsSize());
		image.dataLen2 = image.dataLen1;
		dump_header("images\\" + clean_name(name) + ".iw7Image", &image);
		if (mark_dumped(ASSET_TYPE_IMAGE, name))
		{
			add_csv_row("image", name);
		}
		sky_intensities.emplace(name, out_sky_intensity);
		ZONETOOL_INFO("Baked sky cubemap \"%s\" (max %.2f, r_hdrSkyIntensity %.2f)", name.data(), max_val, out_sky_intensity);
		return name;
	}

	void dump_sun_images()
	{
		const auto make_radial = [](const std::string& name, const std::size_t size, const float power, const float core_boost)
		{
			if (!mark_dumped(ASSET_TYPE_IMAGE, name))
			{
				return;
			}

			std::vector<unsigned char> pixels(size * size * 4);
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					const auto u = (x + 0.5f) * 2.0f / size - 1.0f;
					const auto v = (y + 0.5f) * 2.0f / size - 1.0f;
					const auto r = std::sqrt(u * u + v * v);
					const auto falloff = std::pow(std::clamp(1.0f - r, 0.0f, 1.0f), power);
					const auto val = std::clamp(falloff * core_boost, 0.0f, 1.0f);
					const auto idx = (y * size + x) * 4;
					pixels[idx + 0] = to_byte(val);
					pixels[idx + 1] = to_byte(val * 0.94f);
					pixels[idx + 2] = to_byte(val * 0.82f);
					pixels[idx + 3] = to_byte(falloff);
				}
			}

			zonetool::iw7::GfxImage image{};
			image.imageFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
			image.flags = zonetool::iw7::IMG_DISK_FLAG_NOPICMIP | zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS
				| zonetool::iw7::IMG_DISK_FLAG_CLAMP_U | zonetool::iw7::IMG_DISK_FLAG_CLAMP_V;
			image.mapType = zonetool::iw7::MAPTYPE_2D;
			image.semantic = zonetool::iw7::TS_2D;
			image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
			image.width = static_cast<unsigned short>(size);
			image.height = static_cast<unsigned short>(size);
			image.depth = 1;
			image.numElements = 1;
			image.levelCount = 1;
			image.name = name.data();
			image.pixelData = pixels.data();
			image.dataLen1 = static_cast<unsigned int>(pixels.size());
			image.dataLen2 = image.dataLen1;
			dump_header("images\\" + name + ".iw7Image", &image);
		};

		make_radial("sun", 32, 3.0f, 1.0f);
		make_radial("sun_flare", 128, 2.2f, 0.85f);
	}
}
