#pragma once

namespace zonetool::t9::converter::t7::eye_light
{
	using vec3 = std::array<float, 3>;
	using matrix = std::array<vec3, 3>;

	inline float dot(const vec3& a, const vec3& b)
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	inline vec3 rotate(const matrix& axes, const vec3& value)
	{
		return {dot(axes[0], value), dot(axes[1], value), dot(axes[2], value)};
	}

	inline matrix get_axes(const float* angles) // forward, left, up
	{
		constexpr auto radians = std::numbers::pi_v<float> / 180.0f;
		const auto sp = std::sin(angles[0] * radians);
		const auto cp = std::cos(angles[0] * radians);
		const auto sy = std::sin(angles[1] * radians);
		const auto cy = std::cos(angles[1] * radians);
		const auto sr = std::sin(angles[2] * radians);
		const auto cr = std::cos(angles[2] * radians);
		return {{{cp * cy, cp * sy, -sp}, {sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp}, {cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp}}};
	}

	inline float get_light(const std::array<float, 4>& sh, const vec3& direction) // 0x7FF6E0994AE0
	{
		if (sh[0] <= 0.0f)
		{
			return 0.0f;
		}

		const vec3 slope{sh[3] * 0.5f, sh[1] * 0.5f, sh[2] * 0.5f};
		const auto length = std::sqrt(dot(slope, slope));
		const auto ratio = length / sh[0];
		const auto flat = (1.0f - ratio) / (1.0f + ratio);
		const auto power = 1.0f + 2.0f * ratio;
		const auto facing = length > 0.0f ? std::clamp(0.5f * (1.0f + dot(slope, direction) / length), 0.0f, 1.0f) : 0.5f;
		return sh[0] * (std::pow(facing, power) * (1.0f - flat) * (power + 1.0f) + flat);
	}

	class grid_set // the light at the eye that T9 meters (0x7FF6E09135A0)
	{
	public:
		explicit grid_set(const LightingGridSet& set)
		{
			for (auto i = 0u; set.grids && i < set.gridCount; i++)
			{
				const auto& source = set.grids[i];
				if (!source.points || !source.sizeX || !source.sizeY || !source.sizeZ || source.exposureScale <= 0.0f)
				{
					continue;
				}

				auto& grid = this->grids.emplace_back(grid_data{&source, get_axes(source.angles), {}});
				for (auto c = 0u; source.cells && c < source.cellCount; c++)
				{
					grid.cell_axes.push_back(get_axes(source.cells[c].angles));
				}
			}
		}

		bool empty() const
		{
			return this->grids.empty();
		}

		std::vector<float> read(const vec3& point, const std::span<const vec3> directions, const std::span<const float> outside) const // outside: where no grid counts
		{
			std::array<std::vector<float>, 2> light{std::vector<float>(directions.size()), std::vector<float>(directions.size())};
			std::array<float, 2> weights{};
			for (const auto& grid : this->grids)
			{
				const vec3 offset{point[0] - grid.source->origin[0], point[1] - grid.source->origin[1], point[2] - grid.source->origin[2]};
				if (dot(offset, offset) > grid.source->radiusSquared)
				{
					continue;
				}

				const auto local = rotate(grid.axes, offset);
				const auto weight = get_weight(grid, local, point);
				if (weight <= 0.0f)
				{
					continue;
				}

				const auto sh = sample(*grid.source, local);
				for (auto i = 0u; i < directions.size(); i++)
				{
					light[grid.source->isOverride][i] += weight * grid.source->exposureScale * get_light(sh, rotate(grid.axes, directions[i]));
				}

				weights[grid.source->isOverride] += weight;
			}

			const auto rest = 1.0f - std::min(weights[1], 1.0f);
			const auto total = weights[1] + rest * weights[0];
			for (auto i = 0u; i < directions.size(); i++)
			{
				const auto sum = light[1][i] + rest * light[0][i];
				light[1][i] = total < 1.0f ? sum + (1.0f - total) * outside[i] : sum / total;
			}

			return light[1];
		}

	private:
		struct grid_data
		{
			const LightingGrid* source;
			matrix axes;
			std::vector<matrix> cell_axes;
		};

		std::vector<grid_data> grids;

		static float get_cell_weight(const LightingGridCell& cell, const vec3& local)
		{
			auto weight = 1.0f;
			for (auto i = 0u; cell.planes && i < cell.planeCount; i++)
			{
				const auto* plane = cell.planes[i];
				weight *= std::clamp(plane[0] * local[0] + plane[1] * local[1] + plane[2] * local[2] + plane[3], 0.0f, 1.0f);
			}

			for (auto axis = 0; !cell.planeCount && axis < 3; axis++)
			{
				const auto over = std::clamp((local[axis] - cell.halfSize[axis]) / std::max(cell.blendMaxs[axis], 1e-6f), 0.0f, 1.0f);
				const auto under = std::clamp((-local[axis] - cell.halfSize[axis]) / std::max(cell.blendMins[axis], 1e-6f), 0.0f, 1.0f);
				weight *= std::clamp(1.0f - over - under, 0.0f, 1.0f);
			}

			return weight;
		}

		static float get_weight(const grid_data& grid, const vec3& local, const vec3& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (std::abs(local[axis]) > grid.source->halfSize[axis])
				{
					return 0.0f;
				}
			}

			std::array<float, 2> weights{};
			for (auto i = 0u; i < grid.cell_axes.size(); i++)
			{
				const auto& cell = grid.source->cells[i];
				const auto weight = get_cell_weight(cell, rotate(grid.cell_axes[i], {point[0] - cell.origin[0], point[1] - cell.origin[1], point[2] - cell.origin[2]}));
				weights[cell.isNegative] = std::max(weights[cell.isNegative], weight);
			}

			return weights[0] * (1.0f - weights[1]);
		}

		static std::array<float, 4> sample(const LightingGrid& grid, const vec3& local)
		{
			const std::array<unsigned int, 3> size{grid.sizeX, grid.sizeY, grid.sizeZ};
			std::array<unsigned int, 3> base{};
			vec3 fraction{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto position = std::clamp((local[axis] / grid.halfSize[axis] + 1.0f) * 0.5f, 0.0f, 1.0f) * static_cast<float>(size[axis] - 1);
				base[axis] = static_cast<unsigned int>(position);
				fraction[axis] = position - static_cast<float>(base[axis]);
			}

			std::array<float, 4> result{};
			for (auto corner = 0u; corner < 8; corner++)
			{
				std::array<std::size_t, 3> index{};
				auto weight = 1.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto upper = (corner >> axis) & 1;
					index[axis] = std::min(base[axis] + upper, size[axis] - 1);
					weight *= upper ? fraction[axis] : 1.0f - fraction[axis];
				}

				const auto& point = grid.points[(index[2] * size[1] + index[1]) * size[0] + index[0]];
				for (auto k = 0; k < 4; k++)
				{
					result[k] += half_float::half_to_float(point.sh[k]) * weight;
				}
			}

			return result;
		}
	};
}
