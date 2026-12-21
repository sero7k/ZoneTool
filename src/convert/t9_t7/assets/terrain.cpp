#include <std_include.hpp>

#include "../include.hpp"
#include "terrain.hpp"

#include <bit>

namespace zonetool::t9::converter::t7::terrain
{
	namespace
	{
		std::uint8_t read_layer(const TerrainRegionPart& part, const unsigned int sample, const bool high_bit_first = false)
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
				const auto shift = high_bit_first ? 7 - (position & 7) : position & 7;
				if (byte < part.dataSize && (part.data[byte] >> shift) & 1)
				{
					value |= 1u << i;
				}
			}

			return value < part.paletteCount ? part.data[value] : 0;
		}
	}

	std::vector<tile> build_tiles(const TerrainRegionList* regions, const unsigned int step, const std::string& map_name)
	{
		std::vector<tile> tiles;
		auto matched = 0u;
		auto masked = 0u;
		std::uint64_t pairs = 0, equal_low = 0, equal_high = 0;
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

				for (auto i = 0u; step == 1 && part.data && i + 1 < part.bitCount; i++)
				{
					if ((i + 1) % part.width == 0)
					{
						continue;
					}

					pairs++;
					equal_low += read_layer(part, i) == read_layer(part, i + 1);
					equal_high += read_layer(part, i, true) == read_layer(part, i + 1, true);
				}

				for (auto i = 0u; part.bits && i < (part.bitCount + 7u) >> 3; i++)
				{
					masked += std::popcount(part.bits[i]);
				}
			}
		}

		ZONETOOL_INFO("terrain \"%s\": %zu height tiles at step %u (%u with bounds equal to their samples), %u masked samples, layer neighbours equal %llu / %llu (low bit first), %llu (high bit first)",
			map_name.data(), tiles.size(), step, matched, masked, equal_low, pairs, equal_high);
		return tiles;
	}

	std::optional<float> height_at(const TerrainRegionList* regions, const float x, const float y)
	{
		std::optional<float> result;
		auto best_cell = FLT_MAX;
		for (auto r = 0u; regions && regions->regions && r < regions->regionCount; r++)
		{
			const auto& region = regions->regions[r];
			if (region.cellSize <= 0.0f || region.cellSize >= best_cell)
			{
				continue;
			}

			for (auto p = 0u; region.parts && p < region.partCount; p++)
			{
				const auto& part = region.parts[p];
				if (!part.values || part.width < 2 || part.height < 2 || part.bitCount != part.width * part.height)
				{
					continue;
				}

				const auto fx = (x - part.mins[0]) / region.cellSize;
				const auto fy = (y - part.mins[1]) / region.cellSize;
				if (fx < 0.0f || fy < 0.0f || fx > part.width - 1.0f || fy > part.height - 1.0f)
				{
					continue;
				}

				const auto cx = std::min(static_cast<unsigned int>(fx), part.width - 2u);
				const auto cy = std::min(static_cast<unsigned int>(fy), part.height - 2u);
				const auto u = fx - cx;
				const auto v = fy - cy;
				const auto z = [&](const unsigned int sx, const unsigned int sy)
				{
					return region.origin[2] + part.values[sy * part.width + sx] * region.heightScale;
				};

				const auto z00 = z(cx, cy);
				const auto z10 = z(cx + 1, cy);
				const auto z01 = z(cx, cy + 1);
				const auto z11 = z(cx + 1, cy + 1);
				result = u >= v ? z00 + u * (z10 - z00) + v * (z11 - z10) : z00 + v * (z01 - z00) + u * (z11 - z01);
				best_cell = region.cellSize;
				break;
			}
		}

		return result;
	}
}
