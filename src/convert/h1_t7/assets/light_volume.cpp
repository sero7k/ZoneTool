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

		axis_weights make_axis_weights() // the light around each axis, a fit over all directions leaves no light for the undersides
		{
			axis_weights weights{};
			for (auto side = 0u; side < weights.size(); side++)
			{
				auto sum = 0.0f;
				for (auto i = 0u; i < light_grid::basis_dir_count; i++)
				{
					const auto along = light_grid::basis_dirs[i][side / 2] * (side % 2 ? -1.0f : 1.0f);
					weights[side][i] = std::pow(std::max(along, 0.0f), 16.0f);
					sum += weights[side][i];
				}

				std::ranges::transform(weights[side], weights[side].begin(), [&](const float weight) { return weight / sum; });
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

		using column_hits = std::vector<std::pair<float, bool>>; // height, seen from below

		std::vector<column_hits> find_hits(const volume& source, const std::span<const geometry::triangle> world) // over and under the cells
		{
			std::vector<column_hits> columns(static_cast<std::size_t>(source.dims[0]) * source.dims[1]);
			for (const auto& [a, b, c] : world)
			{
				const auto area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]);
				if (std::abs(area) < 1e-3f)
				{
					continue;
				}

				std::array<std::int64_t, 2> first{}, last{};
				for (auto axis = 0; axis < 2; axis++)
				{
					const auto [low, high] = std::minmax({a[axis], b[axis], c[axis]});
					first[axis] = std::max<std::int64_t>(static_cast<std::int64_t>(std::ceil((low - source.bounds.min[axis]) / cell_size[axis])), 0);
					last[axis] = std::min<std::int64_t>(static_cast<std::int64_t>(std::floor((high - source.bounds.min[axis]) / cell_size[axis])), source.dims[axis] - 1);
				}

				for (auto row = first[1]; row <= last[1]; row++)
				{
					for (auto column = first[0]; column <= last[0]; column++)
					{
						const auto x = source.bounds.min[0] + static_cast<float>(column) * cell_size[0], y = source.bounds.min[1] + static_cast<float>(row) * cell_size[1];
						const auto to_b = ((x - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (y - a[1])) / area;
						const auto to_c = ((b[0] - a[0]) * (y - a[1]) - (x - a[0]) * (b[1] - a[1])) / area;
						if (to_b >= 0.0f && to_c >= 0.0f && to_b + to_c <= 1.0f)
						{
							columns[row * source.dims[0] + column].emplace_back(a[2] + to_b * (b[2] - a[2]) + to_c * (c[2] - a[2]), area < 0.0f); // front faces are clockwise
						}
					}
				}
			}

			for (auto& hits : columns)
			{
				std::ranges::sort(hits);
			}

			return columns;
		}

		std::size_t clear_buried_cells(volume& result, const std::span<const geometry::triangle> world) // under a floor, the light of MWR is wrong there
		{
			constexpr auto reach = 64.0f;
			const auto columns = find_hits(result, world);
			auto count = std::size_t{};
			for (auto i = std::size_t{}; i < result.cells.size(); i++)
			{
				const auto& hits = columns[i % columns.size()];
				const auto height = result.bounds.min[2] + static_cast<float>(i / columns.size()) * cell_size[2];
				const auto above = std::ranges::lower_bound(hits, height, {}, &column_hits::value_type::first);
				if (above != hits.end() && above->second && above->first - height < reach && get_sum(result.cells[i]) > 0.0f)
				{
					result.cells[i] = {};
					count++;
				}
			}

			return count;
		}

		float get_darkest(const volume& source) // closed rooms and containers are darker, their black would leak through the walls
		{
			constexpr auto share = 1.0f / 64.0f; // of the median
			std::vector<float> sums;
			for (const auto& cell : source.cells)
			{
				if (const auto sum = get_sum(cell); sum > 0.0f)
				{
					sums.push_back(sum);
				}
			}

			if (sums.empty())
			{
				return 0.0f;
			}

			const auto middle = sums.begin() + static_cast<std::ptrdiff_t>(sums.size() / 2);
			std::ranges::nth_element(sums, middle);
			return *middle * share;
		}

		std::size_t fill_empty_cells(volume& result) // from the lit cells around them, they are inside of walls
		{
			const auto& [width, height, depth] = result.dims;
			const std::array<std::size_t, 3> steps{1, width, static_cast<std::size_t>(width) * height};
			std::vector<bool> is_lit(result.cells.size());
			const auto darkest = get_darkest(result);
			std::ranges::transform(result.cells, is_lit.begin(), [darkest](const axis_light& light) { return get_sum(light) > darkest; });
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

		void add_surface_light(volume& result, const std::span<const baked_light::light_sample> samples) // BO3 has no lightmaps, the cells at a surface take its light
		{
			constexpr auto full_area = 128.0f; // of samples at a cell, the grid counts no more than they do
			struct sum
			{
				vec3 light;
				float weight;
			};

			std::vector<std::array<sum, 6>> sums(result.cells.size());
			for (const auto& sample : samples)
			{
				std::array<std::size_t, 3> first{};
				vec3 share{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto place = std::clamp((sample.position[axis] - result.bounds.min[axis]) / cell_size[axis], 0.0f, static_cast<float>(result.dims[axis] - 1));
					first[axis] = std::min<std::size_t>(static_cast<std::size_t>(place), result.dims[axis] - 2);
					share[axis] = place - static_cast<float>(first[axis]);
				}

				for (auto corner = 0u; corner < 8; corner++)
				{
					auto weight = sample.area;
					std::array<std::size_t, 3> cell{};
					for (auto axis = 0u; axis < 3; axis++)
					{
						const auto is_far = corner >> axis & 1;
						cell[axis] = first[axis] + is_far;
						weight *= is_far ? share[axis] : 1.0f - share[axis];
					}

					auto& sides = sums[(cell[2] * result.dims[1] + cell[1]) * result.dims[0] + cell[0]];
					for (auto axis = 0; axis < 3; axis++)
					{
						auto& side = sides[axis * 2 + (sample.normal[axis] < 0.0f)];
						const auto side_weight = weight * sample.normal[axis] * sample.normal[axis]; // as BO3 blends the axes
						side.weight += side_weight;
						for (auto channel = 0; channel < 3; channel++)
						{
							side.light[channel] += sample.light[channel] * side_weight / comworld::light_shape::bo3_light_scale;
						}
					}
				}
			}

			for (auto i = std::size_t{}; i < result.cells.size(); i++)
			{
				for (auto side = 0u; side < 6; side++)
				{
					const auto& [light, weight] = sums[i][side];
					for (auto channel = 0; channel < 3; channel++)
					{
						result.cells[i][side][channel] = (light[channel] + result.cells[i][side][channel] * full_area) / (weight + full_area);
					}
				}
			}

			ZONETOOL_INFO("light grid: %zu samples of the lightmaps", samples.size());
		}
	}

	std::optional<volume> read_grid(const GfxLightGrid& grid, const std::span<const geometry::triangle> triangles)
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

		const auto buried = clear_buried_cells(result, triangles);
		const auto empty = fill_empty_cells(result);
		ZONETOOL_INFO("light grid: %ux%ux%u cells, %zu colors, %zu cells without light or in closed rooms are filled, %zu of them under a floor", result.dims[0], result.dims[1], result.dims[2], palette.size(), empty, buried);
		return empty < result.cells.size() ? std::optional(std::move(result)) : std::nullopt;
	}

	std::optional<volume> read(const GfxWorld* world, const std::span<const geometry::triangle> triangles)
	{
		auto result = read_grid(world->lightGrid, triangles);
		if (result)
		{
			add_surface_light(*result, baked_light::read(world, result->bounds));
		}

		return result;
	}

	axis_light sample(const volume& source, const vec3& position)
	{
		std::array<std::size_t, 3> cell{};
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto place = std::round((position[axis] - source.bounds.min[axis]) / cell_size[axis]);
			cell[axis] = static_cast<std::size_t>(std::clamp(place, 0.0f, static_cast<float>(source.dims[axis] - 1)));
		}

		return source.cells[(cell[2] * source.dims[1] + cell[1]) * source.dims[0] + cell[0]];
	}

	void place(const volume& source, target::GfxReflectionProbe& probe)
	{
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto depth = static_cast<float>(source.dims[axis] * (axis == 2 ? 2 : 1));
			const auto first_cell = (probe.config.origin[axis] - probe.config.size_min[axis] - source.bounds.min[axis]) / cell_size[axis];
			const auto cell_count = (probe.config.size_min[axis] + probe.config.size_max[axis]) / cell_size[axis];
			probe.volumeCoordMul[axis] = cell_count / depth; // stock
			probe.volumeCoordAdd[axis] = (first_cell + 0.5f) / depth;
			probe.config.gridDim[axis] = static_cast<std::uint32_t>(std::ceil(cell_count)) + 1;
		}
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
			place(source, probes.configs[i]);
		}
	}
}
