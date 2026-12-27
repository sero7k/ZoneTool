#include <std_include.hpp>

#include "../../include.hpp"
#include "light_probes.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		bool is_inside(const vector3& position, const GfxVoxelTreeHeader& header)
		{
			return position.x >= header.boundMin[0] && position.y >= header.boundMin[1] && position.z >= header.boundMin[2]
				&& position.x < header.boundMax[0] && position.y < header.boundMax[1] && position.z < header.boundMax[2];
		}

		std::optional<std::uint32_t> find_child(const GfxVoxelInternalNode& node, const std::array<std::uint32_t, 3>& offset, const int shift)
		{
			const auto x = (offset[0] >> shift) & 3;
			const auto y = (offset[1] >> shift) & 3;
			const auto z = (offset[2] >> shift) & 3;
			const auto half = z >> 1;
			const auto bit = (z & 1) * 16 + y * 4 + x;
			const auto mask = static_cast<std::uint32_t>(node.childNodeMask[half]);
			if (!(mask & (1u << bit)))
			{
				return {};
			}

			return static_cast<std::uint32_t>(node.firstNodeIndex[half] + std::popcount(mask & ((1u << bit) - 1)));
		}

		float get_reach(const std::uint8_t* samples, const float u, const float v) // 5 samples on each triangle side
		{
			const auto column = std::floor(u);
			const auto row = std::floor(v);
			const auto x = u - column;
			const auto y = v - row;
			const auto index = static_cast<int>(row * (11.0f - row) * 0.5f + column + 0.5f);
			const auto next_row = index - static_cast<int>(row) + 5;
			const auto sample = [&](const int i)
			{
				return i < 16 ? static_cast<float>(samples[i]) / 255.0f : 0.0f;
			};

			return x + y > 1.0f
				? (1.0f - y) * sample(next_row) + (1.0f - x) * sample(index + 1) + (x + y - 1.0f) * sample(next_row + 1)
				: x * sample(index + 1) + y * sample(next_row) + (1.0f - x - y) * sample(index);
		}
	}

	probe_values unpack_probe(const GfxSHProbeData& probe)
	{
		probe_values values{};
		for (auto i = 0u; i < values.size(); i++)
		{
			values[i] = half_float::half_to_float(probe.coeffs[i]);
		}

		return values;
	}

	GfxSHProbeData pack_probe(const probe_values& values)
	{
		GfxSHProbeData probe{};
		for (auto i = 0u; i < values.size(); i++)
		{
			probe.coeffs[i] = half_float::float_to_half(values[i]);
		}

		return probe;
	}

	light_probes::light_probes(const GfxWorld* world)
		: data_(world->lightGrid.probeData)
	{
		if (world->voxelTree && this->data_.zones && this->data_.voxelStartTetrahedron && this->data_.tetrahedronNeighbors)
		{
			this->trees_ = {world->voxelTree, std::min<std::size_t>(world->voxelTreeCount, this->data_.zoneCount)};
		}
	}

	std::optional<probe_values> light_probes::interpolate(const vector3& position) const
	{
		for (auto i = 0u; i < this->trees_.size(); i++)
		{
			std::array<float, 4> weights{};
			const auto start = this->find_start(this->trees_[i], this->data_.zones[i], position);
			const auto tetrahedron = this->find_tetrahedron(start, position, weights);
			if (!tetrahedron)
			{
				continue;
			}

			std::ranges::transform(weights, weights.begin(), [](const float weight) { return std::clamp(weight, 0.001f, 0.999f); });
			const auto visibility = this->get_visibility(*tetrahedron, weights);

			probe_values values{};
			auto total = 0.0f;
			for (auto corner = 0u; corner < 4; corner++)
			{
				const auto weight = weights[corner] * visibility[corner];
				const auto& probe = this->data_.probes[this->data_.tetrahedrons[*tetrahedron].indexFlags[corner] & 0x7FFFFFFF];
				const auto corner_values = unpack_probe(probe);
				for (auto k = 0u; k < values.size(); k++)
				{
					values[k] += corner_values[k] * weight;
				}

				total += weight;
			}

			std::ranges::transform(values, values.begin(), [&](const float value) { return total > 0.0f ? value / total : value; });
			return values;
		}

		return {};
	}

	probe_values light_probes::get_fallback() const
	{
		return this->trees_.empty() ? probe_values{} : unpack_probe(this->data_.zones[0].fallbackProbeData);
	}

	probe_values light_probes::evaluate(const vector3& position) const
	{
		const auto values = this->interpolate(position);
		return values ? *values : this->get_fallback();
	}

	std::uint32_t light_probes::find_start(const GfxVoxelTree& tree, const GfxGpuLightGridZone& zone, const vector3& position) const // cs 523c6235
	{
		const auto& header = *tree.voxelTreeHeader;
		if (!is_inside(position, header))
		{
			return zone.firstTetrahedron;
		}

		const std::array<std::uint32_t, 3> offset{static_cast<std::uint32_t>(position.x - header.boundMin[0]),
			static_cast<std::uint32_t>(position.y - header.boundMin[1]), static_cast<std::uint32_t>(position.z - header.boundMin[2])};
		const auto column = (offset[1] >> header.nodeCoordBitShift[0]) * header.rootNodeDimension[0] + (offset[0] >> header.nodeCoordBitShift[0]);
		const auto& root = tree.voxelTopDownViewNodeArray[column];
		const auto z = static_cast<int>(offset[2] >> header.nodeCoordBitShift[0]);
		if (z < root.zMin || z > root.zMax)
		{
			return this->data_.voxelStartTetrahedron[zone.firstVoxelTetrahedronIndex].index;
		}

		auto node = static_cast<std::uint32_t>(root.firstNodeIndex + z - root.zMin);
		for (const auto shift : {header.nodeCoordBitShift[1], header.nodeCoordBitShift[2]})
		{
			const auto child = node & 0x80000000 ? std::nullopt : find_child(tree.voxelInternalNodeArray[node], offset, shift);
			if (!child)
			{
				break;
			}

			node = *child;
		}

		const auto voxel = zone.firstVoxelTetrahedronIndex + (node & 0x7FFFFFFF);
		return voxel < this->data_.voxelStartTetrahedronCount ? this->data_.voxelStartTetrahedron[voxel].index : zone.firstTetrahedron;
	}

	std::optional<std::uint32_t> light_probes::find_tetrahedron(const std::uint32_t start, const vector3& position, std::array<float, 4>& weights) const
	{
		auto previous = 0xFFFFFFFFu;
		auto current = start;
		for (auto step = 0u; step <= 50; step++)
		{
			if (current >= this->data_.tetrahedronCount)
			{
				return {};
			}

			weights = this->get_corner_weights(current, position);
			const auto lowest = std::ranges::min_element(weights);
			if (*lowest >= -0.001f && *std::ranges::max_element(weights) < 1.0001f)
			{
				return current;
			}

			const auto next = this->data_.tetrahedronNeighbors[current].neighbors[lowest - weights.begin()];
			if (previous != 0xFFFFFFFF && previous == next)
			{
				return current;
			}

			previous = current;
			current = next;
		}

		return {};
	}

	std::array<float, 4> light_probes::get_corner_weights(const std::uint32_t tetrahedron, const vector3& position) const
	{
		std::array<vector3, 4> corners;
		for (auto i = 0u; i < corners.size(); i++)
		{
			corners[i] = to_vector(this->data_.probePositions[this->data_.tetrahedrons[tetrahedron].indexFlags[i] & 0x7FFFFFFF].origin);
		}

		const auto a = corners[0] - corners[3];
		const auto b = corners[1] - corners[3];
		const auto c = corners[2] - corners[3];
		const auto offset = position - corners[3];
		const auto scale = 1.0f / dot(a, cross(b, c));
		const auto x = dot(offset, cross(b, c)) * scale;
		const auto y = dot(offset, cross(c, a)) * scale;
		const auto z = dot(offset, cross(a, b)) * scale;
		return {x, y, z, 1.0f - x - y - z};
	}

	std::array<float, 4> light_probes::get_visibility(const std::uint32_t tetrahedron, const std::array<float, 4>& weights) const
	{
		const std::array<std::array<std::uint32_t, 2>, 4> axes{{{3, 1}, {0, 3}, {0, 1}, {0, 1}}};
		std::array<float, 4> visibility{1.0f, 1.0f, 1.0f, 1.0f};
		for (auto corner = 0u; tetrahedron < this->data_.tetrahedronCountVisible && corner < visibility.size(); corner++)
		{
			if (this->data_.tetrahedrons[tetrahedron].indexFlags[corner] & 0x80000000)
			{
				const auto* samples = reinterpret_cast<const std::uint8_t*>(&this->data_.tetrahedronVisibility[tetrahedron].visibility[corner * 4]);
				const auto scale = 4.0f / (1.0f - weights[corner]);
				const auto reach = get_reach(samples, weights[axes[corner][0]] * scale, weights[axes[corner][1]] * scale);
				visibility[corner] = std::clamp((weights[corner] - 1.0f + reach) * 20.0f + 1.0f, 0.0f, 1.0f);
			}
		}

		return visibility[0] + visibility[1] + visibility[2] + visibility[3] == 0.0f ? std::array{0.25f, 0.25f, 0.25f, 0.25f} : visibility;
	}
}
