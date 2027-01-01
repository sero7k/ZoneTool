#include <std_include.hpp>

#include "../include.hpp"
#include "clutter.hpp"
#include "model_physics.hpp"
#include "terrain.hpp"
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

		class ground_layers
		{
		public:
			ground_layers(const TerrainRegionList* regions, const TerrainGfx* terrain, const std::string& map_name)
			{
				if (!regions || !terrain || !terrain->tiles || !terrain->tileCount || !terrain->tiles[0].layers)
				{
					return;
				}

				const auto& layers = terrain->tiles[0];
				for (auto i = 0ull; i < layers.layerCount; i++)
				{
					this->has_grass.push_back(layers.layers[i].unknown3E == 3); // bits 25 and 26 in core_bootstrap 1878
				}

				if (!std::ranges::contains(this->has_grass, true))
				{
					return;
				}

				this->colors = terrain::read_layer_colors(terrain);
				this->tiles = terrain::build_tiles(regions, 1, map_name);
				for (const auto& tile : this->tiles)
				{
					for (auto x = get_cell(tile.mins[0]); x <= get_cell(tile.maxs[0]); x++)
					{
						for (auto y = get_cell(tile.mins[1]); y <= get_cell(tile.maxs[1]); y++)
						{
							this->cells[{x, y}].push_back(&tile);
						}
					}
				}
			}

			ground_layers(const ground_layers&) = delete;
			ground_layers& operator=(const ground_layers&) = delete;

			explicit operator bool() const
			{
				return !this->tiles.empty();
			}

			std::optional<std::uint8_t> find_grass(const float x, const float y) const
			{
				const auto cell = this->cells.find({get_cell(x), get_cell(y)});
				const terrain::tile* finest = nullptr;
				for (const auto* tile : cell != this->cells.end() ? cell->second : std::vector<const terrain::tile*>{})
				{
					if (x >= tile->mins[0] && x <= tile->maxs[0] && y >= tile->mins[1] && y <= tile->maxs[1] && (!finest || tile->cell_size < finest->cell_size))
					{
						finest = tile;
					}
				}

				if (!finest)
				{
					return {};
				}

				const auto column = std::min(static_cast<unsigned int>((x - finest->mins[0]) / finest->cell_size + 0.5f), finest->width - 1);
				const auto row = std::min(static_cast<unsigned int>((y - finest->mins[1]) / finest->cell_size + 0.5f), finest->height - 1);
				const auto layer = finest->layers[row * finest->width + column];
				return layer < this->has_grass.size() && this->has_grass[layer] ? std::optional(layer) : std::nullopt;
			}

			std::optional<std::array<float, 3>> get_color(const std::uint8_t layer) const
			{
				return this->colors[layer];
			}

		private:
			static int get_cell(const float value)
			{
				return static_cast<int>(std::floor(value / 1024.0f));
			}

			std::vector<bool> has_grass;
			std::vector<std::optional<std::array<float, 3>>> colors;
			std::vector<terrain::tile> tiles;
			std::map<std::pair<int, int>, std::vector<const terrain::tile*>> cells;
		};

		class terrain_grass // plants that T9 draws on the grass layers only
		{
		public:
			terrain_grass(const XModel* model, const ground_layers& ground) : ground(ground)
			{
				if (!ground)
				{
					return;
				}

				this->surfaces = xmodel::read_surfaces(model, false);
				std::ranges::move(xmodel::read_surfaces(model, true), std::back_inserter(this->surfaces));
				std::erase_if(this->surfaces, [](const xmodel::model_surface& surface) { return !material::is_terrain_grass(surface.material); });
				if (!this->surfaces.empty())
				{
					const auto& positions = this->surfaces.front().positions;
					const auto step = std::max<std::size_t>(positions.size() / 64, 1);
					for (auto i = 0u; i < positions.size(); i += static_cast<unsigned int>(step))
					{
						this->points.push_back(positions[i]);
					}
				}
			}

			bool grows(const instance& plant) // T9 drops single vertices, a static model has to stay whole
			{
				if (this->points.empty())
				{
					return true;
				}

				const auto quat = DirectX::XMQuaternionNormalize(DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(plant.placement.quat)));
				std::map<std::uint8_t, std::size_t> layers;
				auto count = 0u;
				for (const auto& point : this->points)
				{
					const auto offset = DirectX::XMVector3Rotate(DirectX::XMVectorSet(point[0], point[1], point[2], 0.0f), quat);
					const auto x = plant.placement.origin[0] + DirectX::XMVectorGetX(offset) * plant.placement.scale;
					const auto y = plant.placement.origin[1] + DirectX::XMVectorGetY(offset) * plant.placement.scale;
					if (const auto layer = this->ground.find_grass(x, y))
					{
						layers[*layer]++;
						count++;
					}
				}

				if (count * 2 < this->points.size())
				{
					return false;
				}

				for (const auto& [layer, found] : layers)
				{
					this->uses[layer] += found;
				}

				return true;
			}

			void set_ground_blends() const
			{
				std::array<float, 3> color{};
				auto total = 0.0f;
				for (const auto& [layer, count] : this->uses)
				{
					if (const auto ground_color = this->ground.get_color(layer))
					{
						total += static_cast<float>(count);
						std::ranges::transform(color, *ground_color, color.begin(), [&](const float sum, const float value) { return sum + value * static_cast<float>(count); });
					}
				}

				std::ranges::transform(color, color.begin(), [&](const float sum) { return sum / std::max(total, 1.0f); });
				for (const auto& surface : this->surfaces)
				{
					const auto height = material::read_ground_tint_height(surface.material);
					if (auto amounts = height && total > 0.0f ? read_picture_amounts(surface, *height) : std::vector<float>{}; !amounts.empty())
					{
						material::set_ground_blend(surface.material, {color, picture_size, std::move(amounts)});
					}
				}
			}

		private:
			static constexpr auto picture_size = 256u;

			static std::vector<float> read_picture_amounts(const xmodel::model_surface& surface, const std::array<float, 2>& height)
			{
				std::vector<float> sums(picture_size * picture_size);
				std::vector<unsigned int> counts(sums.size());
				const auto add = [&](const float u, const float v, const float z)
				{
					const auto x = static_cast<unsigned int>(static_cast<int>(std::floor(u))) % picture_size;
					const auto y = static_cast<unsigned int>(static_cast<int>(std::floor(v))) % picture_size;
					sums[y * picture_size + x] += std::clamp((z - height[0]) * height[1], 0.0f, 1.0f);
					counts[y * picture_size + x]++;
				};

				for (auto i = 0u; i + 2 < surface.indices.size(); i += 3)
				{
					std::array<std::array<float, 3>, 3> corners{};
					for (auto k = 0u; k < 3; k++)
					{
						const auto index = surface.indices[i + k];
						const auto& uv = surface.vertices[index].texCoord;
						corners[k] = {DirectX::PackedVector::XMConvertHalfToFloat(uv[0]) * picture_size, DirectX::PackedVector::XMConvertHalfToFloat(uv[1]) * picture_size,
							surface.positions[index][2]};
						add(corners[k][0], corners[k][1], corners[k][2]);
					}

					const auto& [a, b, c] = corners;
					const auto area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]);
					if (std::abs(area) < 0.01f)
					{
						continue;
					}

					for (auto y = std::floor(std::min({a[1], b[1], c[1]})) + 0.5f; y < std::max({a[1], b[1], c[1]}); y += 1.0f)
					{
						for (auto x = std::floor(std::min({a[0], b[0], c[0]})) + 0.5f; x < std::max({a[0], b[0], c[0]}); x += 1.0f)
						{
							const auto to_b = ((x - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (y - a[1])) / area;
							const auto to_c = ((b[0] - a[0]) * (y - a[1]) - (x - a[0]) * (b[1] - a[1])) / area;
							if (to_b >= 0.0f && to_c >= 0.0f && to_b + to_c <= 1.0f)
							{
								add(x, y, a[2] + to_b * (b[2] - a[2]) + to_c * (c[2] - a[2]));
							}
						}
					}
				}

				return fill_gaps(sums, counts);
			}

			static std::vector<float> fill_gaps(const std::vector<float>& sums, const std::vector<unsigned int>& counts) // texels outside the triangles take the nearest value
			{
				std::vector<float> amounts(sums.size());
				std::vector<bool> known(sums.size());
				std::vector<std::size_t> queue;
				for (auto i = 0u; i < sums.size(); i++)
				{
					if (counts[i])
					{
						amounts[i] = sums[i] / static_cast<float>(counts[i]);
						known[i] = true;
						queue.push_back(i);
					}
				}

				if (queue.empty())
				{
					return {};
				}

				for (auto next = 0u; next < queue.size(); next++)
				{
					const auto x = queue[next] % picture_size;
					const auto y = queue[next] / picture_size;
					const auto value = amounts[queue[next]];
					for (const auto neighbor : {y * picture_size + (x + 1) % picture_size, y * picture_size + (x + picture_size - 1) % picture_size,
						(y + 1) % picture_size * picture_size + x, (y + picture_size - 1) % picture_size * picture_size + x})
					{
						if (!known[neighbor])
						{
							amounts[neighbor] = value;
							known[neighbor] = true;
							queue.push_back(neighbor);
						}
					}
				}

				return amounts;
			}

			const ground_layers& ground;
			std::vector<xmodel::model_surface> surfaces;
			std::vector<std::array<float, 3>> points;
			std::map<std::uint8_t, std::size_t> uses;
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

			return is_in_range(plant.model, plant.placement.scale, get_distance(*area, plant.placement.origin));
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

		class random_values // T9 program 41ceaf9fed819302 (core_bootstrap)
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

		DirectX::XMVECTOR get_shortest_turn(const DirectX::FXMVECTOR from, const DirectX::FXMVECTOR to)
		{
			const auto cosine = DirectX::XMVectorGetX(DirectX::XMVector3Dot(from, to));
			if (cosine > 0.999f)
			{
				return DirectX::XMQuaternionIdentity();
			}

			if (cosine < -0.999f)
			{
				const auto x = DirectX::XMVectorGetX(from), y = DirectX::XMVectorGetY(from), z = DirectX::XMVectorGetZ(from);
				return DirectX::XMVector3Normalize(y * y + z * z < 0.001f ? DirectX::XMVectorSet(z, 0.0f, -x, 0.0f) : DirectX::XMVectorSet(0.0f, -z, y, 0.0f));
			}

			return DirectX::XMQuaternionNormalize(DirectX::XMVectorSetW(DirectX::XMVector3Cross(from, to), 1.0f + cosine));
		}

		DirectX::XMVECTOR align(const std::uint32_t flags, const DirectX::FXMVECTOR turn, const DirectX::FXMVECTOR normal)
		{
			const auto up = (flags & GFX_CLUTTER_PRESET_ALIGN_UP) != 0;
			const auto forward = (flags & GFX_CLUTTER_PRESET_ALIGN_FORWARD) != 0;
			const auto turned = (flags & GFX_CLUTTER_PRESET_ALIGN_TURNED) != 0;
			if (!up && !forward)
			{
				return turn;
			}

			const auto x = DirectX::XMVectorGetX(normal), y = DirectX::XMVectorGetY(normal), z = DirectX::XMVectorGetZ(normal);
			const auto slope = DirectX::XMVectorSet(z * x, z * y, -x * x - y * y, 0.0f);
			const auto down = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(slope)) < 0.001f ? DirectX::g_XMIdentityR0.v : DirectX::XMVector3Normalize(slope);
			if (up && forward)
			{
				const auto basis = DirectX::XMQuaternionRotationMatrix({down, DirectX::XMVector3Cross(normal, down), normal, DirectX::g_XMIdentityR3});
				return turned ? basis : DirectX::XMQuaternionMultiply(turn, basis);
			}

			const auto axis = up ? DirectX::g_XMIdentityR2.v : DirectX::g_XMIdentityR0.v;
			return DirectX::XMQuaternionMultiply(turn, get_shortest_turn(turned ? DirectX::XMVector3Rotate(axis, turn) : axis, up ? normal : down));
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
			const auto step = static_cast<float>(grid.unitsPerTexel);
			const auto slope_x = (heights.get(origin[0] + step, origin[1]) - heights.get(origin[0] - step, origin[1])) / (2.0f * step);
			const auto slope_y = (heights.get(origin[0], origin[1] + step) - heights.get(origin[0], origin[1] - step)) / (2.0f * step);
			const auto normal = DirectX::XMVector3Normalize(DirectX::XMVectorSet(-slope_x, -slope_y, 1.0f, 0.0f));
			DirectX::XMStoreFloat4(reinterpret_cast<DirectX::XMFLOAT4*>(plant.placement.quat), align(preset.flags, turn, normal));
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

		std::size_t count_vertices(const XModel* model)
		{
			const auto surfaces = xmodel::read_surfaces(model, false);
			return std::accumulate(surfaces.begin(), surfaces.end(), std::size_t{}, [](const std::size_t sum, const xmodel::model_surface& surface) { return sum + surface.vertices.size(); });
		}

		float get_extent(const std::span<const StaticModelPlacement> plants, const int axis)
		{
			const auto [low, high] = std::ranges::minmax(plants | std::views::transform([axis](const StaticModelPlacement& plant) { return plant.origin[axis]; }));
			return high - low;
		}

		void split(const std::span<StaticModelPlacement> plants, const std::uint32_t group_size, std::vector<std::vector<StaticModelPlacement>>& groups)
		{
			if (plants.size() <= group_size)
			{
				groups.emplace_back(plants.begin(), plants.end());
				return;
			}

			const auto axis = get_extent(plants, 0) >= get_extent(plants, 1) ? 0 : 1;
			const auto count = (plants.size() + group_size - 1) / group_size / 2 * group_size;
			std::ranges::nth_element(plants, plants.begin() + static_cast<std::ptrdiff_t>(count), {}, [axis](const StaticModelPlacement& plant) { return plant.origin[axis]; });
			split(plants.first(count), group_size, groups);
			split(plants.subspan(count), group_size, groups);
		}
	}

	bool is_in_range(const XModel* model, const float scale, const float distance)
	{
		return distance * distance <= model->lodThresholds[0] * scale;
	}

	float get_distance(const play_area& area, const float* origin)
	{
		if (!area.ground.empty())
		{
			const auto reach = 160.0f; // eyes, jumps and the 64 units between two points
			auto nearest = std::numeric_limits<float>::max();
			for (const auto& point : area.ground)
			{
				const auto x = point[0] - origin[0], y = point[1] - origin[1], z = point[2] - origin[2];
				nearest = std::min(nearest, x * x + y * y + z * z);
			}

			return std::max(std::sqrt(nearest) - reach, 0.0f);
		}

		auto distance = 0.0f;
		for (auto axis = 0; axis < 2; axis++)
		{
			const auto offset = std::max({area.mins[axis] - origin[axis], origin[axis] - area.maxs[axis], 0.0f});
			distance += offset * offset;
		}

		return std::sqrt(distance);
	}

	std::vector<instance> build(const GfxWorld* world, const TerrainRegionList* regions, const TerrainGfx* terrain, const std::optional<play_area>& area, const std::string& map_name)
	{
		std::vector<instance> plants;
		const auto* data = world->draw.modelData;
		if (!data)
		{
			return plants;
		}

		const auto* placed = data->buffers[GFX_CLUTTER_BUFFER_INSTANCES];
		const ground_layers ground(regions, terrain, map_name);
		auto hidden = 0u;
		auto off_grass = 0u;

		for (auto g = 0ull; g < data->instances.count; g++)
		{
			const auto& group = data->instances.values[g];
			const auto* model = find_farthest_model(group);
			if (!model)
			{
				ZONETOOL_WARNING("clutter \"%s\": group %llu has no loaded xmodel", map_name.data(), g);
				continue;
			}

			terrain_grass grass(model, ground);
			const auto add = [&](const instance& plant)
			{
				if (!is_visible(plant, area))
				{
					hidden++;
				}
				else if (!grass.grows(plant))
				{
					off_grass++;
				}
				else
				{
					plants.emplace_back(plant);
				}
			};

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

			grass.set_ground_blends();
		}

		ZONETOOL_INFO("clutter \"%s\": %zu plants from %llu groups, %u are too far away to be seen, %u grass plants stand on layers without grass", map_name.data(), plants.size(), data->instances.count, hidden, off_grass);
		return plants;
	}

	joined_plants join(const std::vector<instance>& plants, const std::size_t max_models)
	{
		if (plants.size() <= max_models)
		{
			return {plants};
		}

		std::map<const XModel*, std::size_t> indices;
		std::vector<std::pair<const XModel*, std::vector<StaticModelPlacement>>> models;
		for (const auto& plant : plants)
		{
			const auto [found, added] = indices.try_emplace(plant.model, models.size());
			if (added)
			{
				models.emplace_back(plant.model, std::vector<StaticModelPlacement>{});
			}

			models[found->second].second.push_back(plant.placement);
		}

		std::ranges::stable_sort(models, std::ranges::greater{}, [](const auto& entry) { return entry.second.size(); });
		const auto largest_group = 32u;
		auto group_size = 1u;
		auto joined = 0ull;
		auto count = plants.size();
		std::vector<bool> is_joined;
		while (count > max_models && group_size < largest_group)
		{
			group_size++;
			joined = 0;
			count = plants.size();
			is_joined.assign(models.size(), false);
			for (auto i = 0u; i < models.size() && count > max_models; i++)
			{
				const auto& [model, placements] = models[i];
				if (placements.size() > group_size && count_vertices(model) * group_size <= 0xFFFF && !model_physics::stops_bullets(model) && xmodel::find_attachments(model).empty())
				{
					is_joined[i] = true;
					joined += placements.size();
					count -= placements.size() - (placements.size() + group_size - 1) / group_size;
				}
			}
		}

		group_size++; // leaves room to split the widest groups
		struct wide_group
		{
			std::size_t model;
			std::size_t index;
			float extent;
		};

		joined_plants result{.group_size = group_size};
		std::vector<wide_group> wide;
		count = 0;
		for (auto i = 0u; i < models.size(); i++)
		{
			auto& [model, placements] = models[i];
			if (!is_joined[i])
			{
				std::ranges::transform(placements, std::back_inserter(result.single), [&](const StaticModelPlacement& placement) { return instance{model, placement}; });
				continue;
			}

			auto& groups = result.models.emplace_back(model).groups;
			split(placements, group_size, groups);
			count += groups.size();
			for (auto group = 0u; group < groups.size(); group++)
			{
				wide.push_back({result.models.size() - 1, group, std::max(get_extent(groups[group], 0), get_extent(groups[group], 1))});
			}
		}

		count += result.single.size();
		std::ranges::stable_sort(wide, std::ranges::greater{}, &wide_group::extent);
		auto widest = 0.0f;
		for (const auto& entry : wide)
		{
			auto& [model, groups] = result.models[entry.model];
			auto& group = groups[entry.index];
			if (count + group.size() > max_models + 1)
			{
				widest = entry.extent;
				break;
			}

			count += group.size() - 1;
			joined -= group.size();
			std::ranges::transform(group, std::back_inserter(result.single), [&](const StaticModelPlacement& placement) { return instance{model, placement}; });
			group.clear();
		}

		for (auto& model : result.models)
		{
			std::erase_if(model.groups, [](const auto& group) { return group.empty(); });
		}

		std::erase_if(result.models, [](const plant_groups& model) { return model.groups.empty(); });

		ZONETOOL_INFO("clutter: %llu of %zu plants share static models, %u neighbours in %g units each, %zu static models instead of %zu", joined, plants.size(), group_size, widest, count, plants.size());
		return result;
	}
}
