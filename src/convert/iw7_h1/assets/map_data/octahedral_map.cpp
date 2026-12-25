#include <std_include.hpp>

#include "../../include.hpp"
#include "octahedral_map.hpp"
#include "texture.hpp"

#include <formats/image_compress.hpp>
#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		vector3 get_direction(const std::uint32_t face, const float u, const float v) // u and v from -1 to 1
		{
			switch (face)
			{
			case 0: return {1.0f, -v, -u};
			case 1: return {-1.0f, -v, u};
			case 2: return {u, 1.0f, v};
			case 3: return {u, -1.0f, -v};
			case 4: return {u, -v, 1.0f};
			default: return {-u, -v, -1.0f};
			}
		}

		std::uint32_t get_face(const vector3& direction, float& u, float& v)
		{
			const auto size = abs(direction);
			if (size.x >= size.y && size.x >= size.z)
			{
				u = (direction.x > 0.0f ? -direction.z : direction.z) / size.x;
				v = -direction.y / size.x;
				return direction.x > 0.0f ? 0 : 1;
			}

			if (size.y >= size.z)
			{
				u = direction.x / size.y;
				v = (direction.y > 0.0f ? direction.z : -direction.z) / size.y;
				return direction.y > 0.0f ? 2 : 3;
			}

			u = (direction.z > 0.0f ? direction.x : -direction.x) / size.z;
			v = -direction.y / size.z;
			return direction.z > 0.0f ? 4 : 5;
		}

		vector3 decode_octahedral(float x, float y)
		{
			if (std::abs(x) > 1.0f)
			{
				x = std::copysign(2.0f - std::abs(x), x);
				y = -y;
			}

			if (std::abs(y) > 1.0f)
			{
				y = std::copysign(2.0f - std::abs(y), y);
				x = -x;
			}

			const auto z = 1.0f - std::abs(x) - std::abs(y);
			return z >= 0.0f ? vector3{x, y, z} : vector3{std::copysign(1.0f - std::abs(y), x), std::copysign(1.0f - std::abs(x), y), z};
		}

		cube_taps get_taps(const vector3& direction, const std::uint32_t face_size)
		{
			float u, v;
			const auto size = static_cast<float>(face_size);
			const auto face = get_face(direction, u, v);
			const auto x = (u * 0.5f + 0.5f) * size - 0.5f;
			const auto y = (v * 0.5f + 0.5f) * size - 0.5f;
			const auto column = std::floor(x);
			const auto row = std::floor(y);

			cube_taps taps;
			for (auto i = 0u; i < taps.size(); i++)
			{
				const auto tap_x = column + static_cast<float>(i & 1);
				const auto tap_y = row + static_cast<float>(i >> 1);
				float tap_u, tap_v;
				auto& tap = taps[i];
				tap.face = get_face(get_direction(face, (tap_x + 0.5f) * 2.0f / size - 1.0f, (tap_y + 0.5f) * 2.0f / size - 1.0f), tap_u, tap_v);
				tap.x = static_cast<std::uint32_t>(std::clamp((tap_u * 0.5f + 0.5f) * size, 0.0f, size - 1.0f));
				tap.y = static_cast<std::uint32_t>(std::clamp((tap_v * 0.5f + 0.5f) * size, 0.0f, size - 1.0f));
				tap.weight = (i & 1 ? x - column : 1.0f - x + column) * (i >> 1 ? y - row : 1.0f - y + row);
			}

			return taps;
		}

		std::vector<cube_taps> make_taps(const std::size_t size, const std::uint32_t face_size)
		{
			std::vector<cube_taps> taps(size * size);
			for (auto i = 0u; i < taps.size(); i++)
			{
				const auto get_position = [&](const std::size_t texel)
				{
					return (((static_cast<float>(texel) + 0.5f) / static_cast<float>(size) - 0.0625f) / 0.875f) * 2.0f - 1.0f;
				};

				taps[i] = get_taps(decode_octahedral(get_position(i % size), get_position(i / size)), face_size);
			}

			return taps;
		}

		DirectX::ScratchImage read_cube(const GfxImage* image, const std::uint32_t cube)
		{
			const auto format = static_cast<DXGI_FORMAT>(image->imageFormat);
			DirectX::ScratchImage source;
			DirectX::ScratchImage texels;
			if (FAILED(source.InitializeCube(format, image->width, image->height, 1, image->levelCount))
				|| (cube + 1) * source.GetPixelsSize() > image->dataLen1)
			{
				throw std::runtime_error("map data: the reflection probe image is too small");
			}

			std::memcpy(source.GetPixels(), image->pixelData + cube * source.GetPixelsSize(), source.GetPixelsSize());
			if (FAILED(DirectX::Decompress(source.GetImages(), source.GetImageCount(), source.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
			{
				throw std::runtime_error("map data: cannot read the reflection probe image");
			}

			return texels;
		}
	}

	void write_probe_maps(const GfxImage* cube_array)
	{
		const auto* loaded = cube_array ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, cube_array->name)) : nullptr;
		const auto* source = loaded ? loaded : cube_array;
		const auto cubes = source && source->pixelData ? source->numElements : 0u;
		if (!cubes)
		{
			ZONETOOL_WARNING("The map has no reflection probe image");
			add_map_texture("probeMaps", make_array(DXGI_FORMAT_BC6H_UF16, 16, 16, 1, 1), zonetool::h1::MAPTYPE_ARRAY, SAMPLER_LINEAR_MIPS);
			return;
		}

		std::array<std::vector<cube_taps>, 6> taps;
		parallel::for_each(taps.size(), 1, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto level = begin; level < end; level++)
			{
				const auto source_level = std::min<std::size_t>(level, source->levelCount - 1);
				taps[level] = make_taps(512 >> level, std::max(1u, static_cast<std::uint32_t>(source->width) >> source_level));
			}
		});

		auto maps = make_array(DXGI_FORMAT_BC6H_UF16, 512, 512, cubes, taps.size());
		const auto map = make_array(DXGI_FORMAT_R32G32B32A32_FLOAT, 512, 512, 1, taps.size());
		for (auto cube = 0u; cube < cubes; cube++)
		{
			const auto texels = read_cube(source, cube);
			for (auto level = 0u; level < taps.size(); level++)
			{
				const auto source_level = std::min<std::size_t>(level, texels.GetMetadata().mipLevels - 1);
				auto* target = reinterpret_cast<texel*>(map.GetImage(level, 0, 0)->pixels);
				parallel::for_each(taps[level].size(), 4096, [&](const std::size_t begin, const std::size_t end)
				{
					for (auto i = begin; i < end; i++)
					{
						target[i] = {0.0f, 0.0f, 0.0f, 1.0f};
						for (const auto& tap : taps[level][i])
						{
							const auto* face = texels.GetImage(source_level, tap.face, 0);
							const auto& color = reinterpret_cast<const texel*>(face->pixels + tap.y * face->rowPitch)[tap.x];
							for (auto channel = 0u; channel < 3; channel++)
							{
								target[i][channel] += color[channel] * tap.weight;
							}
						}
					}
				});
			}

			const auto compressed = image_compress::compress(map, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed)
			{
				throw std::runtime_error("map data: cannot compress a reflection probe map");
			}

			std::memcpy(maps.GetImage(0, cube, 0)->pixels, compressed->GetPixels(), compressed->GetPixelsSize());
		}

		add_map_texture("probeMaps", maps, zonetool::h1::MAPTYPE_ARRAY, SAMPLER_LINEAR_MIPS);
	}
}
