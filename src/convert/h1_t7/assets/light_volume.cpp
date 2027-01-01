#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "image.hpp"
#include "light_volume.hpp"

#include <formats/lighting/light_grid.hpp>
#include <t7/sun_volume.hpp>

#include <DirectXPackedVector.h>

namespace zonetool::h1::converter::t7::light_volume
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace sun_volume = target::sun_volume;

		using geometry::vec3;

		constexpr vec3 cell_size{32.0f, 32.0f, 64.0f};
		constexpr vec3 grid_origin{4096.0f, 4096.0f, 2048.0f}; // cell of the map origin
		constexpr auto leaf_size_bits = 7;

		using axis_weights = std::array<std::array<float, light_grid::basis_dir_count>, 6>;

		axis_weights make_axis_weights() // least squares of light(n) = sum of n^2 x the color of its side
		{
			std::array<std::array<double, 12>, 6> rows{};
			std::array<std::array<double, light_grid::basis_dir_count>, 6> shares{};
			for (auto i = 0u; i < light_grid::basis_dir_count; i++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					const double value = light_grid::basis_dirs[i][axis];
					shares[axis * 2 + (value > 0.0 ? 0 : 1)][i] = value * value;
				}
			}

			for (auto row = 0u; row < 6; row++)
			{
				for (auto column = 0u; column < 6; column++)
				{
					rows[row][column] = std::inner_product(shares[row].begin(), shares[row].end(), shares[column].begin(), 0.0);
				}

				rows[row][6 + row] = 1.0;
			}

			for (auto pivot = 0u; pivot < 6; pivot++)
			{
				const auto divisor = rows[pivot][pivot]; // positive definite
				std::ranges::transform(rows[pivot], rows[pivot].begin(), [&](const double value) { return value / divisor; });
				for (auto row = 0u; row < 6; row++)
				{
					const auto factor = rows[row][pivot];
					for (auto column = 0u; row != pivot && column < 12; column++)
					{
						rows[row][column] -= factor * rows[pivot][column];
					}
				}
			}

			axis_weights weights{};
			for (auto side = 0u; side < 6; side++)
			{
				for (auto i = 0u; i < light_grid::basis_dir_count; i++)
				{
					for (auto k = 0u; k < 6; k++)
					{
						weights[side][i] += static_cast<float>(rows[side][6 + k] * shares[k][i]);
					}
				}
			}

			return weights;
		}

		axis_light to_axes(const light_grid::palette_sh& entry)
		{
			static const auto weights = make_axis_weights();
			float light[light_grid::basis_dir_count][3];
			light_grid::evaluate(entry, light);
			axis_light result{};
			for (auto side = 0u; side < 6; side++)
			{
				for (auto channel = 0; channel < 3; channel++)
				{
					for (auto i = 0u; i < light_grid::basis_dir_count; i++)
					{
						result[side][channel] += weights[side][i] * light[i][channel];
					}

					result[side][channel] = std::max(result[side][channel], 0.0f) / comworld::light_shape::bo3_light_scale;
				}
			}

			return result;
		}

		float get_sum(const axis_light& light)
		{
			auto sum = 0.0f;
			for (const auto& color : light)
			{
				sum += color[0] + color[1] + color[2];
			}

			return sum;
		}

		std::size_t fill_empty_cells(volume& result) // from the lit cells around them, they are inside of walls
		{
			const auto& [width, height, depth] = result.dims;
			const std::array<std::size_t, 3> steps{1, width, static_cast<std::size_t>(width) * height};
			std::vector<bool> is_lit(result.cells.size());
			std::ranges::transform(result.cells, is_lit.begin(), [](const axis_light& light) { return get_sum(light) > 0.0f; });
			const auto empty = static_cast<std::size_t>(std::ranges::count(is_lit, false));
			if (empty == result.cells.size())
			{
				return empty;
			}

			for (auto left = empty; left;)
			{
				const auto before = is_lit;
				for (auto i = std::size_t{}; i < result.cells.size(); i++)
				{
					if (before[i])
					{
						continue;
					}

					const std::array<std::size_t, 3> position{i % width, i / width % height, i / steps[2]};
					axis_light sum{};
					auto count = 0.0f;
					for (auto axis = 0; axis < 3; axis++)
					{
						for (const auto offset : {-1, 1})
						{
							if (offset < 0 ? position[axis] == 0 : position[axis] + 1 == result.dims[axis])
							{
								continue;
							}

							const auto neighbor = offset < 0 ? i - steps[axis] : i + steps[axis];
							if (!before[neighbor])
							{
								continue;
							}

							count++;
							for (auto side = 0u; side < 6; side++)
							{
								for (auto channel = 0; channel < 3; channel++)
								{
									sum[side][channel] += result.cells[neighbor][side][channel];
								}
							}
						}
					}

					if (count > 0.0f)
					{
						std::ranges::transform(sum, result.cells[i].begin(), [&](const vec3& color) { return geometry::scale(color, 1.0f / count); });
						is_lit[i] = true;
						left--;
					}
				}
			}

			return empty;
		}
	}

	std::optional<volume> read(const GfxLightGrid& grid)
	{
		const auto& tree = grid.tree[0];
		if (!tree.nodeCount || !tree.p_nodeTable || !tree.p_leafTable || !grid.paletteBitstream || !grid.paletteEntryAddress)
		{
			return {};
		}

		volume result{};
		for (auto axis = 0; axis < 3; axis++)
		{
			result.dims[axis] = static_cast<std::uint32_t>(tree.coordMaxGridSpace[axis] - tree.coordMinGridSpace[axis] + 1);
			result.bounds.min[axis] = (static_cast<float>(tree.coordMinGridSpace[axis]) - grid_origin[axis]) * cell_size[axis];
			result.bounds.max[axis] = (static_cast<float>(tree.coordMaxGridSpace[axis]) - grid_origin[axis]) * cell_size[axis];
		}

		const auto view = light_grid::make_tree_view(tree, leaf_size_bits);
		const light_grid::palette_config config{grid.rangeExponent8BitsEncoding, grid.rangeExponent12BitsEncoding, grid.rangeExponent16BitsEncoding};
		std::unordered_map<std::uint32_t, axis_light> palette;
		result.cells.resize(static_cast<std::size_t>(result.dims[0]) * result.dims[1] * result.dims[2]);
		for (auto i = std::size_t{}; i < result.cells.size(); i++)
		{
			const std::array<std::size_t, 3> cell{i % result.dims[0], i / result.dims[0] % result.dims[1], i / result.dims[0] / result.dims[1]};
			unsigned short position[3];
			for (auto axis = 0; axis < 3; axis++)
			{
				position[axis] = static_cast<unsigned short>(tree.coordMinGridSpace[axis] + cell[axis]);
			}

			light_grid::voxel voxel{};
			if (!light_grid::find_voxel(view, position, voxel) || voxel.color_index >= grid.paletteEntryCount || voxel.color_index == grid.missingGridColorIndex)
			{
				continue;
			}

			const auto [entry, added] = palette.try_emplace(voxel.color_index);
			const auto address = static_cast<std::uint32_t>(grid.paletteEntryAddress[voxel.color_index]);
			if (added && address < grid.paletteBitstreamSize)
			{
				light_grid::palette_sh decoded{};
				light_grid::decode_palette_entry(config, grid.paletteBitstream + address, decoded);
				entry->second = to_axes(decoded);
			}

			result.cells[i] = entry->second;
		}

		const auto empty = fill_empty_cells(result);
		ZONETOOL_INFO("light grid: %ux%ux%u cells, %zu colors, %zu cells without light are filled", result.dims[0], result.dims[1], result.dims[2], palette.size(), empty);
		return empty < result.cells.size() ? std::optional(std::move(result)) : std::nullopt;
	}

	void build(const volume& source, const std::string& map_name, target::GfxSunVolume& target_volume, utils::memory::allocator& allocator)
	{
		auto& probes = target_volume.reflectionProbes[0];
		const auto exposure = probes.configs[1].exposure;
		const char* axes[] = {"x", "y", "z"};
		target::GfxImage** images[] = {&target_volume.probeVolumes[0].X, &target_volume.probeVolumes[0].Y, &target_volume.probeVolumes[0].Z};
		std::string data;
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto start = data.size();
			for (const auto side : {axis * 2, axis * 2 + 1}) // the positive directions in the first half of the depth
			{
				for (const auto& cell : source.cells)
				{
					const auto color = geometry::scale(cell[side], 1.0f / exposure);
					const DirectX::PackedVector::XMFLOAT3PK texel(color[0], color[1], color[2]);
					data.append(reinterpret_cast<const char*>(&texel.v), sizeof(texel.v));
				}
			}

			const sun_volume::image_layout layout{target::MAPTYPE_3D, target::IMG_CATEGORY_LIGHTMAP, DXGI_FORMAT_R11G11B10_FLOAT, source.dims[0], source.dims[1], source.dims[2] * 2, 1,
				static_cast<std::uint32_t>(data.size() - start), target::IMG_SEMANTIC_UNKNOWN};
			*images[axis] = sun_volume::make_buffer_image(std::format("volume0_state0_probe_{}_texture_{}", axes[axis], map_name), layout, {write_asset, image::hash_name}, allocator);
		}

		target_volume.probeVolumes[0].pixelData = sun_volume::make_buffer(target_volume.probeVolumes[0].X->name, target::SWT_PROBE_VOLUME, data, allocator);
		for (auto i = 0u; i <= probes.localReflectionProbeCount; i++)
		{
			auto& probe = probes.configs[i];
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto depth = static_cast<float>(source.dims[axis] * (axis == 2 ? 2 : 1));
				probe.volumeCoordMul[axis] = static_cast<float>(source.dims[axis] - 1) / depth; // stock
				probe.volumeCoordAdd[axis] = 0.5f / depth;
				probe.config.gridDim[axis] = source.dims[axis];
			}
		}
	}
}
