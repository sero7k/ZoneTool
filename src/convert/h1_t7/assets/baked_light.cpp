#include <std_include.hpp>
#include "baked_light.hpp"
#include "image.hpp"

namespace zonetool::h1::converter::t7::baked_light
{
	namespace
	{
		using geometry::vec3;

		struct lightmap // upper half: light from all sides and x of the direction, lower half: light from one side and y
		{
			std::size_t width;
			std::size_t height;
			std::vector<DirectX::XMFLOAT4> texels;
		};

		std::optional<lightmap> read_lightmap(const GfxImage* asset)
		{
			if (!asset)
			{
				return {};
			}

			const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, asset->name));
			const auto picture = image::load(loaded ? loaded : asset, DXGI_FORMAT_R32G32B32A32_FLOAT);
			if (!picture)
			{
				ZONETOOL_WARNING("lightmap \"%s\" is not readable", asset->name);
				return {};
			}

			const auto* level = picture->GetImage(0, 0, 0);
			lightmap result{level->width, level->height, std::vector<DirectX::XMFLOAT4>(level->width * level->height)};
			for (auto y = std::size_t{}; y < level->height; y++)
			{
				std::memcpy(&result.texels[y * level->width], level->pixels + y * level->rowPitch, level->width * sizeof(DirectX::XMFLOAT4));
			}

			return result;
		}

		DirectX::XMFLOAT4 read_texel(const lightmap& source, const float u, const float v, const std::size_t half)
		{
			const auto rows = source.height / 2;
			const auto x = std::clamp(u * static_cast<float>(source.width) - 0.5f, 0.0f, static_cast<float>(source.width - 1));
			const auto y = std::clamp(v * static_cast<float>(rows) - 0.5f, 0.0f, static_cast<float>(rows - 1));
			const auto column = static_cast<std::size_t>(x), row = static_cast<std::size_t>(y);
			const auto right = x - static_cast<float>(column), down = y - static_cast<float>(row);
			DirectX::XMFLOAT4 result{};
			for (const auto& [column_offset, row_offset, weight] : {std::tuple(0u, 0u, (1.0f - right) * (1.0f - down)), std::tuple(1u, 0u, right * (1.0f - down)), std::tuple(0u, 1u, (1.0f - right) * down), std::tuple(1u, 1u, right * down)})
			{
				const auto& texel = source.texels[(half * rows + std::min<std::size_t>(row + row_offset, rows - 1)) * source.width + std::min<std::size_t>(column + column_offset, source.width - 1)];
				result.x += texel.x * weight;
				result.y += texel.y * weight;
				result.z += texel.z * weight;
				result.w += texel.w * weight;
			}

			return result;
		}

		vec3 get_light(const lightmap& source, const float u, const float v) // lmo_sm_l0n_*
		{
			const auto around = read_texel(source, u, v, 0), directed = read_texel(source, u, v, 1);
			const auto facing = std::sqrt(std::max(1.0f - around.w * around.w - directed.w * directed.w, 0.0f));
			return {around.x + directed.x * facing, around.y + directed.y * facing, around.z + directed.z * facing};
		}

		void add_triangle(const std::array<const GfxWorldVertex*, 3>& vertices, const lightmap& source, const geometry::box& bounds, std::vector<light_sample>& samples)
		{
			constexpr auto step = 16.0f;
			const auto a = geometry::to_vec3(vertices[0]->xyz), b = geometry::to_vec3(vertices[1]->xyz), c = geometry::to_vec3(vertices[2]->xyz);
			geometry::box box;
			box.include(a);
			box.include(b);
			box.include(c);
			const auto across = geometry::cross(geometry::subtract(c, a), geometry::subtract(b, a)); // front faces are clockwise
			const auto twice_area = geometry::length(across);
			for (auto axis = 0; axis < 3; axis++)
			{
				if (box.max[axis] < bounds.min[axis] || box.min[axis] > bounds.max[axis] || twice_area < 1e-3f)
				{
					return;
				}
			}

			const auto longest = std::max({geometry::length(geometry::subtract(b, a)), geometry::length(geometry::subtract(c, a)), geometry::length(geometry::subtract(c, b))});
			const auto parts = std::clamp(static_cast<int>(std::ceil(longest / step)), 1, 256);
			const auto normal = geometry::scale(across, 1.0f / twice_area);
			const auto area = twice_area * 0.5f / static_cast<float>(parts * parts);
			for (auto row = 0; row < parts; row++)
			{
				for (auto column = 0; column < (parts - row) * 2 - 1; column++) // centers of equal triangles
				{
					const auto is_turned = column % 2;
					const auto to_b = (static_cast<float>(column / 2) + (is_turned ? 2.0f : 1.0f) / 3.0f) / static_cast<float>(parts);
					const auto to_c = (static_cast<float>(row) + (is_turned ? 2.0f : 1.0f) / 3.0f) / static_cast<float>(parts);
					const auto to_a = 1.0f - to_b - to_c;
					light_sample sample{{}, normal, {}, area};
					auto is_inside = true;
					for (auto axis = 0; axis < 3; axis++)
					{
						sample.position[axis] = a[axis] * to_a + b[axis] * to_b + c[axis] * to_c;
						is_inside &= sample.position[axis] >= bounds.min[axis] && sample.position[axis] <= bounds.max[axis];
					}

					if (is_inside)
					{
						const auto get_coordinate = [&](const int axis) { return vertices[0]->lmapCoord[axis] * to_a + vertices[1]->lmapCoord[axis] * to_b + vertices[2]->lmapCoord[axis] * to_c; };
						sample.light = get_light(source, get_coordinate(0), get_coordinate(1));
						samples.push_back(sample);
					}
				}
			}
		}
	}

	std::vector<light_sample> read(const GfxWorld* world, const geometry::box& bounds)
	{
		std::vector<std::optional<lightmap>> lightmaps;
		for (const auto& entry : std::span(world->draw.lightmaps, world->draw.lightmapCount))
		{
			lightmaps.push_back(read_lightmap(entry.secondary));
		}

		std::vector<light_sample> samples;
		for (auto i = 0u; i < world->surfaceCount; i++)
		{
			const auto& surface = world->dpvs.surfaces[i];
			const auto index = static_cast<std::size_t>(surface.laf.fields.lightmapIndex);
			if (index >= lightmaps.size() || !lightmaps[index])
			{
				continue;
			}

			const auto* indices = world->draw.indices + surface.tris.baseIndex;
			const auto* vertices = world->draw.vd.vertices + surface.tris.firstVertex;
			for (auto k = 0; k < surface.tris.triCount * 3; k += 3)
			{
				add_triangle({&vertices[indices[k]], &vertices[indices[k + 1]], &vertices[indices[k + 2]]}, *lightmaps[index], bounds, samples);
			}
		}

		return samples;
	}
}
