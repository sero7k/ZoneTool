#include <std_include.hpp>

#include "../include.hpp"
#include "modellight.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::iw8::converter::iw7::modellight
{
	namespace
	{
		using vec3 = std::array<float, 3>;
		using affine = std::array<std::array<float, 4>, 3>;

		const auto max_lattice_points = 200u; // the vertex data has byte indices

		vec3 transform_point(const affine& transform, const vec3& point)
		{
			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				result[i] = transform[i][0] * point[0] + transform[i][1] * point[1] + transform[i][2] * point[2] + transform[i][3];
			}

			return result;
		}

		affine multiply(const affine& a, const affine& b)
		{
			affine result{};
			for (auto i = 0; i < 3; i++)
			{
				for (auto j = 0; j < 4; j++)
				{
					result[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + (j == 3 ? a[i][3] : 0.0f);
				}
			}

			return result;
		}

		std::optional<affine> invert(const affine& value)
		{
			const auto minor = [&](const int row, const int column)
			{
				const auto& a = value[(row + 1) % 3];
				const auto& b = value[(row + 2) % 3];
				return a[(column + 1) % 3] * b[(column + 2) % 3] - a[(column + 2) % 3] * b[(column + 1) % 3];
			};

			const auto determinant = value[0][0] * minor(0, 0) + value[0][1] * minor(0, 1) + value[0][2] * minor(0, 2);
			if (std::abs(determinant) < 1e-20f)
			{
				return {};
			}

			affine result{};
			for (auto i = 0; i < 3; i++)
			{
				for (auto j = 0; j < 3; j++)
				{
					result[i][j] = minor(j, i) / determinant;
				}
			}

			for (auto& row : result)
			{
				row[3] = -(row[0] * value[0][3] + row[1] * value[1][3] + row[2] * value[2][3]);
			}

			return result;
		}

		affine get_model_transform(const zonetool::iw7::GfxPackedPlacement& placement)
		{
			affine result{};
			for (auto i = 0; i < 3; i++)
			{
				for (auto j = 0; j < 3; j++)
				{
					result[i][j] = placement.axis[j][i] * placement.scale;
				}

				result[i][3] = placement.origin[i];
			}

			return result;
		}

		void add_texel(const GfxLightGridVolumeAtlasDataTemp& atlas, const std::array<unsigned int, 3>& texel, const float weight, gfxworld::light_grid_probe& sum)
		{
			const auto& size = atlas.m_textures[0].desc;
			const auto* bases = reinterpret_cast<const DirectX::PackedVector::XMFLOAT3PK*>(atlas.m_textures[0].pixels);
			const auto* ratios = reinterpret_cast<const unsigned char*>(atlas.m_textures[1].pixels);

			DirectX::XMFLOAT3 color{};
			DirectX::XMStoreFloat3(&color, DirectX::PackedVector::XMLoadFloat3PK(&bases[(texel[2] * size.height + texel[1]) * size.width + texel[0]]));
			const vec3 base{color.x * weight, color.y * weight, color.z * weight};
			for (auto channel = 0u; channel < 3; channel++)
			{
				sum.coefficients[channel * 9] += base[channel];
			}

			const std::array<unsigned int, 8> coefficient_order{2, 6, 1, 3, 7, 5, 8, 4};
			for (auto i = 0u; i < 24; i++)
			{
				const auto tile = i / 4;
				const auto row = (texel[2] * 3 + tile / 2) * size.height + texel[1];
				const auto ratio = ratios[((row * 2 + tile % 2) * size.width + texel[0]) * 4 + i % 4] / 255.0f * 2.0f - 1.0f;
				const auto coefficient = coefficient_order[i / 3];
				const auto channel = i % 3;
				sum.coefficients[channel * 9 + coefficient] += ratio * base[channel] * std::sqrt(coefficient < 4 ? 3.0f : 5.0f);
			}
		}

		std::array<unsigned int, 3> limit_size(std::array<unsigned int, 3> size)
		{
			while (size[0] * size[1] * size[2] > max_lattice_points)
			{
				--*std::ranges::max_element(size);
			}

			return size;
		}

		std::optional<probe_lattice> make_lattice(const GfxWorld* asset, const unsigned int instance, const light_volume& volume)
		{
			probe_lattice lattice{limit_size(volume.size)};
			lattice.transform = multiply(volume.transform, get_model_transform(gfxworld::convert_placement(asset->smodels.smodelInstanceData[instance])));
			const auto inverse = invert(lattice.transform);
			if (!inverse)
			{
				return {};
			}

			const auto get_position = [&](const unsigned int axis, const unsigned int index)
			{
				return lattice.size[axis] > 1 ? static_cast<float>(index) / static_cast<float>(lattice.size[axis] - 1) : 0.5f;
			};

			for (auto z = 0u; z < lattice.size[2]; z++)
			{
				for (auto y = 0u; y < lattice.size[1]; y++)
				{
					for (auto x = 0u; x < lattice.size[0]; x++)
					{
						lattice.points.push_back(transform_point(*inverse, {get_position(0, x), get_position(1, y), get_position(2, z)}));
					}
				}
			}

			return lattice;
		}

		std::unordered_map<std::string, probe_lattice> make_lattices()
		{
			std::unordered_map<std::string, probe_lattice> result;
			db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
			{
				const auto* asset = static_cast<const GfxWorld*>(header);
				std::unordered_map<std::string, std::pair<unsigned int, unsigned int>> largest; // texel count and instance
				for (auto i = 0u; i < asset->smodels.collectionCount; i++)
				{
					const auto& collection = asset->smodels.collections[i];
					const auto* model = asset->smodels.models[collection.smodelIndex].model;
					if (!model || !xmodel::is_supported(model))
					{
						continue;
					}

					for (auto j = collection.firstInstance; j < collection.firstInstance + collection.instanceCount; j++)
					{
						const auto volume = find_volume(asset, j);
						const auto count = volume ? volume->size[0] * volume->size[1] * volume->size[2] : 0;
						if (count > 1)
						{
							auto& entry = largest[model->name];
							entry = std::max(entry, std::pair(count, j), [](const auto& a, const auto& b) { return a.first < b.first; });
						}
					}
				}

				for (const auto& [name, entry] : largest)
				{
					if (auto lattice = make_lattice(asset, entry.second, *find_volume(asset, entry.second)))
					{
						result.emplace(name, std::move(*lattice));
					}
				}
			});

			auto points = static_cast<std::size_t>(0);
			for (const auto& lattice : result | std::views::values)
			{
				points += lattice.points.size();
			}

			ZONETOOL_INFO("%zu static models have light for each vertex, %zu probe positions", result.size(), points);
			return result;
		}
	}

	unsigned int probe_lattice::get_axis_count() const
	{
		return static_cast<unsigned int>(std::ranges::count_if(this->size, [](const unsigned int count) { return count > 1; }));
	}

	zonetool::iw7::SHProbeSimplexData1 probe_lattice::get_weights(const std::array<float, 3>& position) const
	{
		const auto local = transform_point(this->transform, position);
		const std::array<unsigned int, 3> stride{1, this->size[0], this->size[0] * this->size[1]};
		std::array<std::pair<float, unsigned int>, 3> steps{}; // fraction and stride of each axis
		auto index = 0u;
		for (auto i = 0u; i < 3; i++)
		{
			if (this->size[i] < 2)
			{
				continue;
			}

			const auto value = std::clamp(local[i], 0.0f, 1.0f) * static_cast<float>(this->size[i] - 1);
			const auto cell = std::min(static_cast<unsigned int>(value), this->size[i] - 2);
			index += cell * stride[i];
			steps[i] = {value - static_cast<float>(cell), stride[i]};
		}

		std::ranges::sort(steps, std::greater{}, &std::pair<float, unsigned int>::first); // the tetrahedron of the cell that holds the point
		const std::array<float, 4> weights{1.0f - steps[0].first, steps[0].first - steps[1].first, steps[1].first - steps[2].first, steps[2].first};
		zonetool::iw7::SHProbeSimplexData1 result{};
		auto remaining = 255;
		auto largest = 0u;
		for (auto i = 0u; i < 4; i++)
		{
			index += i ? steps[i - 1].second : 0;
			result.probeIndices[i] = static_cast<unsigned char>(index + 1); // probe 0 is the average
			result.probeWeights[i] = static_cast<unsigned char>(weights[i] * 255.0f);
			remaining -= result.probeWeights[i];
			largest = weights[i] > weights[largest] ? i : largest;
		}

		result.probeWeights[largest] = static_cast<unsigned char>(result.probeWeights[largest] + remaining);
		return result;
	}

	std::optional<light_volume> find_volume(const GfxWorld* asset, const unsigned int instance)
	{
		if (!asset->smodels.modelStaticIndirection)
		{
			return {};
		}

		const auto& indirection = asset->smodels.modelStaticIndirection[instance];
		if (indirection.worldTransient >= asset->draw.transientZoneCount || !asset->draw.transientZones[indirection.worldTransient])
		{
			return {};
		}

		const auto* atlas = asset->draw.transientZones[indirection.worldTransient]->gpuLightGrid.tempLightGridVolumeData;
		if (!atlas || indirection.lightingInstanceIndirection >= atlas->m_numVolumes || !atlas->m_textures[0].pixels || !atlas->m_textures[1].pixels || !atlas->m_transformParams)
		{
			return {};
		}

		const auto& base = atlas->m_textures[0].desc;
		const auto& ratio = atlas->m_textures[1].desc;
		const auto texel_bytes = base.width * base.height * base.depth * 4u;
		if (base.format != GFX_PF_R11G11B10F || base.totalSize < texel_bytes || ratio.format != GFX_PF_R8G8B8A8 || ratio.totalSize < texel_bytes * 6
			|| ratio.width != base.width * 2 || ratio.height != base.height * 3 || ratio.depth != base.depth)
		{
			return {};
		}

		const auto& packing = atlas->m_packingParams[indirection.lightingInstanceIndirection];
		const std::array<unsigned int, 3> atlas_size{base.width, base.height, base.depth};
		light_volume volume{atlas};
		for (auto axis = 0; axis < 3; axis++)
		{
			volume.size[axis] = packing.m_volumeSize[axis];
			volume.first[axis] = static_cast<unsigned int>(packing.m_uvBias[axis] * atlas_size[axis]);
			if (!volume.size[axis] || volume.first[axis] + volume.size[axis] > atlas_size[axis])
			{
				return {};
			}
		}

		std::memcpy(&volume.transform, atlas->m_transformParams[indirection.lightingInstanceIndirection].m_volumeTransform, sizeof(volume.transform));
		return volume;
	}

	void read_average(const GfxWorld* asset, const light_volume& volume, gfxworld::light_grid_probe& probe)
	{
		probe.coefficients = {};
		const auto weight = asset->draw.bakedLightScale / static_cast<float>(volume.size[0] * volume.size[1] * volume.size[2]);
		for (auto z = 0u; z < volume.size[2]; z++)
		{
			for (auto y = 0u; y < volume.size[1]; y++)
			{
				for (auto x = 0u; x < volume.size[0]; x++)
				{
					add_texel(*volume.atlas, {volume.first[0] + x, volume.first[1] + y, volume.first[2] + z}, weight, probe);
				}
			}
		}
	}

	void read_point(const GfxWorld* asset, const light_volume& volume, const std::array<float, 3>& position, gfxworld::light_grid_probe& probe)
	{
		probe.coefficients = {};
		const auto local = transform_point(volume.transform, position);
		std::array<unsigned int, 3> cell{};
		std::array<float, 3> fraction{};
		for (auto i = 0; i < 3; i++)
		{
			const auto value = std::clamp(local[i], 0.0f, 1.0f) * static_cast<float>(volume.size[i] - 1);
			cell[i] = static_cast<unsigned int>(value);
			fraction[i] = value - static_cast<float>(cell[i]);
		}

		for (auto corner = 0u; corner < 8; corner++)
		{
			auto weight = asset->draw.bakedLightScale;
			std::array<unsigned int, 3> texel{};
			for (auto i = 0u; i < 3; i++)
			{
				const auto upper = corner >> i & 1;
				weight *= upper ? fraction[i] : 1.0f - fraction[i];
				texel[i] = volume.first[i] + std::min(cell[i] + upper, volume.size[i] - 1);
			}

			if (weight > 0.0f)
			{
				add_texel(*volume.atlas, texel, weight, probe);
			}
		}
	}

	const probe_lattice* find_lattice(const XModel* model)
	{
		static const auto lattices = make_lattices();
		const auto entry = lattices.find(model->name);
		return entry != lattices.end() ? &entry->second : nullptr;
	}
}
