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

		std::size_t find_first_layer(const TerrainGfx* terrain, const std::size_t tile) // in get_layers
		{
			auto first = 0ull;
			for (auto t = 0u; t < tile; t++)
			{
				first += terrain->tiles[t].layers ? terrain->tiles[t].layerCount : 0;
			}

			return first;
		}

		std::size_t find_first_layer(const TerrainGfx* terrain, const TerrainRegionPart& part, const float cell_size) // near and far tiles overlap, their cells differ
		{
			const auto center_x = (part.mins[0] + part.maxs[0]) * 0.5f;
			const auto center_y = (part.mins[1] + part.maxs[1]) * 0.5f;
			for (auto t = 0u; terrain && terrain->tiles && t < terrain->tileCount; t++)
			{
				const auto& tile = terrain->tiles[t];
				if (tile.cellSize == cell_size && center_x >= tile.mins[0] && center_x <= tile.maxs[0] && center_y >= tile.mins[1] && center_y <= tile.maxs[1])
				{
					return find_first_layer(terrain, t);
				}
			}

			return 0;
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

	std::optional<grime_layer> find_grime_layer()
	{
		std::optional<grime_layer> layer;
		db_enum_assets(ASSET_TYPE_TERRAINGFX, [&](void* header)
		{
			const auto& grime = static_cast<const TerrainGfx*>(header)->weatherGrime;
			if (grime.layerImages && grime.layerCount > 1 && grime.layers && grime.layers->data && grime.layers->count > 1 && grime.layers->stride == sizeof(WeatherGrimeConsts))
			{
				layer = {reinterpret_cast<const WeatherGrimeConsts*>(grime.layers->data) + 1, grime.layerImages + 1};
			}
		});

		return layer;
	}

	std::vector<const TerrainLayer*> get_layers(const TerrainGfx* terrain)
	{
		std::vector<const TerrainLayer*> layers;
		for (const auto& tile : std::span(terrain ? terrain->tiles : nullptr, terrain && terrain->tiles ? terrain->tileCount : 0))
		{
			for (auto i = 0ull; tile.layers && i < tile.layerCount && layers.size() <= 0xFF; i++)
			{
				layers.push_back(&tile.layers[i]);
			}
		}

		return layers;
	}

	void print_weight_pictures(const TerrainGfx* terrain) // which layer of the index picture has the highest weight in each picture
	{
		for (auto t = 0u; t < terrain->tileCount; t++)
		{
			const auto& tile = terrain->tiles[t];
			ZONETOOL_INFO("terrain tile %u: %llu layers, %llu pictures, cell %g, %g %g to %g %g", t, tile.layerCount, tile.imageCount, tile.cellSize, tile.mins[0], tile.mins[1], tile.maxs[0], tile.maxs[1]);
			for (auto i = 0ull; tile.layers && i < tile.layerCount; i++)
			{
				std::string words;
				for (auto at = 0x30u; at < sizeof(TerrainLayer); at += 4)
				{
					words += std::format("{:08x} ", *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<const char*>(&tile.layers[i]) + at));
				}

				ZONETOOL_INFO("terrain tile %u layer %llu from 30: %s", t, i, words.data());
			}

			const auto indices = load_picture(tile.layerIndices);
			if (!indices || indices->GetMetadata().format != DXGI_FORMAT_R8_UINT)
			{
				continue;
			}

			const auto& index_surface = *indices->GetImage(0, 0, 0);
			for (auto i = 0ull; tile.images && i < tile.imageCount; i++)
			{
				const auto picture = load_picture(tile.images[i]);
				if (!picture)
				{
					ZONETOOL_INFO("terrain tile %u picture %llu: not loaded", t, i);
					continue;
				}

				const auto& source = *picture->GetImage(0, 0, 0);
				DirectX::ScratchImage texels;
				const auto result = DirectX::IsCompressed(source.format) ? DirectX::Decompress(source, DXGI_FORMAT_R32G32B32A32_FLOAT, texels)
					: DirectX::Convert(source, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, texels);
				ZONETOOL_INFO("terrain tile %u picture %llu \"%s\": %zux%zu format %d, indices %zux%zu", t, i, xhash_name(tile.images[i]->name).data(), source.width, source.height,
					static_cast<int>(source.format), index_surface.width, index_surface.height);
				if (FAILED(result))
				{
					continue;
				}

				const auto& surface = *texels.GetImage(0, 0, 0);
				const auto* values = reinterpret_cast<const float*>(surface.pixels);
				std::map<std::uint8_t, std::array<double, 5>> sums;
				for (auto y = 0u; y < index_surface.height; y += 3)
				{
					for (auto x = 0u; x < index_surface.width; x += 3)
					{
						const auto* texel = values + ((y * surface.height / index_surface.height) * surface.width + x * surface.width / index_surface.width) * 4;
						auto& sum = sums[index_surface.pixels[y * index_surface.rowPitch + x]];
						for (auto c = 0; c < 4; c++)
						{
							sum[c] += texel[c];
						}

						sum[4] += 1.0;
					}
				}

				std::string line;
				for (const auto& [layer, sum] : sums)
				{
					line += std::format("{}: {:.2f} {:.2f} {:.2f} {:.2f} | ", layer, sum[0] / sum[4], sum[1] / sum[4], sum[2] / sum[4], sum[3] / sum[4]);
				}

				ZONETOOL_INFO("terrain tile %u picture %llu means per layer: %s", t, i, line.data());
			}
		}
	}

	std::vector<std::optional<std::array<float, 3>>> read_layer_colors(const TerrainGfx* terrain) // of the T9 ground picture: the mean or the most common brightness, whichever is nearer to what the layer draws (roads and models lie on some)
	{
		using color_sum = std::array<double, 4>;
		const auto layers = get_layers(terrain);
		print_weight_pictures(terrain);
		std::vector<std::array<color_sum, 42>> histograms(layers.size()); // 40 steps of brightness with a border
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
					const auto layer = find_first_layer(terrain, t) + index_surface.pixels[index_y * index_surface.rowPitch + index_x];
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
		std::vector<double> distances(histograms.size(), std::numeric_limits<double>::max());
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

			const auto own = layers[i]->material ? material::get_layer_color(*layers[i]) : std::nullopt;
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
			distances[i] = get_distance(color);
			result[i] = std::array{static_cast<float>(color[0] / color[3]), static_cast<float>(color[1] / color[3]), static_cast<float>(color[2] / color[3])};
		}

		const auto get_material = [&](const std::size_t layer) { return layers[layer]->material ? layers[layer]->material->name.value : layer; };
		auto shared = result; // the layers of one material share its BO3 material
		for (auto i = 0u; i < layers.size(); i++)
		{
			for (auto other = 0u; other < layers.size(); other++)
			{
				if (get_material(other) == get_material(i) && distances[other] < distances[i])
				{
					shared[i] = result[other];
					distances[i] = distances[other];
				}
			}
		}

		return shared;
	}

	std::vector<tile> build_tiles(const TerrainRegionList* regions, const TerrainGfx* terrain, const unsigned int step, const std::string& map_name)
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

				const auto first_layer = find_first_layer(terrain, part, region.cellSize);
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
						result.layers.push_back(static_cast<std::uint8_t>(first_layer + read_layer(part, source_y * part.width + source_x)));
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
