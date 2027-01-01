#include <std_include.hpp>
#include "hdr_cube.hpp"
#include "image.hpp"

#include <formats/images/image_compress.hpp>

namespace zonetool::h1::converter::t7::hdr_cube
{
	namespace
	{
		constexpr auto face_count = std::size_t{6};

		std::size_t get_level_size(const std::size_t size, const std::size_t level)
		{
			return std::max<std::size_t>(size >> level, 1);
		}

		bool read_surface(const DirectX::Image& surface, const std::span<vec3> texels)
		{
			DirectX::ScratchImage decoded;
			const auto result = DirectX::IsCompressed(surface.format) ? DirectX::Decompress(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)
				: DirectX::Convert(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(result))
			{
				return false;
			}

			const auto* values = reinterpret_cast<const float*>(decoded.GetPixels());
			for (std::size_t i = 0; i < texels.size(); i++)
			{
				texels[i] = geometry::to_vec3(values + i * 4);
			}

			return true;
		}
	}

	cube::cube(const std::size_t size, const std::size_t level_count) : size_(size), levels_(level_count)
	{
		for (auto level = std::size_t{}; level < level_count; level++)
		{
			const auto side = get_level_size(size, level);
			this->levels_[level].resize(side * side * face_count);
		}
	}

	vec3& cube::at(const std::size_t level, const std::size_t face, const std::size_t x, const std::size_t y)
	{
		const auto side = get_level_size(this->size_, level);
		return this->levels_[level][(face * side + y) * side + x];
	}

	const vec3& cube::at(const std::size_t level, const std::size_t face, const std::size_t x, const std::size_t y) const
	{
		const auto side = get_level_size(this->size_, level);
		return this->levels_[level][(face * side + y) * side + x];
	}

	std::size_t cube::size() const
	{
		return this->size_;
	}

	std::size_t cube::level_count() const
	{
		return this->levels_.size();
	}

	vec3 cube::sample_level(const vec3& direction, const std::size_t level) const // clamped at the edges of a face
	{
		const std::array<float, 3> sides{std::abs(direction[0]), std::abs(direction[1]), std::abs(direction[2])};
		const auto axis = static_cast<std::size_t>(std::ranges::max_element(sides) - sides.begin());
		const auto sign = direction[axis] < 0.0f ? -1.0f : 1.0f;
		const auto face = axis * 2 + (sign < 0.0f ? 1 : 0);
		const auto scale = 1.0f / std::max(sides[axis], 1e-20f);
		const auto s = (axis == 0 ? -direction[2] * sign : axis == 1 ? direction[0] : direction[0] * sign) * scale;
		const auto t = (axis == 1 ? direction[2] * sign : -direction[1]) * scale;

		const auto last = static_cast<float>(get_level_size(this->size_, level) - 1);
		const auto x = std::clamp((s + 1.0f) * 0.5f * (last + 1.0f) - 0.5f, 0.0f, last);
		const auto y = std::clamp((t + 1.0f) * 0.5f * (last + 1.0f) - 0.5f, 0.0f, last);
		const auto left = static_cast<std::size_t>(x), top = static_cast<std::size_t>(y);
		const auto right = std::min(left + 1, static_cast<std::size_t>(last)), bottom = std::min(top + 1, static_cast<std::size_t>(last));
		vec3 result{};
		for (auto channel = 0; channel < 3; channel++)
		{
			const auto upper = std::lerp(this->at(level, face, left, top)[channel], this->at(level, face, right, top)[channel], x - static_cast<float>(left));
			const auto lower = std::lerp(this->at(level, face, left, bottom)[channel], this->at(level, face, right, bottom)[channel], x - static_cast<float>(left));
			result[channel] = std::lerp(upper, lower, y - static_cast<float>(top));
		}

		return result;
	}

	vec3 cube::sample(const vec3& direction, const float level) const
	{
		const auto clamped = std::clamp(level, 0.0f, static_cast<float>(this->levels_.size() - 1));
		const auto first = static_cast<std::size_t>(clamped);
		const auto a = this->sample_level(direction, first);
		const auto b = this->sample_level(direction, std::min(first + 1, this->levels_.size() - 1));
		const auto share = clamped - static_cast<float>(first);
		return {std::lerp(a[0], b[0], share), std::lerp(a[1], b[1], share), std::lerp(a[2], b[2], share)};
	}

	vec3 get_direction(const std::size_t face, const float s, const float t)
	{
		switch (face)
		{
		case 0: return {1.0f, -t, -s};
		case 1: return {-1.0f, -t, s};
		case 2: return {s, 1.0f, t};
		case 3: return {s, -1.0f, -t};
		case 4: return {s, -t, 1.0f};
		default: return {-s, -t, -1.0f};
		}
	}

	std::optional<cube> load(const GfxImage* asset)
	{
		const auto data = asset->mapType == MAPTYPE_CUBE && asset->width == asset->height && !asset->streamed ? image::read_levels(asset) : std::nullopt;
		if (!data)
		{
			return {};
		}

		cube result(asset->width, std::max<std::size_t>(asset->levelCount, 1));
		auto offset = std::size_t{};
		for (auto face = std::size_t{}; face < face_count; face++)
		{
			for (auto level = std::size_t{}; level < result.level_count(); level++)
			{
				const auto side = get_level_size(result.size(), level);
				DirectX::Image surface{side, side, asset->imageFormat};
				if (FAILED(DirectX::ComputePitch(surface.format, side, side, surface.rowPitch, surface.slicePitch)) || offset + surface.slicePitch > data->size())
				{
					return {};
				}

				surface.pixels = reinterpret_cast<std::uint8_t*>(const_cast<char*>(data->data())) + offset;
				offset += surface.slicePitch;
				if (!read_surface(surface, {&result.at(level, face, 0, 0), side * side}))
				{
					return {};
				}
			}
		}

		return result;
	}

	std::string compress(const std::vector<vec3>& texels, const std::size_t width, const std::size_t height)
	{
		DirectX::ScratchImage picture;
		if (FAILED(picture.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, 1, 1)))
		{
			return {};
		}

		auto* values = reinterpret_cast<float*>(picture.GetPixels());
		for (const auto& texel : texels)
		{
			for (const auto value : texel)
			{
				*values++ = std::clamp(value, 0.0f, 65000.0f);
			}

			*values++ = 1.0f;
		}

		const auto blocks = image_compress::compress(picture, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		return blocks ? std::string(reinterpret_cast<const char*>(blocks->GetPixels()), blocks->GetPixelsSize()) : std::string();
	}
}
