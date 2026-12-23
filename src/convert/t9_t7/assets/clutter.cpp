#include <std_include.hpp>

#include "../include.hpp"
#include "clutter.hpp"
#include "xmodel.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::t9::converter::t7::clutter
{
	namespace
	{
		const auto points_per_patch = 2048u;

		class height_map
		{
		public:
			explicit height_map(const GfxWorldImageEntry& grid) : grid(grid)
			{
				if (grid.image)
				{
					const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(grid.image->name)));
					this->picture = zonetool::t9::load_image(loaded ? loaded : grid.image);
				}

				if (this->picture && this->picture->GetMetadata().format != DXGI_FORMAT_R16_UNORM)
				{
					this->picture.reset();
				}
			}

			explicit operator bool() const
			{
				return this->picture.has_value();
			}

			float get(const float u, const float v) const
			{
				const auto& image = *this->picture->GetImage(0, 0, 0);
				const auto x = std::clamp(u, 0.0f, 1.0f) * static_cast<float>(image.width - 1);
				const auto y = std::clamp(v, 0.0f, 1.0f) * static_cast<float>(image.height - 1);
				const auto left = std::min(static_cast<std::size_t>(x), image.width - 2);
				const auto top = std::min(static_cast<std::size_t>(y), image.height - 2);
				const auto read = [&](const std::size_t column, const std::size_t row)
				{
					return static_cast<float>(reinterpret_cast<const std::uint16_t*>(image.pixels + row * image.rowPitch)[column]);
				};

				const auto upper = std::lerp(read(left, top), read(left + 1, top), x - static_cast<float>(left));
				const auto lower = std::lerp(read(left, top + 1), read(left + 1, top + 1), x - static_cast<float>(left));
				return this->grid.heightMin + std::lerp(upper, lower, y - static_cast<float>(top)) / 65535.0f * this->grid.heightRange;
			}

		private:
			const GfxWorldImageEntry& grid;
			std::optional<DirectX::ScratchImage> picture;
		};

		const XModel* find_model(const XModel* model)
		{
			const auto* loaded = model ? static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name))) : nullptr;
			return loaded && loaded->numLods && !xmodel::read_surfaces(loaded, true).empty() ? loaded : nullptr;
		}

		const XModel* find_farthest_model(const GfxWorldModelInstance& group)
		{
			const auto* first = find_model(group.model1);
			const auto* second = find_model(group.model2);
			return !first || (second && second->lodThresholds[0] > first->lodThresholds[0]) ? second : first;
		}

		bool is_visible(const instance& plant, const std::optional<play_area>& area)
		{
			if (!area)
			{
				return true;
			}

			auto distance = 0.0f;
			for (auto axis = 0; axis < 2; axis++)
			{
				const auto offset = std::max({area->mins[axis] - plant.placement.origin[axis], plant.placement.origin[axis] - area->maxs[axis], 0.0f});
				distance += offset * offset;
			}

			return distance <= plant.model->lodThresholds[0] * plant.placement.scale * plant.placement.scale;
		}

		instance read_placed(const XModel* model, const GfxWorldClutterInstance& source)
		{
			instance plant{model};
			auto length = 0.0f;
			for (auto i = 0; i < 4; i++)
			{
				plant.placement.quat[i] = DirectX::PackedVector::XMConvertHalfToFloat(source.quat[i]);
				length += plant.placement.quat[i] * plant.placement.quat[i];
			}

			std::copy_n(source.origin, 3, plant.placement.origin);
			plant.placement.scale = length;
			return plant;
		}

		float get_random_angle(const std::uint32_t patch, const std::uint32_t point) // TODO: T9 turns the grown plants in a shader
		{
			auto value = patch * 0x9E3779B1u ^ point * 0x85EBCA77u;
			value = (value ^ (value >> 15)) * 0x2C1B3C6Du;
			value ^= value >> 13;
			return static_cast<float>(value & 0xFFFF) / 65536.0f * DirectX::XM_2PI;
		}

		instance make_grown(const XModel* model, const GfxWorldImageEntry& grid, const height_map& heights, const float u, const float v, const float angle)
		{
			instance plant{model};
			auto* origin = plant.placement.origin;
			origin[0] = grid.matrix[3][0] + (u - 0.5f) * grid.size[0];
			origin[1] = grid.matrix[3][1] - (v - 0.5f) * grid.size[1];
			origin[2] = grid.matrix[3][2] + heights.get(u, v);

			const auto step = grid.texelSize[0];
			const auto slope_x = (heights.get(u + step, v) - heights.get(u - step, v)) / (2.0f * step * grid.size[0]);
			const auto slope_y = (heights.get(u, v - step) - heights.get(u, v + step)) / (2.0f * step * grid.size[1]);
			const auto normal = DirectX::XMVector3Normalize(DirectX::XMVectorSet(-slope_x, -slope_y, 1.0f, 0.0f));
			const auto up = DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
			const auto tilt = DirectX::XMQuaternionNormalize(DirectX::XMVectorSetW(DirectX::XMVector3Cross(up, normal), 1.0f + DirectX::XMVectorGetZ(normal)));
			const auto turn = DirectX::XMQuaternionRotationNormal(up, angle);
			DirectX::XMStoreFloat4(reinterpret_cast<DirectX::XMFLOAT4*>(plant.placement.quat), DirectX::XMQuaternionMultiply(turn, tilt));
			plant.placement.scale = 1.0f;
			return plant;
		}

		std::vector<instance> grow(const GfxWorldModelData* data, const XModel* model, const GfxWorldImageEntry& grid)
		{
			std::vector<instance> plants;
			const auto* points = data->buffers[GFX_CLUTTER_BUFFER_POINTS];
			const auto* masks = data->buffers[GFX_CLUTTER_BUFFER_MASKS];
			const auto patch_count = grid.patchCount[0] * grid.patchCount[1];
			const auto words = points_per_patch / 32;
			const height_map heights(grid);
			if (!points || !masks || !heights || grid.firstPoint + points_per_patch > points->count || grid.firstMask + patch_count * words > masks->count)
			{
				ZONETOOL_WARNING("clutter: the grid of xmodel \"%s\" is not complete, its plants are missing", xhash_name(model->name).data());
				return plants;
			}

			const auto* point = reinterpret_cast<const float(*)[2]>(points->data) + grid.firstPoint;
			const auto* mask = reinterpret_cast<const std::uint32_t*>(masks->data) + grid.firstMask;
			for (auto patch = 0u; patch < patch_count; patch++)
			{
				for (auto i = 0u; i < points_per_patch; i++)
				{
					if (mask[patch * words + i / 32] >> (i % 32) & 1)
					{
						const auto u = (static_cast<float>(patch % grid.patchCount[0]) + point[i][0]) * grid.patchSize[0];
						const auto v = (static_cast<float>(patch / grid.patchCount[0]) + point[i][1]) * grid.patchSize[1];
						plants.emplace_back(make_grown(model, grid, heights, u, v, get_random_angle(patch, i)));
					}
				}
			}

			return plants;
		}
	}

	std::vector<instance> build(const GfxWorld* world, const std::optional<play_area>& area, const std::string& map_name)
	{
		std::vector<instance> plants;
		const auto* data = world->draw.modelData;
		if (!data)
		{
			return plants;
		}

		const auto* placed = data->buffers[GFX_CLUTTER_BUFFER_INSTANCES];
		auto hidden = 0u;
		const auto add = [&](const instance& plant)
		{
			if (is_visible(plant, area))
			{
				plants.emplace_back(plant);
			}
			else
			{
				hidden++;
			}
		};

		for (auto g = 0ull; g < data->instances.count; g++)
		{
			const auto& group = data->instances.values[g];
			const auto* model = find_farthest_model(group);
			if (!model)
			{
				ZONETOOL_WARNING("clutter \"%s\": group %llu has no loaded xmodel", map_name.data(), g);
				continue;
			}

			for (auto r = 0ull; r < group.ranges.count; r++)
			{
				const auto& range = group.ranges.values[r];
				if (range.gridIndex >= 0 && static_cast<std::uint64_t>(range.gridIndex) < data->images.count)
				{
					std::ranges::for_each(grow(data, model, data->images.values[range.gridIndex]), add);
					continue;
				}

				for (auto i = range.firstInstance; placed && i < std::min(range.firstInstance + range.instanceCount, placed->count); i++)
				{
					add(read_placed(model, reinterpret_cast<const GfxWorldClutterInstance*>(placed->data)[i]));
				}
			}
		}

		ZONETOOL_INFO("clutter \"%s\": %zu plants from %llu groups, %u are too far away to be seen", map_name.data(), plants.size(), data->instances.count, hidden);
		return plants;
	}
}
