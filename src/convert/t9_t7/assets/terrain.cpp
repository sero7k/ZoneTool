#include <std_include.hpp>

#include "../include.hpp"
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
