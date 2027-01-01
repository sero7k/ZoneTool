#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "terrain.hpp"

namespace zonetool::t9::converter::t7::terrain
{
	namespace
	{
		std::uint8_t read_layer(const TerrainRegionPart& part, const unsigned int sample)
		{
			if (!part.data)
			{
				return static_cast<std::uint8_t>(part.bitsPerSample); // one layer: its index
			}

			const auto bit = sample * part.bitsPerSample;
			auto value = 0u;
			for (auto i = 0u; i < part.bitsPerSample; i++)
			{
				const auto position = bit + i;
				const auto byte = part.paletteCount + (position >> 3);
				if (byte < part.dataSize && (part.data[byte] >> (position & 7)) & 1)
				{
					value |= 1u << i;
				}
			}

			return value < part.paletteCount ? part.data[value] : 0;
		}

		std::optional<DirectX::ScratchImage> load_picture(const GfxImage* image)
		{
			if (image && zonetool::t9::image::is_placeholder(image))
			{
				if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(image->name))))
				{
					image = loaded;
				}
			}

			return image ? zonetool::t9::load_image(image) : std::nullopt;
		}

		bool is_same_layer(const DirectX::Image& indices, const int x, const int y, const int reach)
		{
			const auto read = [&](const int column, const int row)
			{
				return indices.pixels[std::clamp(row, 0, static_cast<int>(indices.height) - 1) * indices.rowPitch + std::clamp(column, 0, static_cast<int>(indices.width) - 1)];
			};
			for (auto row = y - reach; row <= y + reach; row++)
			{
				for (auto column = x - reach; column <= x + reach; column++)
				{
					if (read(column, row) != read(x, y))
					{
						return false;
					}
				}
			}

			return true;
		}

		bool has_ground(const TerrainRegionPart& part, const unsigned int x, const unsigned int y, const unsigned int step)
		{
			for (auto cell_y = y; part.bits && cell_y < std::min(y + step, part.height - 1u); cell_y++)
			{
				for (auto cell_x = x; cell_x < std::min(x + step, part.width - 1u); cell_x++)
				{
					const auto bit = cell_y * part.width + cell_x;
					if ((part.bits[bit >> 3] >> (bit & 7)) & 1)
					{
						return true;
					}
				}
			}

			return !part.bits;
		}
	}

	std::vector<std::optional<std::array<float, 3>>> read_layer_colors(const TerrainGfx* terrain) // of the T9 ground picture: the mean or the most common brightness, whichever is nearer to what the layer draws (roads and models lie on some)
	{
		using color_sum = std::array<double, 4>;
		std::vector<std::array<color_sum, 42>> histograms(terrain->tiles[0].layerCount); // 40 steps of brightness with a border
		for (auto t = 0u; t < terrain->tileCount; t++)
		{
			const auto& tile = terrain->tiles[t];
			const auto indices = load_picture(tile.layerIndices);
			const auto colors = load_picture(tile.groundColor);
			if (!indices || indices->GetMetadata().format != DXGI_FORMAT_R8_UINT || !colors)
			{
				continue;
			}

			DirectX::ScratchImage texels;
			if (FAILED(DirectX::Decompress(*colors->GetImage(0, 0, 0), DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
			{
				continue;
			}

			const auto& index_surface = *indices->GetImage(0, 0, 0);
			const auto& color_surface = *texels.GetImage(0, 0, 0);
			const auto* values = reinterpret_cast<const float*>(color_surface.pixels);
			const auto radius = 2u;
			const auto reach = static_cast<int>((radius * index_surface.width + color_surface.width - 1) / color_surface.width);
			for (auto y = radius; y + radius < color_surface.height; y++)
			{
				for (auto x = radius; x + radius < color_surface.width; x++)
				{
					const auto index_x = static_cast<int>(x * index_surface.width / color_surface.width);
					const auto index_y = static_cast<int>(y * index_surface.height / color_surface.height);
					const auto layer = index_surface.pixels[index_y * index_surface.rowPitch + index_x];
					if (layer >= histograms.size() || !is_same_layer(index_surface, index_x, index_y, reach))
					{
						continue;
					}

					color_sum sum{};
					for (auto row = y - radius; row <= y + radius; row++)
					{
						for (auto column = x - radius; column <= x + radius; column++)
						{
							const auto* texel = values + (row * color_surface.width + column) * 4;
							if (texel[0] + texel[1] + texel[2] < 0.005f) // the finer tile covers the black part
							{
								continue;
							}

							std::transform(texel, texel + 3, sum.begin(), sum.begin(), std::plus<double>());
							sum[3] += 1.0;
						}
					}

					if (sum[3] == 0.0)
					{
						continue;
					}

					const auto brightness = (sum[0] + sum[1] + sum[2]) / sum[3] / 3.0;
					auto& step = histograms[layer][1 + static_cast<std::size_t>(std::clamp(brightness * 40.0, 0.0, 39.0))];
					for (auto c = 0u; c < 3; c++)
					{
						step[c] += sum[c] / sum[3];
					}

					step[3] += 1.0;
				}
			}
		}

		std::vector<std::optional<std::array<float, 3>>> result(histograms.size());
		for (auto i = 0u; i < histograms.size(); i++)
		{
			color_sum best{}, all{};
			for (auto step = 1u; step + 1 < histograms[i].size(); step++)
			{
				color_sum sum{};
				for (const auto& part : std::span(histograms[i]).subspan(step - 1, 3))
				{
					std::ranges::transform(part, sum, sum.begin(), std::plus<double>());
				}

				std::ranges::transform(histograms[i][step], all, all.begin(), std::plus<double>());
				best = sum[3] > best[3] ? sum : best;
			}

			if (all[3] < 256.0)
			{
				continue;
			}

			const auto own = terrain->tiles[0].layers[i].material ? material::get_layer_color(terrain->tiles[0].layers[i]) : std::nullopt;
			const auto get_distance = [&](const color_sum& sum)
			{
				auto distance = 0.0;
				for (auto c = 0u; own && c < 3; c++)
				{
					distance += std::abs(std::log(std::max(sum[c] / sum[3], 0.001) / std::max<double>((*own)[c], 0.001)));
				}

				return distance;
			};
			const auto& color = get_distance(best) < get_distance(all) ? best : all;
			result[i] = std::array{static_cast<float>(color[0] / color[3]), static_cast<float>(color[1] / color[3]), static_cast<float>(color[2] / color[3])};
		}

		return result;
	}

	std::vector<tile> build_tiles(const TerrainRegionList* regions, const unsigned int step, const std::string& map_name)
	{
		std::vector<tile> tiles;
		auto matched = 0u;
		auto holes = 0u;
		for (auto r = 0u; regions && regions->regions && r < regions->regionCount; r++)
		{
			const auto& region = regions->regions[r];
			for (auto p = 0u; region.parts && p < region.partCount; p++)
			{
				const auto& part = region.parts[p];
				if (!part.values || part.width < 2 || part.height < 2 || part.bitCount != part.width * part.height)
				{
					continue;
				}

				auto& result = tiles.emplace_back();
				result.width = (part.width - 1 + step - 1) / step + 1;
				result.height = (part.height - 1 + step - 1) / step + 1;
				result.cell_size = region.cellSize * step;
				std::ranges::fill(result.mins, FLT_MAX);
				std::ranges::fill(result.maxs, -FLT_MAX);
				for (auto y = 0u; y < result.height; y++)
				{
					const auto source_y = std::min(y * step, part.height - 1u);
					for (auto x = 0u; x < result.width; x++)
					{
						const auto source_x = std::min(x * step, part.width - 1u);
						const std::array<float, 3> position{part.mins[0] + source_x * region.cellSize, part.mins[1] + source_y * region.cellSize,
							region.origin[2] + part.values[source_y * part.width + source_x] * region.heightScale};
						for (auto axis = 0; axis < 3; axis++)
						{
							result.mins[axis] = std::min(result.mins[axis], position[axis]);
							result.maxs[axis] = std::max(result.maxs[axis], position[axis]);
						}

						result.positions.push_back(position);
						result.layers.push_back(read_layer(part, source_y * part.width + source_x));
					}
				}

				for (auto y = 0u; y + 1 < result.height; y++)
				{
					for (auto x = 0u; x + 1 < result.width; x++)
					{
						if (!has_ground(part, x * step, y * step, step))
						{
							holes++;
							continue;
						}

						const auto v00 = static_cast<std::uint16_t>(y * result.width + x);
						const auto v10 = static_cast<std::uint16_t>(v00 + 1);
						const auto v01 = static_cast<std::uint16_t>(v00 + result.width);
						const auto v11 = static_cast<std::uint16_t>(v01 + 1);
						result.indices.insert(result.indices.end(), {v00, v10, v11, v00, v11, v01});
					}
				}

				if (step == 1 && std::abs(result.mins[2] - part.mins[2]) < 0.01f && std::abs(result.maxs[2] - part.maxs[2]) < 0.01f)
				{
					matched++;
				}
			}
		}

		ZONETOOL_INFO("terrain \"%s\": %zu height tiles at step %u (%u with bounds equal to their samples), %u cells are holes", map_name.data(), tiles.size(), step, matched, holes);
		return tiles;
	}
}
