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

				if (!grid.unitsPerTexel || (this->picture && this->picture->GetMetadata().format != DXGI_FORMAT_R16_UNORM))
				{
					this->picture.reset();
				}
			}

			explicit operator bool() const
			{
				return this->picture.has_value();
			}

			float get(const float x, const float y) const // the picture covers the whole terrain, its rows run north
			{
				const auto& image = *this->picture->GetImage(0, 0, 0);
				const auto units = static_cast<float>(this->grid.unitsPerTexel);
				const auto column = std::clamp((x - this->grid.matrix[3][0]) / units + static_cast<float>(image.width - 1) * 0.5f, 0.0f, static_cast<float>(image.width - 1));
				const auto row = std::clamp((y - this->grid.matrix[3][1]) / units + static_cast<float>(image.height - 1) * 0.5f, 0.0f, static_cast<float>(image.height - 1));
				const auto left = std::min(static_cast<std::size_t>(column), image.width - 2);
				const auto low = std::min(static_cast<std::size_t>(row), image.height - 2);
				const auto read = [&](const std::size_t texel_x, const std::size_t texel_y)
				{
					return static_cast<float>(reinterpret_cast<const std::uint16_t*>(image.pixels + texel_y * image.rowPitch)[texel_x]);
				};

				const auto south = std::lerp(read(left, low), read(left + 1, low), column - static_cast<float>(left));
				const auto north = std::lerp(read(left, low + 1), read(left + 1, low + 1), column - static_cast<float>(left));
				return this->grid.heightMin + std::lerp(south, north, row - static_cast<float>(low)) / 65535.0f * this->grid.heightRange;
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

			const auto distance = get_distance(*area, plant.placement.origin);
			return distance * distance <= plant.model->lodThresholds[0] * plant.placement.scale;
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

		class random_values // T9 ClutterPresetPack program (core_bootstrap)
		{
		public:
			random_values(const std::uint32_t column, const std::uint32_t row, const std::uint32_t point, const float patch_size)
			{
				const auto prime = 0x01000193u;
				auto hash = (0x811C9DC5u ^ column) * prime;
				hash = (hash ^ row) * prime;
				hash = (hash ^ point) * prime;
				this->state = hash ^ std::bit_cast<std::uint32_t>(patch_size);
			}

			float get(const std::uint16_t minimum, const std::uint16_t maximum)
			{
				this->state ^= this->state << 13;
				this->state ^= this->state >> 17;
				this->state ^= this->state << 5;
				return std::lerp(DirectX::PackedVector::XMConvertHalfToFloat(minimum), DirectX::PackedVector::XMConvertHalfToFloat(maximum),
					static_cast<float>(this->state) / 4294967296.0f);
			}

		private:
			std::uint32_t state;
		};

		DirectX::XMVECTOR get_turn(const GfxWorldClutterPreset& preset, random_values& random)
		{
			std::array<float, 3> angles{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto step = DirectX::PackedVector::XMConvertHalfToFloat(preset.anglesStep[axis]);
				const auto angle = random.get(preset.anglesMin[axis], preset.anglesMax[axis]);
				angles[axis] = step ? std::round(angle / step) * step : angle;
			}

			if (!(preset.flags & GFX_CLUTTER_PRESET_TURN))
			{
				return DirectX::XMQuaternionIdentity();
			}

			const auto roll = DirectX::XMQuaternionRotationNormal(DirectX::g_XMIdentityR0, angles[2]);
			const auto pitch = DirectX::XMQuaternionRotationNormal(DirectX::g_XMIdentityR1, angles[0]);
			const auto yaw = DirectX::XMQuaternionRotationNormal(DirectX::g_XMIdentityR2, angles[1]);
			return DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(roll, pitch), yaw);
		}

		instance make_grown(const XModel* model, const GfxWorldImageEntry& grid, const height_map& heights, const GfxWorldClutterPreset& preset, const float u, const float v, random_values& random)
		{
			instance plant{model};
			auto* origin = plant.placement.origin;
			origin[0] = grid.matrix[3][0] + (u - 0.5f) * grid.size[0];
			origin[1] = grid.matrix[3][1] - (v - 0.5f) * grid.size[1];
			plant.placement.scale = random.get(preset.scaleMin, preset.scaleMax);
			const auto turn = get_turn(preset, random);
			origin[2] = grid.matrix[3][2] + heights.get(origin[0], origin[1]) + random.get(preset.heightMin, preset.heightMax);
			auto* quat = reinterpret_cast<DirectX::XMFLOAT4*>(plant.placement.quat);
			if (!(preset.flags & GFX_CLUTTER_PRESET_ALIGN_UP))
			{
				DirectX::XMStoreFloat4(quat, turn);
				return plant;
			}

			const auto step = static_cast<float>(grid.unitsPerTexel);
			const auto slope_x = (heights.get(origin[0] + step, origin[1]) - heights.get(origin[0] - step, origin[1])) / (2.0f * step);
			const auto slope_y = (heights.get(origin[0], origin[1] + step) - heights.get(origin[0], origin[1] - step)) / (2.0f * step);
			const auto normal = DirectX::XMVector3Normalize(DirectX::XMVectorSet(-slope_x, -slope_y, 1.0f, 0.0f));
			const auto up = preset.flags & GFX_CLUTTER_PRESET_ALIGN_TURNED ? DirectX::XMVector3Rotate(DirectX::g_XMIdentityR2, turn) : DirectX::g_XMIdentityR2.v;
			const auto tilt = DirectX::XMQuaternionNormalize(DirectX::XMVectorSetW(DirectX::XMVector3Cross(up, normal), 1.0f + DirectX::XMVectorGetX(DirectX::XMVector3Dot(up, normal))));
			DirectX::XMStoreFloat4(quat, DirectX::XMQuaternionMultiply(turn, tilt));
			return plant;
		}

		std::vector<instance> grow(const GfxWorldModelData* data, const XModel* model, const GfxWorldImageEntry& grid)
		{
			std::vector<instance> plants;
			const auto* points = data->buffers[GFX_CLUTTER_BUFFER_POINTS];
			const auto* masks = data->buffers[GFX_CLUTTER_BUFFER_MASKS];
			const auto* presets = data->buffers[GFX_CLUTTER_BUFFER_PRESETS];
			const auto patch_count = grid.patchCount[0] * grid.patchCount[1];
			const auto words = points_per_patch / 32;
			const height_map heights(grid);
			if (!points || !masks || !presets || !heights || grid.preset >= presets->count || grid.firstPoint + points_per_patch > points->count || grid.firstMask + patch_count * words > masks->count)
			{
				ZONETOOL_WARNING("clutter: the grid of xmodel \"%s\" is not complete, its plants are missing", xhash_name(model->name).data());
				return plants;
			}

			const auto& preset = reinterpret_cast<const GfxWorldClutterPreset*>(presets->data)[grid.preset];
			if (preset.flags & GFX_CLUTTER_PRESET_ALIGN_FORWARD) // TODO: no map with it is known
			{
				ZONETOOL_WARNING("clutter: the plants of xmodel \"%s\" do not face down the slope", xhash_name(model->name).data());
			}

			const auto* point = reinterpret_cast<const float(*)[2]>(points->data) + grid.firstPoint;
			const auto* mask = reinterpret_cast<const std::uint32_t*>(masks->data) + grid.firstMask;
			for (auto patch = 0u; patch < patch_count; patch++)
			{
				for (auto i = 0u; i < points_per_patch; i++)
				{
					if (mask[patch * words + i / 32] >> (i % 32) & 1)
					{
						const auto column = patch % grid.patchCount[0];
						const auto row = patch / grid.patchCount[0];
						const auto u = (static_cast<float>(column) + point[i][0]) * grid.patchSize[0];
						const auto v = (static_cast<float>(row) + point[i][1]) * grid.patchSize[1];
						random_values random(column, row, i, grid.patchSize[0]);
						plants.emplace_back(make_grown(model, grid, heights, preset, u, v, random));
					}
				}
			}

			return plants;
		}
	}

	float get_distance(const play_area& area, const float* origin)
	{
		auto distance = 0.0f;
		for (auto axis = 0; axis < 2; axis++)
		{
			const auto offset = std::max({area.mins[axis] - origin[axis], origin[axis] - area.maxs[axis], 0.0f});
			distance += offset * offset;
		}

		return std::sqrt(distance);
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
