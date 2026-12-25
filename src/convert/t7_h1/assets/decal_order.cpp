#include <std_include.hpp>
#include "decal_order.hpp"

#include "material.hpp"

#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::decal_order
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr std::array<std::uint8_t, 10> keys
		{
			target::MTL_SORTKEY_DECAL_BOTTOM_1, target::MTL_SORTKEY_DECAL_BOTTOM_2, target::MTL_SORTKEY_DECAL_BOTTOM_3, target::MTL_SORTKEY_DECAL_STATIC,
			target::MTL_SORTKEY_DECAL_MID_1, target::MTL_SORTKEY_DECAL_MID_2, target::MTL_SORTKEY_DECAL_MID_3,
			target::MTL_SORTKEY_DECAL_TOP_1, target::MTL_SORTKEY_DECAL_TOP_2, target::MTL_SORTKEY_DECAL_TOP_3,
		};

		using decal_layer = std::pair<const Material*, std::uint8_t>;
		using cell = std::pair<std::uint64_t, std::uint32_t>; // place, index of the layer

		struct vector3
		{
			float x, y, z;
		};

		std::unordered_map<const Material*, bool> decals;
		std::vector<decal_layer> layers; // of each world surface and of each model material, in draw order
		std::map<decal_layer, std::uint32_t> indices; // of the models
		std::map<std::size_t, std::uint32_t> surface_indices;
		std::vector<bool> overlaps; // first layer * count + second layer
		std::map<std::uint8_t, int, std::greater<>> ranks; // BO3 draws the highest layer first (0x141CA0442)
		std::vector<int> layer_keys;
		std::unordered_map<std::string, int> named_keys;

		bool is_decal(const Material* material)
		{
			const auto [entry, inserted] = decals.try_emplace(material, false);
			if (inserted)
			{
				entry->second = material && material::is_decal(material);
			}

			return entry->second;
		}

		decal_layer get_model_layer(const Material* material)
		{
			return {material, material->info.layerSortDecal};
		}

		vector3 subtract(const vector3& a, const vector3& b)
		{
			return {a.x - b.x, a.y - b.y, a.z - b.z};
		}

		vector3 cross(const vector3& a, const vector3& b)
		{
			return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
		}

		std::uint64_t get_place(const std::array<float, 3>& point, const std::uint64_t axis, const bool positive, const float size, const bool shifted)
		{
			std::uint64_t place = axis << 2 | (positive ? 2 : 0) | (shifted ? 1 : 0);
			for (auto i = 0u; i < point.size(); i++)
			{
				const auto value = i == axis ? point[i] / (size * 0.25f) + (shifted ? 0.5f : 0.0f) : point[i] / size;
				place = place << 20 | (static_cast<std::uint64_t>(static_cast<std::int64_t>(std::floor(value))) & 0xFFFFF);
			}

			return place;
		}

		void add_cells(const std::span<const float> triangles, const float size, const std::uint32_t layer, std::vector<cell>& cells)
		{
			constexpr auto golden_ratio = 0.618034f;
			const auto first = cells.size();
			for (std::size_t i = 0; i + 9 <= triangles.size(); i += 9)
			{
				std::array<vector3, 3> points;
				std::memcpy(points.data(), &triangles[i], sizeof(points));
				const auto normal = cross(subtract(points[1], points[0]), subtract(points[2], points[0]));
				const std::array<float, 3> direction{normal.x, normal.y, normal.z};
				const auto axis = std::ranges::max_element(direction, {}, [](const float value) { return std::fabs(value); }) - direction.begin();
				const auto area = std::hypot(normal.x, normal.y, normal.z) * 0.5f;
				const auto count = static_cast<int>(std::min(area * 2.0f / (size * size), 4096.0f)) + 1;
				for (auto sample = 0; sample < count; sample++)
				{
					const auto along = std::sqrt((static_cast<float>(sample) + 0.5f) / static_cast<float>(count));
					const auto across = std::fmod(static_cast<float>(sample) * golden_ratio + 0.5f, 1.0f);
					const std::array weights{1.0f - along, along * (1.0f - across), along * across};
					std::array<float, 3> point{};
					for (auto corner = 0; corner < 3; corner++)
					{
						for (auto k = 0; k < 3; k++)
						{
							point[k] += triangles[i + corner * 3 + k] * weights[corner];
						}
					}

					for (const auto shifted : {false, true})
					{
						cells.emplace_back(get_place(point, axis, direction[axis] > 0.0f, size, shifted), layer);
					}
				}
			}

			std::sort(cells.begin() + first, cells.end());
			cells.erase(std::unique(cells.begin() + first, cells.end()), cells.end());
		}

		void find_overlaps(std::vector<cell>& cells)
		{
			std::ranges::sort(cells);
			for (auto begin = cells.begin(); begin != cells.end();)
			{
				const auto end = std::find_if(begin, cells.end(), [&](const cell& other) { return other.first != begin->first; });
				for (auto lower = begin; lower != end; ++lower)
				{
					for (auto upper = std::next(lower); upper != end; ++upper)
					{
						if (layers[lower->second].second != layers[upper->second].second)
						{
							overlaps[lower->second * layers.size() + upper->second] = true;
						}
					}
				}

				begin = end;
			}
		}

		std::vector<float> get_triangles(const gfxworld::world_surface& surface)
		{
			std::vector<float> triangles;
			triangles.reserve(surface.indices.size() * 3);
			for (const auto index : surface.indices)
			{
				const auto& xyz = surface.vertices[index].xyz;
				triangles.insert(triangles.end(), std::begin(xyz), std::end(xyz));
			}

			return triangles;
		}

		void add_model_cells(const XModel* model, const float* origin, const float (*axis)[3], const float scale, const float size, std::vector<cell>& cells)
		{
			const auto lods = stage::xmodel::lod_meshes(model);
			if (lods.empty())
			{
				return;
			}

			const auto& [mesh, materials] = lods.front();
			for (auto i = 0u; i < materials.size(); i++)
			{
				if (is_decal(materials[i]))
				{
					add_cells(stage::xmodel_mesh::placed_triangles(mesh, i, origin, axis, scale), size, indices.at(get_model_layer(materials[i])), cells);
				}
			}
		}

		std::vector<const XModel*> find_models(const map_source& source)
		{
			auto models = source.models;
			for (auto i = 0u; source.gfx_world && i < source.gfx_world->dpvs.smodelCount; i++)
			{
				models.push_back(source.gfx_world->dpvs.smodelDrawInsts[i].model);
			}

			std::unordered_set<const XModel*> known;
			std::erase_if(models, [&](const XModel* model) { return !model || !model->name || !known.insert(model).second; });
			return models;
		}

		void find_layers(const std::vector<gfxworld::world_surface>& surfaces, const std::vector<const XModel*>& models)
		{
			using use = std::pair<decal_layer, std::optional<std::size_t>>; // layer, world surface
			std::vector<use> uses;
			for (std::size_t i = 0; i < surfaces.size(); i++)
			{
				if (is_decal(surfaces[i].source_material))
				{
					uses.emplace_back(decal_layer{surfaces[i].source_material, surfaces[i].decal_layer}, i);
				}
			}

			std::set<decal_layer> model_layers;
			for (const auto* model : models)
			{
				for (const auto* material : stage::xmodel::materials(model))
				{
					if (is_decal(material) && model_layers.insert(get_model_layer(material)).second)
					{
						uses.emplace_back(get_model_layer(material), std::nullopt);
					}
				}
			}

			std::ranges::stable_sort(uses, [](const use& a, const use& b)
			{
				const auto& [first, second] = std::tie(a.first, b.first);
				return first.second != second.second ? first.second > second.second : std::strcmp(first.first->name, second.first->name) < 0;
			});
			for (const auto& [layer, surface] : uses)
			{
				const auto index = static_cast<std::uint32_t>(layers.size());
				layers.emplace_back(layer);
				ranks.emplace(layer.second, 0);
				if (surface)
				{
					surface_indices.emplace(*surface, index);
				}
				else
				{
					indices.emplace(layer, index);
				}
			}

			auto rank = 0;
			for (auto& entry : ranks | std::views::values)
			{
				entry = rank++;
			}
		}

		int get_first_key(const std::uint8_t layer)
		{
			const auto count = static_cast<int>(keys.size());
			const auto used = static_cast<int>(ranks.size());
			const auto entry = ranks.lower_bound(layer); // an effect mark can have a lower layer than the map
			const auto rank = entry == ranks.end() ? used : entry->second;
			return std::min(used <= count ? rank : rank * count / used, count - 1);
		}

		std::vector<int> find_first_keys() // over the layers that overlap
		{
			const auto count = layers.size();
			std::vector<int> first(count, 0);
			for (std::size_t upper = 0; upper < count; upper++)
			{
				for (std::size_t lower = 0; lower < upper; lower++)
				{
					if (overlaps[lower * count + upper])
					{
						first[upper] = std::max(first[upper], first[lower] + 1);
					}
				}
			}

			return first;
		}

		std::vector<int> find_last_keys() // under the layers that overlap
		{
			const auto count = layers.size();
			std::vector<int> last(count, static_cast<int>(keys.size()) - 1);
			for (auto lower = count; lower-- > 0;)
			{
				for (auto upper = lower + 1; upper < count; upper++)
				{
					if (overlaps[lower * count + upper])
					{
						last[lower] = std::min(last[lower], last[upper] - 1);
					}
				}
			}

			return last;
		}

		std::unordered_map<const Material*, int> choose_keys(const std::vector<int>& first, const std::vector<int>& last) // that most surfaces of a material can have
		{
			struct votes
			{
				std::array<int, keys.size()> fitting{};
				int wanted{};
			};

			std::unordered_map<const Material*, votes> materials;
			for (std::size_t i = 0; i < layers.size(); i++)
			{
				auto& entry = materials[layers[i].first];
				entry.wanted = get_first_key(layers[i].second);
				for (auto key = first[i]; key <= last[i]; key++)
				{
					entry.fitting[key]++;
				}
			}

			std::unordered_map<const Material*, int> chosen;
			for (const auto& [material, entry] : materials)
			{
				auto best = entry.wanted;
				for (auto key = 0; key < static_cast<int>(keys.size()); key++)
				{
					const auto is_closer = std::abs(key - entry.wanted) < std::abs(best - entry.wanted);
					if (entry.fitting[key] > entry.fitting[best] || (entry.fitting[key] == entry.fitting[best] && is_closer))
					{
						best = key;
					}
				}

				chosen.emplace(material, best);
			}

			return chosen;
		}

		std::size_t assign_keys()
		{
			const auto count = layers.size();
			const auto last = find_last_keys();
			const auto chosen = choose_keys(find_first_keys(), last);
			for (std::size_t upper = 0; upper < count; upper++)
			{
				auto key = std::min(chosen.at(layers[upper].first), last[upper]);
				for (std::size_t lower = 0; lower < upper; lower++)
				{
					if (overlaps[lower * count + upper])
					{
						key = std::max(key, layer_keys[lower] + 1);
					}
				}

				layer_keys.push_back(key);
			}

			const auto lost = std::ranges::count_if(layer_keys, [](const int key) { return key < 0; });
			std::ranges::transform(layer_keys, layer_keys.begin(), [](const int key) { return std::max(key, 0); });
			return lost;
		}

		std::size_t name_materials(std::vector<gfxworld::world_surface>& surfaces)
		{
			std::map<std::string, std::map<int, std::size_t>> used;
			for (const auto& [i, index] : surface_indices)
			{
				used[surfaces[i].material][layer_keys[index]]++;
			}

			for (const auto& [name, counts] : used)
			{
				named_keys[name] = std::ranges::max_element(counts, {}, [](const auto& entry) { return entry.second; })->first;
			}

			const auto count = named_keys.size();
			for (const auto& [i, index] : surface_indices)
			{
				auto& material = surfaces[i].material;
				const auto key = layer_keys[index];
				if (key != named_keys.at(material))
				{
					material = std::format("{}_decal{}", material, key);
					named_keys[material] = key;
				}
			}

			return named_keys.size() - count;
		}
	}

	void build(const map_source& source, std::vector<gfxworld::world_surface>& surfaces)
	{
		clear();
		const auto models = find_models(source);
		find_layers(surfaces, models);
		overlaps.assign(layers.size() * layers.size(), false);

		constexpr auto world_cell_size = 8.0f;
		std::vector<cell> cells;
		for (const auto& [i, index] : surface_indices)
		{
			add_cells(get_triangles(surfaces[i]), world_cell_size, index, cells);
		}
		find_overlaps(cells);

		for (const auto* model : models)
		{
			constexpr float origin[3]{};
			constexpr float axis[3][3]{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
			cells.clear();
			add_model_cells(model, origin, axis, 1.0f, 1.0f, cells);
			find_overlaps(cells);
		}

		const auto lost = assign_keys();
		const auto added = name_materials(surfaces);
		ZONETOOL_INFO("Decals: %zu world surfaces and %zu model layers of %zu materials, %zi overlaps, %zu materials more for surfaces with another key",
			surface_indices.size(), indices.size(), static_cast<std::size_t>(std::ranges::count(decals | std::views::values, true)),
			std::ranges::count(overlaps, true), added);
		if (lost)
		{
			ZONETOOL_WARNING("Decals: %zu of %zu surfaces and model layers do not fit in the decal sort keys", lost, layers.size());
		}
	}

	std::uint8_t get_sort_key(const Material* asset, const std::string& name)
	{
		if (const auto named = named_keys.find(name); named != named_keys.end())
		{
			return keys[named->second];
		}

		const auto index = indices.find(get_model_layer(asset));
		return keys[index == indices.end() ? get_first_key(asset->info.layerSortDecal) : layer_keys[index->second]];
	}

	void clear()
	{
		decals.clear();
		layers.clear();
		indices.clear();
		surface_indices.clear();
		overlaps.clear();
		ranks.clear();
		layer_keys.clear();
		named_keys.clear();
	}
}
